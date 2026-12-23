// Adversarial producers for the LVGL host simulation.
//
// Drop-in replacement for ../stubs.cpp at link time: provides the same
// symbols (scan_core_poll, fpv_watch_*, kFpvChannels, and the sim_*
// control surface from ../stubs.h) but the data is hostile instead of
// polite. The well-behaved stub data let the UI look good; these modes
// exist to find where it breaks when the producer misbehaves — floods,
// silence, garbage fields, and constant churn. See adv.h for modes.
//
// sim_main.cpp is NOT modified: modes are selected via environment
// variables (ADV_SCAN_MODE / ADV_FPV_MODE) or the adv_* setters.

#include "../stubs.h"
#include "adv.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>

#include "core/scan_core.h"
#include "features/fpv_watch.h"

// ------------------------------------------------------------------ modes
namespace {
int g_scan_mode = -1;  // -1 = not yet resolved from env
int g_fpv_adv_mode = -1;

int env_mode(const char *name, int fallback) {
    const char *v = std::getenv(name);
    if (v == nullptr || *v == '\0') return fallback;
    return std::atoi(v);
}
} // namespace

int adv_scan_mode() {
    if (g_scan_mode < 0) g_scan_mode = env_mode("ADV_SCAN_MODE", 0);
    return g_scan_mode;
}
void adv_scan_set_mode(int mode) { g_scan_mode = mode; }
int adv_fpv_mode() {
    if (g_fpv_adv_mode < 0) g_fpv_adv_mode = env_mode("ADV_FPV_MODE", -1);
    return g_fpv_adv_mode;
}
void adv_fpv_set_mode(int mode) { g_fpv_adv_mode = mode; }

// ---------------------------------------------------------------- scan core
namespace {

struct FakeAp {
    const char *ssid;
    int8_t rssi;
    uint8_t channel;
    bool open;
};

const FakeAp kAps[] = {
    {"HomeNet-5G", -55, 6, false},
    {"", -70, 1, true},
    {"xfinitywifi", -88, 11, true},
    {"CoffeeShop_Guest", -81, 3, true},
    {"0123456789ABCDEFGHIJ0123456789AB", -42, 9, false},
    {"WeakSignalFarAway", -120, 13, false},
    {"EdgeChannelZero", -60, 0, false},
    {"EdgeChannelMax", -60, 255, false},
    {"NETGEAR-Neighbors", -77, 4, false},
    {"PrinterSetupLAN", -66, 2, true},
};
constexpr unsigned kApCount = sizeof(kAps) / sizeof(kAps[0]);

// Malformed payloads. Written into the fixed ScanResult fields with the
// same discipline the real producer uses (NUL-terminated within the
// field) but with content no real scan should ever produce — the UI's
// formatting and dedupe paths must survive all of it.
struct RawAp {
    char ssid[33];
    char bssid[18];
    int8_t rssi;
    uint8_t channel;
    bool open;
};

RawAp make_raw(const void *ssid_bytes, std::size_t ssid_len, const char *bssid,
               int rssi, unsigned channel, bool open) {
    RawAp a{};
    std::memset(&a, 0, sizeof(a));
    if (ssid_len > 32) ssid_len = 32;
    std::memcpy(a.ssid, ssid_bytes, ssid_len);
    a.ssid[ssid_len] = '\0';
    std::snprintf(a.bssid, sizeof(a.bssid), "%s", bssid);
    a.rssi = static_cast<int8_t>(rssi);
    a.channel = static_cast<uint8_t>(channel);
    a.open = open;
    return a;
}

const RawAp *malformed_table(unsigned *count) {
    static RawAp table[10];
    static bool built = false;
    if (!built) {
        built = true;
        const char bad_utf8[] = "\xC3\x28\xFF\xFE\x80 invalid \xE2\x82";  // truncated UTF-8
        const char ctrl[] = "A\x01\x02\x1B[31mRED\x07\x08";               // control chars + ESC seq
        const char fmt[] = "%s %n %x %999999s %%";                        // format-string bait
        const char newlines[] = "line1\nline2\r\nline3";                  // layout breakers
        char all_ff[32];
        std::memset(all_ff, 0xFF, sizeof(all_ff));
        table[0] = make_raw(bad_utf8, sizeof(bad_utf8) - 1, "DE:AD:BE:EF:00:01", -128, 1, false);
        table[1] = make_raw(ctrl, sizeof(ctrl) - 1, "DE:AD:BE:EF:00:02", 127, 255, true);
        table[2] = make_raw(fmt, sizeof(fmt) - 1, "DE:AD:BE:EF:00:03", 0, 0, true);
        table[3] = make_raw(newlines, sizeof(newlines) - 1, "", -1, 14, false);   // empty BSSID
        table[4] = make_raw(all_ff, sizeof(all_ff), "", -99, 6, false);          // empty BSSID again: dedupe collision
        table[5] = make_raw("", 0, "de:ad:be:ef:00:05", -60, 3, true);           // lowercase bssid
        table[6] = make_raw("SharedBssidOne", 14, "AA:AA:AA:AA:AA:AA", -50, 1, false);
        table[7] = make_raw("SharedBssidTwo", 14, "AA:AA:AA:AA:AA:AA", -51, 2, false);  // same BSSID, new SSID
        table[8] = make_raw("\xE2\x98\x83 Snowman SSID", 15, "DE:AD:BE:EF:00:08", -70, 11, true);  // valid UTF-8 snowman
        table[9] = make_raw("Tab\tAnd\x7F" "Del", 11, "DE:AD:BE:EF:00:09", -33, 9, false);
    }
    *count = 10;
    return table;
}

// Churn set: 24 fixed BSSIDs; window/rotation changes per refill.
struct ChurnAp {
    char ssid[24];
    char bssid[18];
    int base_rssi;
    uint8_t channel;
};
const ChurnAp kChurn[] = {
    {"ChurnNet-00", "C0:00:00:00:00:00", -50, 1},  {"ChurnNet-01", "C0:00:00:00:00:01", -53, 2},
    {"ChurnNet-02", "C0:00:00:00:00:02", -56, 3},  {"ChurnNet-03", "C0:00:00:00:00:03", -59, 4},
    {"ChurnNet-04", "C0:00:00:00:00:04", -62, 5},  {"ChurnNet-05", "C0:00:00:00:00:05", -65, 6},
    {"ChurnNet-06", "C0:00:00:00:00:06", -68, 7},  {"ChurnNet-07", "C0:00:00:00:00:07", -71, 8},
    {"ChurnNet-08", "C0:00:00:00:00:08", -74, 9},  {"ChurnNet-09", "C0:00:00:00:00:09", -77, 10},
    {"ChurnNet-10", "C0:00:00:00:00:0A", -80, 11}, {"ChurnNet-11", "C0:00:00:00:00:0B", -83, 1},
    {"ChurnNet-12", "C0:00:00:00:00:0C", -46, 2},  {"ChurnNet-13", "C0:00:00:00:00:0D", -49, 3},
    {"ChurnNet-14", "C0:00:00:00:00:0E", -52, 4},  {"ChurnNet-15", "C0:00:00:00:00:0F", -55, 5},
    {"ChurnNet-16", "C0:00:00:00:00:10", -58, 6},  {"ChurnNet-17", "C0:00:00:00:00:11", -61, 7},
    {"ChurnNet-18", "C0:00:00:00:00:12", -64, 8},  {"ChurnNet-19", "C0:00:00:00:00:13", -67, 9},
    {"ChurnNet-20", "C0:00:00:00:00:14", -70, 10}, {"ChurnNet-21", "C0:00:00:00:00:15", -73, 11},
    {"ChurnNet-22", "C0:00:00:00:00:16", -76, 1},  {"ChurnNet-23", "C0:00:00:00:00:17", -79, 2},
};
constexpr unsigned kChurnCount = sizeof(kChurn) / sizeof(kChurn[0]);

long g_available = 16;
long g_budget = -1;
long g_emitted = 0;
long g_sim_ms = 0;
long g_last_refill = 0;
bool g_flood_flag = false;
unsigned g_idx = 0;
unsigned long g_unique = 0;   // flood-mode unique counter
unsigned g_refills = 0;       // churn rotation driver

void refill() {
    ++g_refills;
    switch (adv_scan_mode()) {
        case 1:  // FLOOD: deep queue every advance
            g_available = 512;
            break;
        case 2:  // EMPTY: never anything
            g_available = 0;
            break;
        case 4:  // CHURN: one full rotated set per refill
            g_available = static_cast<long>(kChurnCount);
            break;
        default:  // NORMAL / MALFORMED: stub-like refill
            g_available = std::min(32L, g_available + 16);
            break;
    }
}

} // namespace

void sim_time_advance(unsigned ms) {
    g_sim_ms += static_cast<long>(ms);
    const int mode = adv_scan_mode();
    if (mode == 1) {  // FLOOD refills on every advance, not on an interval
        refill();
        return;
    }
    const long interval = g_flood_flag ? 250 : 8000;
    if (g_sim_ms - g_last_refill >= interval) {
        g_last_refill = g_sim_ms;
        refill();
    }
}

void sim_feed_set_budget(long total) { g_budget = total; }
void sim_feed_set_flood(bool on) { g_flood_flag = on; }
long sim_feed_emitted() { return g_emitted; }

bool scan_core_poll(ScanResult &out) {
    if (g_budget == 0) return false;
    if (g_available <= 0) return false;
    const int mode = adv_scan_mode();
    std::memset(&out, 0, sizeof(out));
    if (mode == 2) return false;  // EMPTY (available already pinned to 0)
    if (mode == 1) {
        // FLOOD: a brand-new network every result — unique BSSID and
        // SSID from a counter, so dedupe can never collapse the stream.
        const unsigned long n = g_unique++;
        std::snprintf(out.ssid, sizeof(out.ssid), "FloodNet-%06lu", n % 1000000UL);
        std::snprintf(out.bssid, sizeof(out.bssid), "F0:%02lX:%02lX:%02lX:%02lX:%02lX",
                      (n >> 32) & 0xFF, (n >> 24) & 0xFF, (n >> 16) & 0xFF,
                      (n >> 8) & 0xFF, n & 0xFF);
        out.rssi = static_cast<int8_t>(-40 - static_cast<int>(n % 60));
        out.channel = static_cast<uint8_t>(1 + (n % 13));
        out.open_network = (n % 3) == 0;
    } else if (mode == 3) {
        unsigned count = 0;
        const RawAp *t = malformed_table(&count);
        const RawAp &a = t[g_idx++ % count];
        std::memcpy(out.ssid, a.ssid, sizeof(out.ssid));
        std::memcpy(out.bssid, a.bssid, sizeof(out.bssid));
        out.rssi = a.rssi;
        out.channel = a.channel;
        out.open_network = a.open;
    } else if (mode == 4) {
        // CHURN: rotate the set by refill count; alternate refills swap
        // the back half for the front half (partial overlap), and RSSI
        // jitters deterministically.
        const unsigned rot = (g_refills * 5) % kChurnCount;
        const unsigned slot = g_idx++ % kChurnCount;
        unsigned pick = (rot + slot) % kChurnCount;
        if ((g_refills % 2) == 1 && slot >= kChurnCount / 2) pick = slot - kChurnCount / 2;
        const ChurnAp &a = kChurn[pick];
        std::snprintf(out.ssid, sizeof(out.ssid), "%s", a.ssid);
        std::snprintf(out.bssid, sizeof(out.bssid), "%s", a.bssid);
        const int jitter = static_cast<int>((g_refills * 7 + slot * 3) % 13) - 6;
        out.rssi = static_cast<int8_t>(a.base_rssi + jitter);
        out.channel = a.channel;
        out.open_network = false;
    } else {
        const FakeAp &ap = kAps[g_idx++ % kApCount];
        std::strncpy(out.ssid, ap.ssid, sizeof(out.ssid) - 1);
        std::snprintf(out.bssid, sizeof(out.bssid), "AA:BB:CC:DD:EE:%02X",
                      static_cast<unsigned>(g_idx & 0xFF));
        out.rssi = ap.rssi;
        out.channel = ap.channel;
        out.open_network = ap.open;
    }
    --g_available;
    ++g_emitted;
    if (g_budget > 0) --g_budget;
    return true;
}

// ---------------------------------------------------------------- fpv watch
const FpvChannel kFpvChannels[] = {
    {5658, 'R', 1}, {5695, 'R', 2}, {5732, 'R', 3}, {5769, 'R', 4},
    {5806, 'R', 5}, {5843, 'R', 6}, {5880, 'R', 7}, {5917, 'R', 8},
};
const std::size_t kFpvChannelCount = sizeof(kFpvChannels) / sizeof(kFpvChannels[0]);

namespace {
int g_fpv_mode = 0;  // set by sim_fpv_set_mode (phases) — mirrors stubs
bool g_fpv_mode_set = false;
int g_start_calls = 0;
int g_stop_calls = 0;
unsigned g_snap_calls = 0;

int effective_fpv_mode() {
    const int adv = adv_fpv_mode();
    if (adv >= 4) return adv;  // adv modes win over phase-set modes
    if (g_fpv_mode_set) return g_fpv_mode;
    return adv >= 0 ? adv : g_fpv_mode;
}
} // namespace

void sim_fpv_set_mode(int mode) {
    g_fpv_mode = mode;
    g_fpv_mode_set = true;
    g_snap_calls = 0;
}
int sim_fpv_start_calls() { return g_start_calls; }
int sim_fpv_stop_calls() { return g_stop_calls; }

void fpv_watch_start() { ++g_start_calls; }
void fpv_watch_stop() { ++g_stop_calls; }
bool fpv_watch_sweep_done() { return effective_fpv_mode() != 0; }

std::size_t fpv_watch_snapshot(FpvLock *out, std::size_t max_out) {
    ++g_snap_calls;
    const int mode = effective_fpv_mode();
    if (mode == 0 || mode == 1 || max_out == 0) return 0;
    if (mode == 2) {
        const FpvLock locks[] = {
            {{5769, 'R', 4}, 82, 12, true},
            {{5658, 'R', 1}, 55, 0, true},
            {{5917, 'R', 8}, 41, -9, true},
        };
        const std::size_t n = std::min<std::size_t>(3, max_out);
        std::memcpy(out, locks, n * sizeof(FpvLock));
        return n;
    }
    if (mode == 4) {
        // LOCKFLOOD: full list every call, every value mutating, so the
        // UI's change signature differs on every single poll and the
        // list rebuild path runs at maximum rate indefinitely.
        const std::size_t n = std::min<std::size_t>(kFpvChannelCount, max_out);
        for (std::size_t i = 0; i < n; ++i) {
            out[i].channel = kFpvChannels[i];
            out[i].rssi_pct = static_cast<uint8_t>((g_snap_calls * 31 + i * 47) % 101);
            out[i].trend = static_cast<int8_t>(
                (static_cast<int>(g_snap_calls * 17 + i * 41) % 255) - 127);
            out[i].confirmed = (g_snap_calls + i) % 2 == 0;
        }
        return n;
    }
    if (mode == 5) {
        // FLICKER: alternate between no locks and a full list per call.
        if ((g_snap_calls % 2) == 1) return 0;
        const std::size_t n = std::min<std::size_t>(kFpvChannelCount, max_out);
        for (std::size_t i = 0; i < n; ++i) {
            out[i].channel = kFpvChannels[i];
            out[i].rssi_pct = static_cast<uint8_t>(60 + (i * 5) % 40);
            out[i].trend = 0;
            out[i].confirmed = true;
        }
        return n;
    }
    // Mode 3: same mutation pattern as stubs.cpp.
    const unsigned phase = g_snap_calls % 5;
    if (phase == 0) return 0;
    std::size_t n = (phase == 4) ? std::min<std::size_t>(8, max_out) : phase;
    for (std::size_t i = 0; i < n; ++i) {
        out[i].channel = kFpvChannels[i % kFpvChannelCount];
        out[i].rssi_pct = static_cast<uint8_t>((g_snap_calls * 37 + i * 61) % 101);
        out[i].trend = static_cast<int8_t>((static_cast<int>(g_snap_calls * 13 + i * 29) % 255) - 127);
        out[i].confirmed = true;
    }
    if (phase == 4 && n > 0) {
        out[0].rssi_pct = 100;
        out[0].trend = 127;
    }
    return n;
}
