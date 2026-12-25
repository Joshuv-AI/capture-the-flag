// Mission Framework — implementation (see mission.h). Konan lane,
// Dec 24, 2026. Orchestrates existing engines; owns NO sensing of
// its own (continuity law: every step routes into a shipped module).
#include "features/mission.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cstdlib>

namespace mission {

const char *step_kind_name(StepKind k) {
    switch (k) {
        case StepKind::kWifiCensus: return "wifi-census";
        case StepKind::kBannerRecon: return "banner-recon";
        case StepKind::kBleCensus: return "ble-census";
        case StepKind::kRfSweep: return "rf-sweep";
        case StepKind::kPostureSummary: return "posture-summary";
        case StepKind::kLogExport: return "log-export";
        case StepKind::kPackSnapshot: return "pack-snapshot";
        case StepKind::kSelfTest: return "self-test";
        case StepKind::kAwaitUserHold: return "user-hold";
        case StepKind::kAgentGate: return "agent-gate";
        case StepKind::kBeaconSpamList: return "beacon-spam-list";
        case StepKind::kKarmaGather: return "karma-gather";
        case StepKind::kPortalTease: return "portal-tease";
        case StepKind::kCanListen: return "can-listen";
        case StepKind::kMeshShare: return "mesh-share";
    }
    return "?";
}

// ------------------------------------------------- builtin recipes
namespace {
const Step kArrivalSteps[] = {
    {StepKind::kWifiCensus, 45000, ""},
    {StepKind::kBannerRecon, 60000, ""},
    {StepKind::kBleCensus, 30000, ""},
    {StepKind::kPostureSummary, 10000, ""},
    {StepKind::kLogExport, 15000, "arrival"},
};
const Step kPerimeterSteps[] = {
    {StepKind::kRfSweep, 30000, "cycle"},
    {StepKind::kPostureSummary, 10000, "baseline"},
    {StepKind::kMeshShare, 10000, ""},
    {StepKind::kLogExport, 15000, "perimeter"},
};
const Step kPartySteps[] = {
    {StepKind::kAwaitUserHold, 0, "enable emissions"},
    {StepKind::kBeaconSpamList, 30000, "party-list"},
    {StepKind::kKarmaGather, 45000, ""},
    {StepKind::kPortalTease, 15000, ""},
    {StepKind::kAwaitUserHold, 0, "disable emissions"},
};
const Step kBenchSteps[] = {
    {StepKind::kSelfTest, 60000, ""},
    {StepKind::kLogExport, 15000, "bench"},
};
}  // namespace

std::size_t builtin_count() { return 4; }

static Mission make_builtin(std::size_t i) {
    Mission m{};
    switch (i) {
        case 0:
            std::snprintf(m.name, sizeof(m.name), "arrival-probe");
            std::snprintf(m.description, sizeof(m.description),
                          "census the place, banner the talkers, posture, log");
            m.steps.assign(kArrivalSteps, kArrivalSteps + 5);
            break;
        case 1:
            std::snprintf(m.name, sizeof(m.name), "perimeter");
            std::snprintf(m.description, sizeof(m.description),
                          "sweep cycle + baseline + swarm share + log");
            m.steps.assign(kPerimeterSteps, kPerimeterSteps + 4);
            break;
        case 2:
            std::snprintf(m.name, sizeof(m.name), "pirate-party");
            std::snprintf(m.description, sizeof(m.description),
                          "hold-gated ambient presence ops");
            m.steps.assign(kPartySteps, kPartySteps + 5);
            break;
        default:
            std::snprintf(m.name, sizeof(m.name), "bench-selftest");
            std::snprintf(m.description, sizeof(m.description),
                          "full self-tests + log bundle");
            m.steps.assign(kBenchSteps, kBenchSteps + 2);
            break;
    }
    return m;
}

Mission builtin_at(std::size_t i) { return make_builtin(i); }

// -------------------------------------------------- (de)serialization
// Text form (pack friendly, one directive per line):
//   MISSION name
//   DESC description text
//   STEP <kind> <timeout_ms> <arg?>
std::string mission_serialize(const Mission &m) {
    std::string o = "MISSION " + std::string(m.name) + "\n";
    o += "DESC " + std::string(m.description) + "\n";
    for (const auto &s : m.steps) {
        o += "STEP " + std::string(step_kind_name(s.kind)) + " " +
             std::to_string(s.timeout_ms);
        if (s.arg[0] != '\0') o += " " + std::string(s.arg);
        o += "\n";
    }
    return o;
}

bool mission_parse(const std::string &text, Mission &out) {
    out.steps.clear();
    out.name[0] = '\0';
    out.description[0] = '\0';
    bool saw_mission = false;
    std::size_t pos = 0;
    while (pos <= text.size()) {
        std::size_t nl = text.find('\n', pos);
        if (nl == std::string::npos) nl = text.size();
        std::string line = text.substr(pos, nl - pos);
        pos = nl + 1;
        if (line.compare(0, 8, "MISSION ") == 0) {
            std::string nm = line.substr(8);
            nm.erase(std::remove_if(nm.begin(), nm.end(),
                                    [](unsigned char c) { return c < 0x20; }),
                     nm.end());
            if (nm.empty() || nm.size() >= sizeof(out.name)) return false;
            std::snprintf(out.name, sizeof(out.name), "%s", nm.c_str());
            saw_mission = true;
        } else if (line.compare(0, 5, "DESC ") == 0) {
            std::snprintf(out.description, sizeof(out.description), "%.*s",
                          (int)sizeof(out.description) - 1,
                          line.c_str() + 5);
        } else if (line.compare(0, 5, "STEP ") == 0) {
            // parse: kind timeout [arg]
            std::string kind_s, timeout_s, arg_s;
            std::size_t p1 = line.find(' ', 5);
            if (p1 == std::string::npos) return false;
            std::size_t p2 = line.find(' ', p1 + 1);
            kind_s = line.substr(5, p1 - 5);
            if (p2 == std::string::npos) {
                timeout_s = line.substr(p1 + 1);
            } else {
                timeout_s = line.substr(p1 + 1, p2 - p1 - 1);
                arg_s = line.substr(p2 + 1);
            }
            Step s;
            bool matched = false;
            for (uint8_t k = 0; k <= static_cast<uint8_t>(StepKind::kMeshShare);
                 ++k) {
                if (kind_s == step_kind_name(static_cast<StepKind>(k))) {
                    s.kind = static_cast<StepKind>(k);
                    matched = true;
                    break;
                }
            }
            if (!matched) return false;
            char *end = nullptr;
            const long tv = std::strtol(timeout_s.c_str(), &end, 10);
            if (end == timeout_s.c_str() || tv < 0) return false;
            s.timeout_ms = static_cast<uint32_t>(tv);
            if (!arg_s.empty() && arg_s.size() < sizeof(s.arg))
                std::snprintf(s.arg, sizeof(s.arg), "%s", arg_s.c_str());
            out.steps.push_back(s);
        } else if (!line.empty()) {
            return false;   // unknown directive: refuse, don't guess
        }
        if (pos >= text.size()) break;
    }
    return saw_mission && !out.steps.empty();
}

// ---------------------------------------------------------- runner
namespace {
// Per-kind engine BEGIN happens by kind dispatch from the device lane
// (each module exposes its begin/poll); here we track only the gates.
}  // namespace

void Runner::begin(const Mission &m, bool agent_driven) {
    m_ = m;
    agent_driven_ = agent_driven;
    idx_ = 0;
    step_started_ = 0;
    st_ = m_.steps.empty() ? RunState::kDone : RunState::kRunning;
    std::snprintf(note_, sizeof(note_), "mission '%s' started", m_.name);
}

void Runner::tick(uint32_t now_ms) {
    if (st_ != RunState::kRunning && st_ != RunState::kAwaitingHold &&
        st_ != RunState::kAwaitingAgent)
        return;
    if (idx_ >= m_.steps.size()) {
        st_ = RunState::kDone;
        std::snprintf(note_, sizeof(note_), "mission complete");
        return;
    }
    const Step &s = m_.steps[idx_];
    switch (s.kind) {
        case StepKind::kAwaitUserHold:
            if (st_ != RunState::kAwaitingHold) {
                st_ = RunState::kAwaitingHold;
                std::snprintf(note_, sizeof(note_), "hold: %s", s.arg);
            }
            return;   // released via user_hold_confirmed()
        case StepKind::kAgentGate:
            if (st_ != RunState::kAwaitingAgent) {
                st_ = RunState::kAwaitingAgent;
                std::snprintf(note_, sizeof(note_), "agent gate: %s", s.arg);
            }
            return;
        default:
            break;
    }
    // Timed engine steps: engines poll themselves; we advance on
    // timeout OR the device lane calling step_complete() early —
    // timeout-based advance is the honest default for engines
    // without completion callbacks.
    if (step_started_ == 0) step_started_ = now_ms;
    if (s.timeout_ms > 0 && now_ms - step_started_ >= s.timeout_ms) {
        std::snprintf(note_, sizeof(note_), "step %s complete (%ums)",
                      step_kind_name(s.kind), (unsigned)s.timeout_ms);
        ++idx_;
        step_started_ = 0;
        if (idx_ >= m_.steps.size()) {
            st_ = RunState::kDone;
            std::snprintf(note_, sizeof(note_), "mission complete");
        }
    }
}

const char *Runner::last_result_note() { return note_; }
void Runner::user_hold_confirmed() {
    if (st_ == RunState::kAwaitingHold) {
        st_ = RunState::kRunning;
        ++idx_;
        step_started_ = 0;
    }
}
void Runner::agent_go() {
    if (st_ == RunState::kAwaitingAgent) {
        st_ = RunState::kRunning;
        ++idx_;
        step_started_ = 0;
    }
}
void Runner::abort() {
    st_ = RunState::kAborted;
    std::snprintf(note_, sizeof(note_), "aborted at step %u",
                  (unsigned)idx_);
}

}  // namespace mission
