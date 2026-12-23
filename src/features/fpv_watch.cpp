#include "fpv_watch.h"

#include <boards/board_config.h>

#if BOARD_HAS_FPV_RX

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

// Standard 5.8 GHz VTX channel grid inside the RX5808's tuning range
// (~5645-5945 MHz): bands A, B, E, F and Raceband, 8 channels each.
const FpvChannel kFpvChannels[] = {
    {5865, 'A', 1}, {5845, 'A', 2}, {5825, 'A', 3}, {5805, 'A', 4},
    {5785, 'A', 5}, {5765, 'A', 6}, {5745, 'A', 7}, {5725, 'A', 8},
    {5733, 'B', 1}, {5752, 'B', 2}, {5771, 'B', 3}, {5790, 'B', 4},
    {5809, 'B', 5}, {5828, 'B', 6}, {5847, 'B', 7}, {5866, 'B', 8},
    {5705, 'E', 1}, {5685, 'E', 2}, {5665, 'E', 3}, {5645, 'E', 4},
    {5885, 'E', 5}, {5905, 'E', 6}, {5925, 'E', 7}, {5945, 'E', 8},
    {5740, 'F', 1}, {5760, 'F', 2}, {5780, 'F', 3}, {5800, 'F', 4},
    {5820, 'F', 5}, {5840, 'F', 6}, {5860, 'F', 7}, {5880, 'F', 8},
    {5658, 'R', 1}, {5695, 'R', 2}, {5732, 'R', 3}, {5769, 'R', 4},
    {5806, 'R', 5}, {5843, 'R', 6}, {5880, 'R', 7}, {5917, 'R', 8},
};
const std::size_t kFpvChannelCount = sizeof(kFpvChannels) / sizeof(kFpvChannels[0]);

namespace {

// RX5808 serial control: 25-bit frames (4-bit address, 1 R/W bit, 20-bit
// data), LSB first, latched by LE. Divider math is the standard open-source
// RX5808 implementation (datasheet synthesizer: regB = (A << 7) | N with
// N/A split from (freq - 479) / 2). Bench verification against a live VTX
// is still owed — see docs/FPV-WATCH.md.
//
// LE has NO GPIO (Joshua, Dec 23, 2026): GPIO17 is reserved for the RGB
// LED, GPIO35 is input-only and cannot drive LE, and a fixed-level LE
// does not work — the RTC6715 datasheet requires LE LOW while bits are
// shifted into the register, then a pulse to latch. LE is therefore
// derived on the adapter from CLK by an idle-detect circuit: it holds
// LE LOW while clocks arrive and pulses LE once CLK has been idle past
// its timeout. That scheme imposes two firmware guarantees, both kept
// here: intra-frame clock gaps stay far below the adapter timeout
// (2 us bit delays), and every write ends with an inter-frame idle gap
// (kLeLatchIdleUs) long enough for the LE pulse to fire and complete
// before the next frame's first clock — otherwise two frames would
// merge in the shift register. BOARD_FPV_RX_LE is -1 by design.
constexpr uint8_t kRegSynth = 0x01;
constexpr uint8_t kRegPower = 0x0A;
constexpr uint32_t kPowerOnValue = 0x00000;   // per the standard open-source implementation; bench verification owed
constexpr int kLockThresholdPct = 38;         // starting value; bench tuning still owed
constexpr int kDwellMs = 30;                  // settle + measure per channel
constexpr int kLeLatchIdleUs = 500;           // post-write CLK idle so the adapter's derived LE can pulse + complete; adapter timeout/pulse are design targets, bench-owed

void rx5808_write(uint8_t addr, uint32_t data20) {
    auto shift_bit = [](uint8_t bit) {
        digitalWrite(BOARD_FPV_RX_DATA, bit ? HIGH : LOW);
        digitalWrite(BOARD_FPV_RX_CLK, HIGH);
        delayMicroseconds(2);
        digitalWrite(BOARD_FPV_RX_CLK, LOW);
    };
    for (int i = 0; i < 4; ++i) shift_bit((addr >> i) & 1);
    shift_bit(1); // write
    for (int i = 0; i < 20; ++i) shift_bit((data20 >> i) & 1);
    // No LE line to raise: leave CLK idle so the adapter-side
    // idle-detect circuit pulses LE and latches this frame.
    delayMicroseconds(kLeLatchIdleUs);
}

void rx5808_tune(uint16_t freq_mhz) {
    uint32_t t = (static_cast<uint32_t>(freq_mhz) - 479) / 2;
    uint32_t n = t / 32;
    uint32_t a = t % 32;
    rx5808_write(kRegSynth, (a << 7) | n);
}

uint8_t read_rssi_pct() {
    // RX5808 RSSI out is roughly 0.5 V (noise floor) to 1.1 V (strong).
    int raw = analogRead(BOARD_FPV_RX_RSSI);
    int mv = (raw * 3300) / 4095;
    int pct = (mv - 500) * 100 / 600;
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    return static_cast<uint8_t>(pct);
}

constexpr std::size_t kMaxLocks = 8;
FpvLock g_locks[kMaxLocks];
std::size_t g_lock_count = 0;
bool g_sweep_done = false;
SemaphoreHandle_t g_mutex = nullptr;
TaskHandle_t g_task = nullptr;
volatile bool g_running = false;

void publish(FpvLock *locks, std::size_t count) {
    xSemaphoreTake(g_mutex, portMAX_DELAY);
    g_lock_count = count;
    for (std::size_t i = 0; i < count; ++i) g_locks[i] = locks[i];
    g_sweep_done = true;
    xSemaphoreGive(g_mutex);
}

void sweep_task(void *) {
    pinMode(BOARD_FPV_RX_DATA, OUTPUT);
    pinMode(BOARD_FPV_RX_CLK, OUTPUT);
    // No LE pinMode: LE is derived on the adapter (BOARD_FPV_RX_LE is -1).
    rx5808_write(kRegPower, kPowerOnValue);

    uint8_t prev_rssi[kFpvChannelCount] = {0};
    // The task is persistent: stop/start only toggles g_running. (The
    // earlier create-on-start / delete-on-stop shape had a race — a quick
    // leave-and-return could find the old task still exiting and start
    // nothing, leaving the screen sweeping forever with no task behind it.)
    while (true) {
        if (!g_running) {
            vTaskDelay(pdMS_TO_TICKS(200));
            continue;
        }
        FpvLock found[kMaxLocks];
        std::size_t n = 0;
        for (std::size_t i = 0; i < kFpvChannelCount && g_running; ++i) {
            rx5808_tune(kFpvChannels[i].freq_mhz);
            delay(kDwellMs);
            uint8_t rssi = read_rssi_pct();
            int8_t trend = static_cast<int8_t>(rssi) - static_cast<int8_t>(prev_rssi[i]);
            prev_rssi[i] = rssi;
            if (rssi >= kLockThresholdPct) {
                // Insert strongest-first. When the list is full, a stronger
                // channel still displaces the weakest entry instead of
                // being dropped.
                if (n == kMaxLocks && rssi <= found[kMaxLocks - 1].rssi_pct) continue;
                FpvLock lock{kFpvChannels[i], rssi, trend, true};
                std::size_t pos = n < kMaxLocks ? n : kMaxLocks - 1;
                while (pos > 0 && found[pos - 1].rssi_pct < rssi) {
                    found[pos] = found[pos - 1];
                    --pos;
                }
                found[pos] = lock;
                if (n < kMaxLocks) ++n;
            }
        }
        publish(found, n);
        vTaskDelay(pdMS_TO_TICKS(120)); // full sweep ~1.3 s + this gap
    }
}

} // namespace

void fpv_watch_start() {
    if (g_task != nullptr) return;
    if (g_mutex == nullptr) g_mutex = xSemaphoreCreateMutex();
    g_running = true;
    xTaskCreatePinnedToCore(sweep_task, "fpv_sweep", 4096, nullptr, 1, &g_task, 0);
}

void fpv_watch_stop() { g_running = false; }

std::size_t fpv_watch_snapshot(FpvLock *out, std::size_t max_out) {
    if (g_mutex == nullptr) return 0;
    xSemaphoreTake(g_mutex, portMAX_DELAY);
    std::size_t n = g_lock_count < max_out ? g_lock_count : max_out;
    for (std::size_t i = 0; i < n; ++i) out[i] = g_locks[i];
    xSemaphoreGive(g_mutex);
    return n;
}

bool fpv_watch_sweep_done() { return g_sweep_done; }

#else // BOARD_HAS_FPV_RX

const FpvChannel kFpvChannels[] = {};
const std::size_t kFpvChannelCount = 0;
void fpv_watch_start() {}
void fpv_watch_stop() {}
std::size_t fpv_watch_snapshot(FpvLock *, std::size_t) { return 0; }
bool fpv_watch_sweep_done() { return false; }

#endif
