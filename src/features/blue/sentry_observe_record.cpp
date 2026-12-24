#include "sentry_observe_record.h"

#include <cstdio>
#include <cstring>

namespace {
constexpr std::size_t kRingCap = 20;  // DRAM budget: trimmed from 64 (link overflow)
constexpr std::size_t kUnknownCap = 12;  // DRAM budget: trimmed from 32

ObsRecord g_ring[kRingCap];
std::size_t g_head = 0, g_count = 0;
ObsRecord g_unknown[kUnknownCap];
std::size_t g_u_head = 0, g_u_count = 0;

ObsRecordSinkFn g_sink = nullptr;
bool g_card = false;
bool g_credential_flow = false;
uint32_t g_dropped_full = 0;
uint32_t g_suppressed_credential = 0;
uint32_t g_labels[10] = {};  // indexed by ObsOutcome (0..9)
uint32_t g_nm_kept = 0, g_nm_dropped = 0;
uint32_t g_nm_day = 0, g_nm_day_count = 0, g_nm_seen = 0;

void ring_push(const ObsRecord &rec) {
    // Internal tier = summaries + labels ONLY: strip the fields the
    // summary tier must not carry (inference text, coordinates).
    ObsRecord s = rec;
    s.inference[0] = 0;
    s.inference_confidence = 0;
    s.has_coords = false;
    s.lat = s.lon = 0.0f;
    g_ring[(g_head + g_count) % kRingCap] = s;
    if (g_count < kRingCap) ++g_count;
    else g_head = (g_head + 1) % kRingCap;
}

ObsRecord *latest_for(const char *peer_id) {
    for (std::size_t k = g_count; k-- > 0;) {
        ObsRecord &r = g_ring[(g_head + k) % kRingCap];
        if (std::strcmp(r.peer_id, peer_id) == 0) return &r;
    }
    return nullptr;
}

void emit_full(const ObsRecord &rec) {
    if (g_card && g_sink != nullptr) {
        if (!g_sink(rec)) ++g_dropped_full;  // write failed: counted
    } else {
        ++g_dropped_full;  // cardless/unbound: full tier not logging, stated
    }
}
}  // namespace

void obsrec_bind_sink(ObsRecordSinkFn fn) { g_sink = fn; }
void obsrec_set_card_present(bool present) { g_card = present; }
bool obsrec_card_present() { return g_card; }
bool obsrec_full_logging() { return g_card && g_sink != nullptr; }
uint32_t obsrec_dropped_full() { return g_dropped_full; }

void obsrec_set_credential_flow(bool active) { g_credential_flow = active; }
bool obsrec_credential_flow_active() { return g_credential_flow; }
uint32_t obsrec_suppressed_credential() { return g_suppressed_credential; }

void obsrec_emit(const ObsRecord &rec) {
    if (g_credential_flow) {
        ++g_suppressed_credential;  // no extra logging on credential flows
        return;
    }
    emit_full(rec);
    ring_push(rec);
    if (rec.outcome < 10 && rec.outcome != OUT_UNLABELED) ++g_labels[rec.outcome];
}

bool obsrec_label(const char *peer_id, uint8_t outcome) {
    ObsRecord *r = latest_for(peer_id);
    if (r == nullptr) return false;
    if (r->outcome < 10 && r->outcome != OUT_UNLABELED) --g_labels[r->outcome];
    r->outcome = outcome;
    if (outcome < 10 && outcome != OUT_UNLABELED) ++g_labels[outcome];
    return true;
}

uint32_t obsrec_label_count(uint8_t outcome) {
    return outcome < 10 ? g_labels[outcome] : 0;
}

// ---- agent-run bench labels ----
constexpr std::size_t kAgentCap = 16;  // DRAM budget
AgentLabel g_agent[kAgentCap];
std::size_t g_agent_head = 0, g_agent_count = 0;
uint32_t g_agent_total = 0;

void obsrec_label_agent_run(const char *peer_id, uint8_t det_class, uint8_t agr_outcome,
                            uint32_t seq, const char *checkpoint, uint32_t now_s) {
    if (g_credential_flow) {
        ++g_suppressed_credential;
        return;
    }
    if (agr_outcome < OUT_AGENT_PASS || agr_outcome > OUT_AGENT_ASSERT_FAIL) return;
    // Deliberate labels: NO sampling, NO near-miss cap — every run
    // label is counted and lands in the corpus + the record slot.
    AgentLabel a{};
    a.now_s = now_s;
    a.seq = seq;
    std::snprintf(a.checkpoint, sizeof(a.checkpoint), "%s", checkpoint ? checkpoint : "");
    std::snprintf(a.peer_id, sizeof(a.peer_id), "%s", peer_id ? peer_id : "");
    a.det_class = det_class;
    a.agr_outcome = agr_outcome;
    g_agent[(g_agent_head + g_agent_count) % kAgentCap] = a;
    if (g_agent_count < kAgentCap) ++g_agent_count;
    else g_agent_head = (g_agent_head + 1) % kAgentCap;
    ++g_agent_total;

    ObsRecord r{};
    r.now_s = now_s;
    std::snprintf(r.peer_id, sizeof(r.peer_id), "%s", a.peer_id);
    r.det_class = det_class;
    r.outcome = agr_outcome;  // the SAME outcome/label slot
    r.label_source = LBL_AGENT_RUN;
    obsrec_emit(r);
}

uint32_t obsrec_agent_label_count() { return g_agent_total; }
std::size_t obsrec_agent_label_stored() { return g_agent_count; }

bool obsrec_agent_label_at(std::size_t i, AgentLabel &out) {
    if (i >= g_agent_count) return false;
    out = g_agent[(g_agent_head + i) % kAgentCap];
    return true;
}

void obsrec_near_miss(const ObsRecord &rec) {
    if (g_credential_flow) {
        ++g_suppressed_credential;
        return;
    }
    const uint32_t day = rec.now_s / 86400;
    if (day != g_nm_day) {
        g_nm_day = day;
        g_nm_day_count = 0;
    }
    ++g_nm_seen;
    // Deterministic 1-in-4 sampling, then the ~200/day cap.
    if (g_nm_seen % kNearMissSampleDivisor != 0 || g_nm_day_count >= kNearMissDailyCap) {
        ++g_nm_dropped;
        return;
    }
    ObsRecord r = rec;
    r.outcome = OUT_NEAR_MISS;
    ++g_nm_day_count;
    ++g_nm_kept;
    emit_full(r);
    ring_push(r);
    ++g_labels[OUT_NEAR_MISS];
}

uint32_t obsrec_near_miss_kept() { return g_nm_kept; }
uint32_t obsrec_near_miss_dropped() { return g_nm_dropped; }

void obsrec_unknown_sig(const ObsRecord &rec) {
    if (g_credential_flow) {
        ++g_suppressed_credential;
        return;
    }
    ObsRecord r = rec;
    r.obs_class = OBS_CLASS_UNKNOWN;  // unknown class kept, first-class
    r.outcome = OUT_UNKNOWN_SIG;
    emit_full(r);
    ring_push(r);
    ++g_labels[OUT_UNKNOWN_SIG];
    g_unknown[(g_u_head + g_u_count) % kUnknownCap] = r;
    if (g_u_count < kUnknownCap) ++g_u_count;
    else g_u_head = (g_u_head + 1) % kUnknownCap;
}

std::size_t obsrec_unknown_count() { return g_u_count; }

bool obsrec_unknown_at(std::size_t i, ObsRecord &out) {
    if (i >= g_u_count) return false;
    out = g_unknown[(g_u_head + i) % kUnknownCap];
    return true;
}

struct LinkEntry {
    char peer_id[18];
    char inference[24];
    uint8_t confidence;
    uint32_t now_s;
};
constexpr std::size_t kLinkCap = 16;
LinkEntry g_links[kLinkCap];
std::size_t g_link_count = 0;

void obsrec_link_inference(const char *peer_id, const char *inference,
                           uint8_t confidence_pct, uint32_t now_s) {
    if (g_credential_flow) {
        ++g_suppressed_credential;
        return;
    }
    LinkEntry *e = nullptr;
    for (std::size_t i = 0; i < g_link_count; ++i) {
        if (std::strcmp(g_links[i].peer_id, peer_id) == 0) e = &g_links[i];
    }
    if (e == nullptr) {
        if (g_link_count >= kLinkCap) return;
        e = &g_links[g_link_count++];
        *e = LinkEntry{};
        std::snprintf(e->peer_id, sizeof(e->peer_id), "%s", peer_id);
    }
    // Inference lives ONLY in inference fields, WITH confidence —
    // never merged into identity/fact fields.
    std::snprintf(e->inference, sizeof(e->inference), "%s", inference);
    e->confidence = confidence_pct > 100 ? 100 : confidence_pct;
    e->now_s = now_s;
    // The full-tier record carries the inference; the internal ring
    // gets the summary only (ring_push strips inference/coords).
    ObsRecord r{};
    r.now_s = now_s;
    std::snprintf(r.peer_id, sizeof(r.peer_id), "%s", peer_id);
    std::snprintf(r.inference, sizeof(r.inference), "%s", inference);
    r.inference_confidence = e->confidence;
    emit_full(r);
    ring_push(r);
}

bool obsrec_link_for(const char *peer_id, char *inference_out, std::size_t n,
                     uint8_t &confidence_pct_out) {
    for (std::size_t i = 0; i < g_link_count; ++i) {
        if (std::strcmp(g_links[i].peer_id, peer_id) == 0) {
            std::snprintf(inference_out, n, "%s", g_links[i].inference);
            confidence_pct_out = g_links[i].confidence;
            return true;
        }
    }
    return false;
}

std::size_t obsrec_ring_count() { return g_count; }

bool obsrec_ring_at(std::size_t i, ObsRecord &out) {
    if (i >= g_count) return false;
    out = g_ring[(g_head + i) % kRingCap];
    return true;
}

void obsrec_reset() {
    g_head = g_count = 0;
    g_u_head = g_u_count = 0;
    g_agent_head = g_agent_count = 0;
    g_agent_total = 0;
    g_link_count = 0;
    g_dropped_full = 0;
    g_suppressed_credential = 0;
    for (auto &c : g_labels) c = 0;
    g_nm_kept = g_nm_dropped = 0;
    g_nm_day = g_nm_day_count = g_nm_seen = 0;
}

void obsrec_wipe() { obsrec_reset(); }
