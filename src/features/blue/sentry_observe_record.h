#pragma once

#include <cstddef>
#include <cstdint>

// Structured observation records — Sentry side (adopted Dec 24,
// 2026, 4:36 AM ET: the logging-for-improvement analysis, both
// tiers). This is the record Sentry's learning loop runs on:
//   - typed fields: RSSI, channel, peer ID, corroboration score;
//   - an outcome/label field on detections (the feedback signal);
//   - the UNKNOWN class is kept, never dropped — unknowns are
//     captured for the definition-pack pipeline;
//   - per-identity linkage: inferences are stored WITH a
//     confidence value, in inference fields only — never merged
//     into identity/fact fields, never presented as facts.
// Tiering (platform Logging & export architecture): SD tier holds
// FULL records; the internal tier holds SUMMARIES AND LABELS ONLY
// (this module's ring). Cardless = the full tier is NOT logging,
// and that state is shown honestly (obsrec_full_logging() /
// obsrec_dropped_full()), never papered over.
//
// DEPENDENCY (Lane 1B, logged in BUILD-LOG-2026-12-24.md): the
// canonical structured-observation-record header is being built on
// branch lane/observation-record (off lane/platform-logging, whose
// ctf::LogStore at src/features/platform/log_store.h HAS landed).
// Lane 1B's header had NOT landed when this was written, so this
// file stubs the record shape to the adopted spec; when Lane 1B's
// header lands, this stub is replaced by an adapter over it and
// the Sentry call sites below do not change.
//
// RULE: no extra logging on credential-capture flows. While a
// credential-capture flow is active (obsrec_set_credential_flow),
// this module records NOTHING — records are suppressed and counted
// (obsrec_suppressed_credential()), never written anywhere.

enum ObsOutcome : uint8_t {
    OUT_UNLABELED = 0,
    OUT_TRUE_ALERT,    // user/professional confirmed: real event
    OUT_FALSE_ALARM,   // labeled: fired, was nothing
    OUT_BENIGN_KNOWN,  // labeled: known/expected device or behaviour
    OUT_NEAR_MISS,     // sampled near-miss record (below threshold)
    OUT_UNKNOWN_SIG,   // unknown signature, captured for pack pipeline
    // Agent-run bench labels (locked addition, Joshua Dec 24, 2026,
    // 5:01 AM ET): appended values in the SAME outcome slot — the
    // format is not forked. The spec/briefs lane owns the final
    // label taxonomy; these are the producer-side values it maps.
    OUT_AGENT_PASS = 6,
    OUT_AGENT_FAIL = 7,
    OUT_AGENT_CRASH = 8,
    OUT_AGENT_ASSERT_FAIL = 9,
};

// Who produced a record's label. Absorbed into ObsRecord's padding:
// the record's size does not change.
enum ObsLabelSource : uint8_t {
    LBL_USER = 0,      // user / professional label (or unlabeled)
    LBL_AGENT_RUN = 1, // deliberate label from an agent-control bench run
};

enum ObsClass : uint8_t {
    OBS_CLASS_KNOWN = 0,
    OBS_CLASS_UNKNOWN = 1,  // kept, first-class — feeds pack building
};

constexpr std::size_t kNearMissDailyCap = 200;  // ~200/day cap (adopted spec)
constexpr uint8_t kNearMissSampleDivisor = 4;   // deterministic 1-in-4 sampling

struct ObsRecord {
    uint32_t now_s;
    char peer_id[18];
    uint8_t medium;      // EvidenceChannel bit of the primary channel
    uint8_t channel_no;  // Wi-Fi channel / 0 = n/a
    int8_t rssi;
    uint8_t det_class;   // SentryDetClass, or 0 for non-alert records
    uint8_t score;       // corroboration score at record time
    uint8_t outcome;     // ObsOutcome — the label field
    uint8_t obs_class;   // ObsClass — unknown is kept, not dropped
    uint8_t label_source;  // ObsLabelSource (padding-absorbed)
    // Per-identity linkage inference: a GUESS with its confidence
    // (0-100), stored only here. 0 = no inference recorded.
    char inference[24];
    uint8_t inference_confidence;
    bool has_coords;  // position only from a real fix, never faked
    float lat;
    float lon;
};

// Full-tier (SD) sink — Lane 1B/Lane 1 integration point. Bound by
// the app layer over ctf::LogStore (LogTier::kDetailedSdGated).
// Return true only on a verified write.
using ObsRecordSinkFn = bool (*)(const ObsRecord &rec);
void obsrec_bind_sink(ObsRecordSinkFn fn);
// Card state, reported by the storage lane (auto-detected, like
// adapters): the full tier writes only when a card is present.
void obsrec_set_card_present(bool present);
bool obsrec_card_present();
// Honesty surface: is the FULL tier actually recording right now?
bool obsrec_full_logging();
uint32_t obsrec_dropped_full();  // full records lost to cardless/unbound sink

// Credential-capture guard: while true, NOTHING is recorded.
void obsrec_set_credential_flow(bool active);
bool obsrec_credential_flow_active();
uint32_t obsrec_suppressed_credential();

// Emit an observation (alert records, near-misses, unknowns all
// flow through here). Full record goes to the SD sink when
// logging; a summary (identity/class/score/outcome/rssi only —
// inference detail and coords stay out of the internal tier) is
// kept in the internal ring either way.
void obsrec_emit(const ObsRecord &rec);

// Outcome labels: attach a label to the most recent record for a
// peer (the detection the user/professional is judging). Labels
// are the improvement signal — counted per outcome.
bool obsrec_label(const char *peer_id, uint8_t outcome);
uint32_t obsrec_label_count(uint8_t outcome);

// Sampled near-misses: detections that scored below the alert
// threshold. Deterministic 1-in-4 sampling AND the ~200/day cap;
// over-cap and unsampled near-misses are counted, never silent.
void obsrec_near_miss(const ObsRecord &rec);
uint32_t obsrec_near_miss_kept();
uint32_t obsrec_near_miss_dropped();

// Unknown-signature capture for the pack pipeline: an observation
// whose signature no loaded pack (and no built-in table) names.
// Captured as OBS_CLASS_UNKNOWN / OUT_UNKNOWN_SIG records and held
// for export to pack building (obsrec_unknown_at, oldest first).
void obsrec_unknown_sig(const ObsRecord &rec);
std::size_t obsrec_unknown_count();
bool obsrec_unknown_at(std::size_t i, ObsRecord &out);

// Per-identity linkage: record an inference ABOUT a peer, with its
// confidence. Inferences live in the linkage store (working state,
// below) and in the FULL (SD) record's inference fields — never in
// identity/fact fields, and never in the internal summary ring.
void obsrec_link_inference(const char *peer_id, const char *inference,
                           uint8_t confidence_pct, uint32_t now_s);
// Read back a stored inference. False when none exists for the peer.
bool obsrec_link_for(const char *peer_id, char *inference_out, std::size_t n,
                     uint8_t &confidence_pct_out);

// ---- Agent-run bench labels (locked addition, Dec 24, 2026) ----
// Agent-control bench runs feed Sentry outcome labels AUTOMATICALLY:
// pass / fail / crash / assert-fail, each with its run sequence
// number and checkpoint reference. These are DELIBERATE labels —
// they are NOT subject to the near-miss sampling or the ~200/day
// near-miss cap (that cap is for ambient near-misses only). They
// land in the SAME outcome/label slot of the SAME record format
// (outcome = OUT_AGENT_*, label_source = LBL_AGENT_RUN); the
// sequence + checkpoint references live in the SentryLabel corpus
// below, which is part of this record system — no format fork.
struct AgentLabel {
    uint32_t now_s;
    uint32_t seq;          // agent-run sequence number
    char checkpoint[13];   // checkpoint reference (truncated, stated)
    char peer_id[18];      // subject the run exercised
    uint8_t det_class;     // SentryDetClass under test
    uint8_t agr_outcome;   // OUT_AGENT_* value
};
void obsrec_label_agent_run(const char *peer_id, uint8_t det_class, uint8_t agr_outcome,
                            uint32_t seq, const char *checkpoint, uint32_t now_s);
uint32_t obsrec_agent_label_count();  // cumulative, never capped/sampled
std::size_t obsrec_agent_label_stored();
bool obsrec_agent_label_at(std::size_t i, AgentLabel &out);  // oldest first

// Internal ring (summaries + labels only).
std::size_t obsrec_ring_count();
bool obsrec_ring_at(std::size_t i, ObsRecord &out);  // oldest first
void obsrec_reset();
void obsrec_wipe();
