#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Mission Framework (M692, Part S) — Konan lane, Dec 24, 2026.
// THE continuity feature: choreographs the capabilities that already
// exist into autonomous chains, so the device feels like one system.
//
// A Mission = ordered steps, each step a call into an existing
// engine's BEGIN/RESULT surface (census, banner, sweeps, capture,
// packs...). Missions run headless (device walks the steps itself)
// or agent-driven (each step gated on the paired agent's go).
//
// Built-in missions (ship with the firmware, user-visible as Recipes):
//   arrival-probe : wifi census -> banner recon top-talking -> BLE
//                   census -> posture summary -> LogStore report
//   perimeter     : sweeps cycle -> attack detection baseline ->
//                   incident timeline on exit
//   pirate-party  : beacon spam list -> karma gather -> portal tease
//                   (hold-gates inside, ethics notes on screen)
//   bench-selftest: full self-tests -> bench checklist refs
//
// Steps NEVER fake results: a step's result is whatever the engine
// reported (including honest-empty). Interruptible; safe on any
// board (steps degrade by capability flags).

namespace mission {

enum class StepKind : uint8_t {
    kWifiCensus = 0,
    kBannerRecon,
    kBleCensus,
    kRfSweep,
    kPostureSummary,
    kLogExport,        // writes into LogStore via its verified-write
    kPackSnapshot,     // spack snapshot of everything learned
    kSelfTest,
    kAwaitUserHold,    //Ethics gate: user must hold-confirm to proceed
    kAgentGate,        // wait for paired-agent 'go' (dash_agent)
    kBeaconSpamList,   // redwifi_module list mode, own SSIDs only
    kKarmaGather,      // beacon_response policy capture (policy PNL)
    kPortalTease,      // evil-enterprise stub teaser (method list)
    kCanListen,        // M693, when vehicle lane lands: listen-only
    kMeshShare,        // M691: publishsitrep to swarm peers
};

const char *step_kind_name(StepKind k);

struct Step {
    StepKind kind = StepKind::kWifiCensus;
    uint32_t timeout_ms = 30000;
    char arg[48] = {};   // step-specific (e.g. pack name, SSID list ref)
};

struct Mission {
    char name[32] = {};
    char description[96] = {};
    std::vector<Step> steps;
};

// Built-in recipes (immutable at runtime; user missions ride the pack
// pipe exactly like signal definitions).
std::size_t builtin_count();
Mission builtin_at(std::size_t i);
// Serialization so user missions travel through SPACK packs.
std::string mission_serialize(const Mission &m);
bool mission_parse(const std::string &text, Mission &out);

// ---------------------------------------------------------- runner
enum class RunState : uint8_t {
    kIdle = 0, kRunning, kAwaitingHold, kAwaitingAgent, kDone, kAborted,
};

class Runner {
public:
    void begin(const Mission &m, bool agent_driven);
    // Pump from the UI core poll: advances steps whose engines
    // report completion. Engines are polled by their own modules —
    // the runner only orchestrates KINDS and timing.
    void tick(uint32_t now_ms);
    RunState state() const { return st_; }
    std::size_t current_step() const { return idx_; }
    std::size_t step_count() const { return m_.steps.size(); }
    const char *last_result_note();
    void user_hold_confirmed();      // releases AwaitUserHold
    void agent_go();                 // releases AwaitingAgent
    void abort();

private:
    Mission m_{};
    bool agent_driven_ = false;
    RunState st_ = RunState::kIdle;
    std::size_t idx_ = 0;
    uint32_t step_started_ = 0;
    char note_[96] = "idle";
};

}  // namespace mission
