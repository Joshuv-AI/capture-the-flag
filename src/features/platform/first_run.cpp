// First-run checklist state machine (DC-5 / G8). Pure logic — see
// first_run.h for the governing rules.

#include "features/platform/first_run.h"

#include <cstring>

namespace ctf {
namespace firstrun {

namespace {

Record g_record;
uint8_t g_blob[kBlobSize];
bool g_blob_valid = false;

constexpr uint8_t kMagic[3] = {'F', 'R', '1'};  // + version byte below
constexpr uint8_t kVersion = 1;

bool valid_state(uint8_t s) {
    return s <= static_cast<uint8_t>(StepState::kSkipped);
}

} // namespace

Record &fr_record() { return g_record; }

void fr_reset_fresh(Record &rec) {
    for (int i = 0; i < kStepCount; ++i) {
        rec.state[i] = static_cast<uint8_t>(StepState::kOpen);
        rec.at[i] = 0;
    }
}

std::size_t fr_serialize(const Record &rec, uint8_t *out, std::size_t cap) {
    if (out == nullptr || cap < kBlobSize) return 0;
    out[0] = kMagic[0];
    out[1] = kMagic[1];
    out[2] = kMagic[2];
    out[3] = kVersion;
    std::size_t p = 4;
    for (int i = 0; i < kStepCount; ++i) {
        out[p++] = rec.state[i];
        const uint32_t v = rec.at[i];
        out[p++] = static_cast<uint8_t>(v & 0xff);
        out[p++] = static_cast<uint8_t>((v >> 8) & 0xff);
        out[p++] = static_cast<uint8_t>((v >> 16) & 0xff);
        out[p++] = static_cast<uint8_t>((v >> 24) & 0xff);
    }
    return p;
}

bool fr_deserialize(Record &rec, const uint8_t *in, std::size_t len) {
    if (in == nullptr || len < kBlobSize) return false;
    if (in[0] != kMagic[0] || in[1] != kMagic[1] || in[2] != kMagic[2] ||
        in[3] != kVersion)
        return false;
    Record tmp;
    std::size_t p = 4;
    for (int i = 0; i < kStepCount; ++i) {
        if (!valid_state(in[p])) return false;  // refuse, never half-apply
        tmp.state[i] = in[p++];
        tmp.at[i] = static_cast<uint32_t>(in[p]) |
                    (static_cast<uint32_t>(in[p + 1]) << 8) |
                    (static_cast<uint32_t>(in[p + 2]) << 16) |
                    (static_cast<uint32_t>(in[p + 3]) << 24);
        p += 4;
    }
    rec = tmp;
    return true;
}

bool fr_record_save() {
    if (fr_serialize(g_record, g_blob, sizeof(g_blob)) != kBlobSize)
        return false;
    g_blob_valid = true;
    return true;
}

bool fr_record_load() {
    if (!g_blob_valid) return false;
    return fr_deserialize(g_record, g_blob, sizeof(g_blob));
}

const uint8_t *fr_record_blob() { return g_blob; }

StepState fr_state(const Record &rec, Step step) {
    return static_cast<StepState>(rec.state[step]);
}

bool fr_any_open(const Record &rec, Step step) {
    return fr_state(rec, step) == StepState::kOpen;
}

namespace {

bool settle(Record &rec, Step step, StepState s, uint32_t now) {
    if (fr_state(rec, step) != StepState::kOpen) return false;  // terminal
    rec.state[step] = static_cast<uint8_t>(s);
    rec.at[step] = now;
    if (&rec == &g_record) fr_record_save();
    return true;
}

} // namespace

bool fr_complete(Record &rec, Step step, uint32_t now) {
    return settle(rec, step, StepState::kCompleted, now);
}

bool fr_skip(Record &rec, Step step, uint32_t now) {
    return settle(rec, step, StepState::kSkipped, now);
}

// --- Hold gate ----------------------------------------------------------

bool HoldGate::tick(uint32_t dt_ms) {
    const int32_t dt = static_cast<int32_t>(dt_ms);
    if (pressing_) {
        if (elapsed_ms_ < static_cast<int32_t>(hold_ms_)) elapsed_ms_ += dt;
    } else {
        elapsed_ms_ -= dt * 2;  // drains faster than it fills (widget rule)
    }
    if (elapsed_ms_ < 0) elapsed_ms_ = 0;
    if (elapsed_ms_ > static_cast<int32_t>(hold_ms_))
        elapsed_ms_ = static_cast<int32_t>(hold_ms_);
    if (pressing_ && !fired_ && elapsed_ms_ >= static_cast<int32_t>(hold_ms_)) {
        fired_ = true;
        return true;
    }
    if (!pressing_ && elapsed_ms_ == 0) fired_ = false;  // re-arm after drain
    return false;
}

int HoldGate::fill_pct() const {
    if (hold_ms_ == 0) return 100;
    return static_cast<int>((elapsed_ms_ * 100) /
                            static_cast<int32_t>(hold_ms_));
}

// --- Step 1 ---------------------------------------------------------------

SdPhase fr_sd_phase(bool card_present, bool card_usable, bool prep_done) {
    if (!card_present) return SdPhase::kNoCard;
    if (prep_done) return SdPhase::kFormatted;
    if (card_usable) return SdPhase::kReady;
    return SdPhase::kNeedsPrep;
}

bool fr_sd_try_complete(Record &rec, bool card_present, bool card_usable,
                        bool prep_done, uint32_t now) {
    const SdPhase ph = fr_sd_phase(card_present, card_usable, prep_done);
    if (ph != SdPhase::kReady && ph != SdPhase::kFormatted) return false;
    return fr_complete(rec, kStepSdCard, now);
}

// --- Step 2 ---------------------------------------------------------------

bool fr_pack_attempt(Record &rec, PackOutcome outcome, uint32_t now) {
    // Honest completion: only a pack that verified AND loaded counts.
    // Anything else leaves the step open — never marked done.
    if (outcome != PackOutcome::kVerifiedLoaded) return false;
    return fr_complete(rec, kStepFirstPack, now);
}

// --- Steps 3–5 --------------------------------------------------------------

bool fr_sentry_ack(Record &rec, uint32_t now) {
    return fr_complete(rec, kStepSentryWindow, now);
}

bool fr_dashboard_connected(Record &rec, uint32_t now) {
    return fr_complete(rec, kStepDashConnect, now);
}

bool fr_agent_paired(Record &rec, uint32_t now) {
    return fr_complete(rec, kStepAgentPair, now);
}

// --- Surfacing ----------------------------------------------------------------

int fr_open_count(const Record &rec) {
    int n = 0;
    for (int i = 0; i < kStepCount; ++i)
        if (rec.state[i] == static_cast<uint8_t>(StepState::kOpen)) ++n;
    return n;
}

std::string fr_open_steps_line(const Record &rec) {
    if (fr_open_count(rec) == 0) return "";
    std::string out = "First run: still to do —";
    bool first = true;
    for (int i = 0; i < kStepCount; ++i) {
        if (rec.state[i] != static_cast<uint8_t>(StepState::kOpen)) continue;
        out += first ? " " : ", ";
        out += fr_step_name(static_cast<Step>(i));
        first = false;
    }
    return out;
}

const char *fr_step_name(Step step) {
    switch (step) {
        case kStepSdCard: return "SD card";
        case kStepFirstPack: return "First definition pack";
        case kStepSentryWindow: return "Sentry learning window";
        case kStepDashConnect: return "First dashboard connect";
        case kStepAgentPair: return "Agent pairing (optional)";
        default: return "";
    }
}

const char *fr_step_blurb(Step step) {
    switch (step) {
        case kStepSdCard:
            return "Insert an SD card so detections can be logged. A blank "
                   "or wrong-format card is prepared here — formatting "
                   "needs a press-and-hold confirm, never happens silently.";
        case kStepFirstPack:
            return "Load the starter definition pack. This step completes "
                   "only when a pack verifies and loads; until then the "
                   "detectors run on built-in data and say so.";
        case kStepSentryWindow:
            return "Sentry is always on — there is no toggle. It is "
                   "learning this place first; alerts on new-thing classes "
                   "start when the baseline closes. The posture indicator "
                   "on the home screen shows which state it is in.";
        case kStepDashConnect:
            return "Connect the dashboard once from a computer or phone. "
                   "Connecting also sets the device clock from the "
                   "dashboard session.";
        case kStepAgentPair:
            return "Optional. Pair an agent-control client, or skip this "
                   "forever — agent control stays off, which is a complete "
                   "state, not a missing piece.";
        default: return "";
    }
}

const char *fr_state_word(StepState s) {
    switch (s) {
        case StepState::kOpen: return "open";
        case StepState::kCompleted: return "done";
        case StepState::kSkipped: return "skipped";
    }
    return "open";
}

std::string fr_to_json(const Record &rec) {
    std::string out = "{\"firstrun\":{\"steps\":[";
    for (int i = 0; i < kStepCount; ++i) {
        if (i) out += ",";
        out += "{\"step\":";
        out += std::to_string(i);
        out += ",\"name\":\"";
        out += fr_step_name(static_cast<Step>(i));
        out += "\",\"state\":\"";
        out += fr_state_word(fr_state(rec, static_cast<Step>(i)));
        out += "\",\"at\":";
        out += std::to_string(rec.at[i]);
        out += "}";
    }
    out += "],\"open\":";
    out += std::to_string(fr_open_count(rec));
    out += "}}";
    return out;
}

bool fr_json_step_state(const std::string &json, Step step, StepState &out) {
    // Locate this step's object in fr_to_json output and read its word.
    const std::string key = "\"step\":" + std::to_string(step) + ",";
    const std::size_t pos = json.find(key);
    if (pos == std::string::npos) return false;
    const std::size_t spos = json.find("\"state\":\"", pos);
    if (spos == std::string::npos) return false;
    const std::size_t v = spos + 9;
    const std::size_t e = json.find('"', v);
    if (e == std::string::npos) return false;
    const std::string word = json.substr(v, e - v);
    if (word == "open") out = StepState::kOpen;
    else if (word == "done") out = StepState::kCompleted;
    else if (word == "skipped") out = StepState::kSkipped;
    else return false;
    return true;
}

} // namespace firstrun
} // namespace ctf
