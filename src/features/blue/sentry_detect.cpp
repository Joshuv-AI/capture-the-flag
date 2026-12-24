#include "sentry_detect.h"

#include <cstdio>
#include <cstring>

namespace {
// ---- pairing ----
constexpr std::size_t kPairSrcCap = 12;
constexpr std::size_t kPairAlertCap = 8;
struct PairSrc {
    char id[18];
    uint32_t times[kPairingRepeatCount];
    uint8_t count;
    bool alerted_once;
};
PairSrc g_pair_src[kPairSrcCap];
std::size_t g_pair_src_count = 0;
PairingAlert g_pair_alerts[kPairAlertCap];
std::size_t g_pair_head = 0, g_pair_tail = 0;
uint32_t g_pair_total = 0;

void pair_push(const PairingAlert &a) {
    const std::size_t next = (g_pair_head + 1) % kPairAlertCap;
    if (next == g_pair_tail) return;  // full: drop, never block
    g_pair_alerts[g_pair_head] = a;
    g_pair_head = next;
    ++g_pair_total;
}

// ---- probing ----
constexpr std::size_t kProbeSrcCap = 12;
struct ProbeSrc {
    char id[18];
    uint32_t times[kProbingKnockCount];
    uint8_t count;
    bool alerted;
};
ProbeSrc g_probe_src[kProbeSrcCap];
std::size_t g_probe_src_count = 0;
ProbingAlert g_probe_alerts[kPairAlertCap];
std::size_t g_probe_head = 0, g_probe_tail = 0;

// ---- door ----
bool g_door_present = false;
constexpr std::size_t kDoorCap = 8;
struct DoorEvent {
    char id[24];
    uint32_t now_s;
};
DoorEvent g_doors[kDoorCap];
std::size_t g_door_head = 0, g_door_tail = 0;
uint32_t g_door_total = 0, g_door_ignored = 0;
}  // namespace

void pairing_reset() {
    g_pair_src_count = 0;
    g_pair_head = g_pair_tail = 0;
    g_pair_total = 0;
    for (auto &s : g_pair_src) s = PairSrc{};
}

void pairing_observe(const char *source_id, uint8_t kind, uint32_t now_s) {
    PairSrc *src = nullptr;
    for (std::size_t i = 0; i < g_pair_src_count; ++i) {
        if (std::strcmp(g_pair_src[i].id, source_id) == 0) src = &g_pair_src[i];
    }
    if (src == nullptr) {
        if (g_pair_src_count >= kPairSrcCap) return;
        src = &g_pair_src[g_pair_src_count++];
        *src = PairSrc{};
        std::snprintf(src->id, sizeof(src->id), "%s", source_id);
    }
    // Slide the repeat window.
    uint8_t kept = 0;
    for (uint8_t i = 0; i < src->count; ++i) {
        if (now_s - src->times[i] <= kPairingRepeatWindowS) src->times[kept++] = src->times[i];
    }
    src->count = kept;
    if (src->count < kPairingRepeatCount) src->times[src->count++] = now_s;

    PairingAlert a{};
    std::snprintf(a.target, sizeof(a.target), "%s", source_id);
    a.kind = kind;
    a.attempts = src->count;
    a.now_s = now_s;
    if (!src->alerted_once) {
        // A single attempt is itself the detection (spec det 3).
        src->alerted_once = true;
        a.repeat = false;
        pair_push(a);
    } else if (src->count >= kPairingRepeatCount) {
        a.repeat = true;
        pair_push(a);
        src->count = 0;  // re-arm the repeat window after escalating
    }
}

bool pairing_poll_alert(PairingAlert &out) {
    if (g_pair_tail == g_pair_head) return false;
    out = g_pair_alerts[g_pair_tail];
    g_pair_tail = (g_pair_tail + 1) % kPairAlertCap;
    return true;
}

uint32_t pairing_alert_total() { return g_pair_total; }

void probing_reset() {
    g_probe_src_count = 0;
    g_probe_head = g_probe_tail = 0;
    for (auto &s : g_probe_src) s = ProbeSrc{};
}

void probing_observe(const char *source_id, uint32_t now_s) {
    ProbeSrc *src = nullptr;
    for (std::size_t i = 0; i < g_probe_src_count; ++i) {
        if (std::strcmp(g_probe_src[i].id, source_id) == 0) src = &g_probe_src[i];
    }
    if (src == nullptr) {
        if (g_probe_src_count >= kProbeSrcCap) return;
        src = &g_probe_src[g_probe_src_count++];
        *src = ProbeSrc{};
        std::snprintf(src->id, sizeof(src->id), "%s", source_id);
    }
    uint8_t kept = 0;
    for (uint8_t i = 0; i < src->count; ++i) {
        if (now_s - src->times[i] <= kProbingWindowS) src->times[kept++] = src->times[i];
    }
    src->count = kept;
    if (kept == 0) src->alerted = false;  // quiet window re-arms the source
    if (src->count < kProbingKnockCount) src->times[src->count++] = now_s;
    if (src->count >= kProbingKnockCount && !src->alerted) {
        src->alerted = true;
        ProbingAlert a{};
        std::snprintf(a.source, sizeof(a.source), "%s", source_id);
        a.knocks = src->count;
        a.now_s = now_s;
        const std::size_t next = (g_probe_head + 1) % kPairAlertCap;
        if (next != g_probe_tail) {
            g_probe_alerts[g_probe_head] = a;
            g_probe_head = next;
        }
    }
}

bool probing_poll_alert(ProbingAlert &out) {
    if (g_probe_tail == g_probe_head) return false;
    out = g_probe_alerts[g_probe_tail];
    g_probe_tail = (g_probe_tail + 1) % kPairAlertCap;
    return true;
}

void door_trigger_reset() {
    g_door_head = g_door_tail = 0;
    g_door_total = g_door_ignored = 0;
}

void door_sensor_set_present(bool present) { g_door_present = present; }
bool door_sensor_present() { return g_door_present; }

bool door_trigger_live(char *label_out, std::size_t label_n) {
    if (g_door_present) return true;
    // Gray-out label in general words only — never a model/part name.
    if (label_out != nullptr) std::snprintf(label_out, label_n, "needs a door sensor");
    return false;
}

void door_observe_trigger(const char *door_id, uint32_t now_s) {
    if (!g_door_present) {
        ++g_door_ignored;
        return;
    }
    const std::size_t next = (g_door_head + 1) % kDoorCap;
    if (next == g_door_tail) return;
    std::snprintf(g_doors[g_door_head].id, sizeof(g_doors[g_door_head].id), "%s", door_id);
    g_doors[g_door_head].now_s = now_s;
    g_door_head = next;
    ++g_door_total;
}

bool door_poll_trigger(char *door_id_out, std::size_t n, uint32_t &now_s_out) {
    if (g_door_tail == g_door_head) return false;
    std::snprintf(door_id_out, n, "%s", g_doors[g_door_tail].id);
    now_s_out = g_doors[g_door_tail].now_s;
    g_door_tail = (g_door_tail + 1) % kDoorCap;
    return true;
}

uint32_t door_trigger_total() { return g_door_total; }
uint32_t door_trigger_ignored() { return g_door_ignored; }
