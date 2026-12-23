#include "echo_guard.h"

#include <cstdio>
#include <cstring>

namespace {

// Enrollment state (one signal at a time — the enrollment flow is a
// focused capture, per the DECIDED enrollment flow).
uint32_t g_enroll_hash = 0;
uint8_t g_enroll_count = 0;
int8_t g_enroll_rssi[3] = {};
uint32_t g_enroll_hours_bits = 0;  // bit per hour block with a capture
uint16_t g_enroll_obs = 0;         // total enrolled observations
uint8_t g_enroll_hour_obs[24] = {};
int8_t g_median_rssi = 0;
bool g_enrolled = false;
uint32_t g_last_frame_s = 0;
bool g_have_last = false;

int8_t median3(int8_t a, int8_t b, int8_t c) {
    if (a > b) { int8_t t = a; a = b; b = t; }
    if (b > c) { int8_t t = b; b = c; c = t; }
    if (a > b) { int8_t t = a; a = b; b = t; }
    return b;
}

// Mesh anti-replay: per-sender highest seq + 64-bit window bitmap.
struct MeshSender {
    uint8_t sender;
    uint32_t highest;
    uint64_t window;
    bool used;
};
MeshSender g_mesh[8];

}  // namespace

void echo_reset() {
    g_enroll_hash = 0;
    g_enroll_count = 0;
    g_enrolled = false;
    g_enroll_hours_bits = 0;
    g_enroll_obs = 0;
    std::memset(g_enroll_hour_obs, 0, sizeof(g_enroll_hour_obs));
    g_have_last = false;
    mesh_anti_replay_reset();
}

uint8_t echo_enroll_capture(uint32_t frame_hash, int8_t rssi, uint8_t hour) {
    if (g_enroll_count == 0 || frame_hash != g_enroll_hash) {
        g_enroll_hash = frame_hash;
        g_enroll_count = 0;
        g_enroll_hours_bits = 0;
        g_enroll_obs = 0;
        std::memset(g_enroll_hour_obs, 0, sizeof(g_enroll_hour_obs));
        g_enrolled = false;
    }
    if (g_enroll_count < 3) g_enroll_rssi[g_enroll_count] = rssi;
    ++g_enroll_count;
    ++g_enroll_obs;
    if (hour < 24) {
        g_enroll_hours_bits |= (1u << hour);
        if (g_enroll_hour_obs[hour] < 255) ++g_enroll_hour_obs[hour];
    }
    if (g_enroll_count >= kEnrollCaptures) {
        g_enrolled = true;
        g_median_rssi = median3(g_enroll_rssi[0], g_enroll_rssi[1], g_enroll_rssi[2]);
    }
    return g_enroll_count;
}

bool echo_enrolled() { return g_enrolled; }

uint8_t echo_check(uint32_t frame_hash, int8_t rssi, uint8_t hour, uint32_t now_s,
                   bool once_per_event) {
    if (!g_enrolled || frame_hash != g_enroll_hash) return REPLAY_NOT_ENROLLED;
    uint8_t verdict = REPLAY_OK;
    if (once_per_event && g_have_last && now_s - g_last_frame_s <= kReplayWindowS) {
        verdict = REPLAY_DUP_WINDOW;
    } else if (rssi <= g_median_rssi - kReplayGeometryDb ||
               rssi >= g_median_rssi + kReplayGeometryDb) {
        verdict = REPLAY_GEOMETRY;
    } else if (hour < 24 && g_enroll_obs > 0 &&
               g_enroll_hour_obs[hour] * 20 < g_enroll_obs) {
        verdict = REPLAY_WRONG_HOUR;
    }
    g_last_frame_s = now_s;
    g_have_last = true;
    return verdict;
}

const char *echo_fix_text(uint8_t verdict, bool static_code_device) {
    if (verdict == REPLAY_OK) return "No fix needed.";
    if (verdict == REPLAY_NOT_ENROLLED) return "Enroll this signal first (3 captures).";
    if (static_code_device) {
        return "This device uses static codes - anyone can copy and replay them. "
               "Replace it with a rolling-code device.";
    }
    return "This beacon is unauthenticated - any transmitter can imitate it. "
           "Treat its presence as a hint, not proof.";
}

bool mesh_anti_replay_accept(uint8_t sender, uint32_t seq) {
    MeshSender *s = nullptr;
    for (auto &m : g_mesh) {
        if (m.used && m.sender == sender) s = &m;
        if (s == nullptr && !m.used) s = &m;
        if (s != nullptr && s->used && s->sender == sender) break;
    }
    if (s == nullptr) return false;
    if (!s->used) {
        s->used = true;
        s->sender = sender;
        s->highest = seq;
        s->window = 1;
        return true;
    }
    if (seq > s->highest) {
        const uint32_t shift = seq - s->highest;
        s->window = shift >= 64 ? 0 : (s->window << shift);
        s->window |= 1;
        s->highest = seq;
        return true;
    }
    const uint32_t back = s->highest - seq;
    if (back >= 64) return false;  // too old
    const uint64_t bit = 1ull << back;
    if (s->window & bit) return false;  // already seen: replay
    s->window |= bit;
    return true;
}

void mesh_anti_replay_reset() { std::memset(g_mesh, 0, sizeof(g_mesh)); }

uint8_t meacon_check(int64_t gps_minus_rtc_s, uint8_t sats_now, uint8_t sats_prev,
                     uint32_t implied_speed_mps) {
    uint8_t flags = MEACON_NONE;
    const int64_t d = gps_minus_rtc_s < 0 ? -gps_minus_rtc_s : gps_minus_rtc_s;
    if (d > kMeaconDriftBoundS) flags |= MEACON_CLOCK_DRIFT;
    if (sats_prev >= 8 && sats_now <= 2) flags |= MEACON_SAT_COLLAPSE;
    if (implied_speed_mps > kMeaconTeleportMps) flags |= MEACON_TELEPORT;
    return flags;
}

int echo_integrity_score(int rssi_deviation_db, bool hour_matches, bool duplicate_seen) {
    int score = 100;
    if (rssi_deviation_db < 0) rssi_deviation_db = -rssi_deviation_db;
    if (rssi_deviation_db >= kReplayGeometryDb) score -= 50;
    else score -= rssi_deviation_db * 2;
    if (!hour_matches) score -= 25;
    if (duplicate_seen) score -= 25;
    return score < 0 ? 0 : score;
}

void echo_summary(char *buf, std::size_t n) {
    std::snprintf(buf, n, "Echo Guard (defensive only)\nReplay Watch: %s\nMesh anti-replay: on\nMeaconing Guard: on",
                  g_enrolled ? "signal enrolled" : "no signal enrolled");
}
