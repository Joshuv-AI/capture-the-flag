#include "features/scan/subghz_scan.h"

#ifdef CTF_SUBGHZ_PRESENT
#ifndef CTF_HOST_TEST

#include <Arduino.h>
#include <SPI.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

#include <cstdio>
#include <cstring>

#include "core/scan_schedule.h"

// Minimal CC1101 carrier-listen driver (device only, adapter fitted).
// Scope honesty: this detects carriers per census band and classifies
// by band (subghz_bands.cpp) — it does not decode protocols. The
// register recipe is the standard CC1101 RX setup (26 MHz crystal,
// GFSK, async serial off, infinite packet length carrier sense); the
// decode-grade driver belongs to the Red Sub-GHz lane. BENCH-OWED:
// never run on real hardware yet (Lane 8).
//
// Wiring (Joshua reference update, Dec 23 2026, from the CYD
// datasheets): the spare GPIOs broken out on the CYD's connectors
// are exactly GPIO22, GPIO27 and GPIO35 (input-only) — touch owns
// 25/32/33/39/36 and nothing else is free. The CC1101 hookup is
// designed to that budget:
//   GPIO22 -> CC1101 SCLK
//   GPIO27 -> CC1101 SI   (MOSI, ESP32 -> CC1101)
//   GPIO35 -> CC1101 SO   (MISO, CC1101 -> ESP32: an input-only pin
//                          on an input-only line — correct direction)
//   CSn    -> tied to GND (see below)
//   GDO0/GDO2 -> not wired; the driver polls RSSI per dwell instead
//                of taking a carrier interrupt.
// CSn tied low is a documented CC1101 single-slave configuration:
// with one slave on the bus, register/strobe access works with CSn
// held low after the power-on settle wait; SO readiness is visible
// on GPIO35 from the first clock. A board variant that breaks out a
// real CS line defines BOARD_CC1101_CS and gets toggling instead.

#define BOARD_CC1101_SCLK 22
#define BOARD_CC1101_SI 27
#define BOARD_CC1101_SO 35

namespace {

QueueHandle_t g_results = nullptr;

#ifdef BOARD_CC1101_CS
uint8_t cc_read(uint8_t addr) {
    digitalWrite(BOARD_CC1101_CS, LOW);
    SPI.transfer(addr | 0x80);
    const uint8_t v = SPI.transfer(0);
    digitalWrite(BOARD_CC1101_CS, HIGH);
    return v;
}

void cc_write(uint8_t addr, uint8_t value) {
    digitalWrite(BOARD_CC1101_CS, LOW);
    SPI.transfer(addr);
    SPI.transfer(value);
    digitalWrite(BOARD_CC1101_CS, HIGH);
}

void cc_strobe(uint8_t strobe) {
    digitalWrite(BOARD_CC1101_CS, LOW);
    SPI.transfer(strobe);
    digitalWrite(BOARD_CC1101_CS, HIGH);
}
#else
uint8_t cc_read(uint8_t addr) {
    SPI.transfer(addr | 0x80);
    return SPI.transfer(0);
}

void cc_write(uint8_t addr, uint8_t value) {
    SPI.transfer(addr);
    SPI.transfer(value);
}

void cc_strobe(uint8_t strobe) { SPI.transfer(strobe); }
#endif

void cc_set_freq(uint32_t freq_khz) {
    const uint32_t freq = static_cast<uint32_t>(
        (static_cast<uint64_t>(freq_khz) * 1000ull * 65536ull) / 26000000ull);
    cc_write(0x0D, static_cast<uint8_t>(freq >> 16));  // FREQ2
    cc_write(0x0E, static_cast<uint8_t>(freq >> 8));   // FREQ1
    cc_write(0x0F, static_cast<uint8_t>(freq));        // FREQ0
}

void cc_init() {
#ifdef BOARD_CC1101_CS
    pinMode(BOARD_CC1101_CS, OUTPUT);
    digitalWrite(BOARD_CC1101_CS, HIGH);
#endif
    // Explicit pin map: the default SPI pins are touch/display lines
    // on this board and must never be touched (see wiring note).
    SPI.begin(BOARD_CC1101_SCLK, BOARD_CC1101_SO, BOARD_CC1101_SI, -1);
    delay(5);         // power-on settle with CSn held low
    cc_strobe(0x30);  // SRES
    delay(5);
    cc_write(0x08, 0x02);  // PKTCTRL0: infinite packet length
    cc_write(0x12, 0x30);  // MDMCFG2: GFSK, no sync word (carrier sense)
    cc_write(0x18, 0x18);  // MCSM0: auto-calibrate on idle->RX
}

int8_t cc_rssi_dbm() {
    // RSSI status register: signed, 0.5 dB steps, -74 dB offset at
    // 26 MHz / 270 kHz BW (datasheet conversion).
    const int8_t raw = static_cast<int8_t>(cc_read(0x34));
    return static_cast<int8_t>(raw / 2 - 74);
}

void subghz_task(void *) {
    cc_init();
    const ScanSchedule &sched = scan_schedule_for(SCAN_MODE_NORMAL);
    for (;;) {
        for (std::size_t i = 0; i < kSubGhzBandCount; ++i) {
            cc_strobe(0x36);  // SIDLE
            cc_set_freq(kSubGhzBands[i].freq_khz);
            cc_strobe(0x34);  // SRX
            vTaskDelay(pdMS_TO_TICKS(sched.subghz_dwell_ms));
            const int8_t rssi = cc_rssi_dbm();
            // Carrier threshold: -95 dBm separates band energy from
            // the noise floor in these bands at 250 ms dwell.
            if (rssi > -95 && g_results != nullptr) {
                ScanResult r{};
                r.radio = SCAN_RADIO_SUBGHZ;
                r.rssi = rssi;
                r.freq_khz = kSubGhzBands[i].freq_khz;
                r.last_seen_ms = millis();
                r.badge = FEED_BADGE_NEW;
                const char *name = subghz_classify(r.freq_khz, rssi, r.detail,
                                                   sizeof(r.detail));
                std::strncpy(r.ssid, name, sizeof(r.ssid) - 1);
                std::snprintf(r.bssid, sizeof(r.bssid), "SG:%u",
                              static_cast<unsigned>(r.freq_khz));
                xQueueSend(g_results, &r, 0);
            }
        }
    }
}

}  // namespace

void subghz_scan_start() {
    g_results = xQueueCreate(16, sizeof(ScanResult));
    xTaskCreatePinnedToCore(subghz_task, "subghz", 4096, nullptr, 1, nullptr, 0);
}

bool subghz_scan_poll(ScanResult &out) {
    if (g_results == nullptr) subghz_scan_start();
    if (g_results == nullptr) return false;
    return xQueueReceive(g_results, &out, 0) == pdTRUE;
}

#endif  // CTF_HOST_TEST
#endif  // CTF_SUBGHZ_PRESENT
