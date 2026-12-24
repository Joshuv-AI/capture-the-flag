// Wardriving rig + Recon missions — see wardrive.h for provenance.

#include "features/blue/wardrive.h"

#include <cstdio>
#include <cstring>

#include "core/scan_core.h"  // ScanRadio
#include "features/blue/observe.h"

namespace {

// Bounded log (DRAM-tight build): the 32 strongest distinct rows;
// re-sightings refresh in place rather than evicting.
constexpr std::size_t kMaxEntries = 32;
WardriveEntry g_entries[kMaxEntries];
std::size_t g_count = 0;
bool g_slave = false;

uint8_t g_recon_state = RECON_IDLE;
bool g_recon_wifi = true;
uint32_t g_recon_seen = 0;

}  // namespace

void wardrive_reset() {
    g_count = 0;
    g_slave = false;
}

void wardrive_slave_set(bool paired) { g_slave = paired; }
bool wardrive_slave_paired() { return g_slave; }

void wardrive_log(const WardriveEntry &e) {
    // Dedupe by id+radio: a re-sighting refreshes RSSI/fix in place.
    for (std::size_t i = 0; i < g_count; ++i) {
        if (g_entries[i].radio == e.radio &&
            std::strcmp(g_entries[i].id, e.id) == 0) {
            g_entries[i] = e;
            return;
        }
    }
    if (g_count < kMaxEntries) g_entries[g_count++] = e;
}

std::size_t wardrive_count() { return g_count; }

std::size_t wardrive_ble_count() {
    std::size_t n = 0;
    for (std::size_t i = 0; i < g_count; ++i)
        if (g_entries[i].radio == SCAN_RADIO_BLE) ++n;
    return n;
}

bool wardrive_at(std::size_t i, WardriveEntry &out) {
    if (i >= g_count) return false;
    out = g_entries[i];
    return true;
}

void wardrive_line(std::size_t i, char *buf, std::size_t n) {
    WardriveEntry e{};
    if (!wardrive_at(i, e)) {
        std::snprintf(buf, n, "(no entry)");
        return;
    }
    const int used = std::snprintf(buf, n, "%s %s ch%u %d dBm", e.id,
                                   e.name[0] ? e.name : "(unnamed)",
                                   static_cast<unsigned>(e.channel),
                                   static_cast<int>(e.rssi));
    if (used > 0 && static_cast<std::size_t>(used) < n)
        gps_tag_format(buf + used, n - used, e.has_fix, e.lat_e7, e.lon_e7);
}

void wardrive_summary(char *buf, std::size_t n) {
    std::snprintf(buf, n,
                  "Wardriving Rig\nLogged: %u (BLE: %u)\n"
                  "Rig: master = this device\nSlave: %s\n"
                  "5 GHz via C5 slave: %s\nLog lines carry GPS tags;\n"
                  "no fix is stated, never faked.",
                  static_cast<unsigned>(g_count),
                  static_cast<unsigned>(wardrive_ble_count()),
                  g_slave ? "paired (dual-ESP32 rig)" : "none paired - single node",
                  g_slave ? "available" : "needs the slave");
}

void recon_mission_reset() {
    g_recon_state = RECON_IDLE;
    g_recon_seen = 0;
}

void recon_start_wifi() {
    g_recon_state = RECON_RUNNING;
    g_recon_wifi = true;
    g_recon_seen = 0;
}

void recon_start_ble() {
    g_recon_state = RECON_RUNNING;
    g_recon_wifi = false;
    g_recon_seen = 0;
}

uint8_t recon_state() { return g_recon_state; }
bool recon_running_wifi() { return g_recon_wifi; }

void recon_observe(bool classified) {
    if (g_recon_state != RECON_RUNNING || !classified) return;
    if (++g_recon_seen >= kReconGoal) g_recon_state = RECON_DONE;
}

uint32_t recon_progress() { return g_recon_seen; }

void recon_summary(char *buf, std::size_t n) {
    const char *state = g_recon_state == RECON_RUNNING  ? "running"
                        : g_recon_state == RECON_DONE   ? "complete"
                                                        : "not started";
    std::snprintf(buf, n,
                  "Recon Missions\nMission: %s (%s)\n"
                  "Classified: %u / %u\n"
                  "Phases: observe, classify,\nreport. The report is\n"
                  "plain-language and signed\nwith the mission log.",
                  g_recon_wifi ? "WiFi" : "BLE", state,
                  static_cast<unsigned>(g_recon_seen),
                  static_cast<unsigned>(kReconGoal));
}
