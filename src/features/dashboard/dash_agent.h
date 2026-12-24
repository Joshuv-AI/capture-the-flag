#pragma once

// Agent control / bench automation over the USB dashboard channel
// (Joshua, Dec 24, 2026, 4:52 AM ET; amended 4:54 AM; FINAL LOCK
// 4:56 AM ET — SPEC-LOCKED "Agent control / bench automation").
// A paired agent drives the REAL device end-to-end for testing — the
// bench-gap closer. Purpose, per the locked spec: agent-run bench
// testing at full speed — the agent runs the bench, the device does
// the fast reacting, the agent supervises.
//
// Locked package elements implemented here:
//   (i)   VERSIONED API CONTRACT: kAgentContractMajor/Minor below.
//         Pairing negotiates the contract version; a mismatch is
//         reported plainly (both versions named), never silently
//         misinterpreted. See agent_pair_negotiate().
//   (ii)  MACHINE-READABLE CAPABILITY DECLARATION: agent_capabilities()
//         / agent_capabilities_json() declare exactly what this
//         build's control surface supports (input levels, readback
//         senses, sequences + on-device assertions, telemetry/crash,
//         reset, hardware limits), derived from the actually-bound
//         seams. An operation the declaration marks unsupported fails
//         against the declaration, with that reason — never by trial.
//   (iii) MCP WRAPPER: host-side, tools/agent_mcp.py — a thin wrapper
//         over this same HTTP contract (no second control surface);
//         it inherits the pairing token, the version negotiation and
//         the capability declaration from here.
//   (iv)  EVENT STREAM: state changes are PUSHED by device glue via
//         agent_state_event_push() as they happen and read back via
//         agent_state_events() / GET /api/agent/events — no polling
//         mode. This is the fast-loop sense.
//   (v)   PAIRING TOKEN: agent routes refuse until a pairing token
//         matching the device-side expected token is presented. No
//         token configured = agent control disabled, said plainly.
//   (vi)  INPUT INJECTION through the physical UI path seam only.
//   (vii) SCRIPTED SEQUENCES with ON-DEVICE ASSERTIONS: expect-state
//         checks embedded in a batch are evaluated HERE, on-device,
//         mid-sequence at full speed; failures + checkpoints are
//         what get reported (see agent_run_batch()).
//   (viii) TELEMETRY / CRASH capture via console + crash seams.
//   (ix)  RESET via the reset seam; unbound = honest refusal.
//   (x)   NO ARTIFICIAL RATE LIMITS for the paired owner's agent.
//   (xi)  ON-SCREEN AGENT-ACTIVE INDICATOR: agent_control_active() is
//         exposed in /api/state and the dashboard banner; device glue
//         drives the on-device indicator from the same flag.
//   (xii) NO TOUCH-STOP (Joshua, Dec 24, 2026, 4:54 AM ET — the
//         earlier physical-touch-precedence rail is REMOVED): touch
//         does NOT pause, stop or interrupt agent control, is not
//         reported as a pause, and no agent resume exists or is
//         required after touch. There is deliberately no pause /
//         resume / note-physical-input API in this header.
//
// Readback senses are CO-EQUAL (locked spec capability 2): the
// event-streamed structured state is the primary sense for the fast
// reactive loop (a statement about speed, not importance), and full
// screenshots are a co-equal first-class visual-truth sense — full
// frames on demand plus an optional delta-encoded stream. Neither
// sense is secondary to the other.
//
// Destructive actions are NOT agent-scriptable: the batch step
// whitelist has no wipe / update-apply step, and naming one is a
// named refusal in the trace. Wipe stays press-and-hold,
// physical/dashboard-deliberate.
//
// Hardware-bound pieces are seams (InputSink / UiStateSource /
// ConsoleSource / CrashSource / ResetSink). Unbound seams report
// honestly instead of faking success — see the feasibility flags in
// BUILD-LOG-2026-12-24.md.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace ctf {
namespace dash {

// ---- versioned API contract -------------------------------------------------

// The published contract version for the /api/agent/* surface.
// Major: breaking change — a client on a different major is refused
// at pairing with both versions named. Minor: additive change — a
// client on an older minor pairs and the negotiated minor is the
// lower of the two, reported in the pairing result.
constexpr int kAgentContractMajor = 1;
constexpr int kAgentContractMinor = 0;
std::string agent_contract_version();  // "1.0"

// ---- pairing -----------------------------------------------------------------

enum class PairStatus {
    kPaired,           // token accepted, version negotiated
    kDisabled,         // no pairing token configured on this device
    kBadToken,         // token presented does not match
    kVersionMismatch,  // contract major differs — reported plainly
};

struct PairResult {
    PairStatus status = PairStatus::kBadToken;
    int negotiated_major = 0;
    int negotiated_minor = 0;
    std::string message;  // plain-language outcome, both versions on mismatch
};

// Device glue sets the expected pairing token (from the device's
// pairing flow). Empty (default) = agent control disabled.
void agent_set_expected_token(const std::string &token);
// Full negotiation: token + client's contract version.
PairResult agent_pair_negotiate(const std::string &token, int client_major,
                                int client_minor);
// Convenience: pair a client speaking this build's own contract version.
bool agent_pair(const std::string &token);
bool agent_paired();
void agent_unpair();
bool agent_control_active();  // paired (indicator source; no paused state exists)

// ---- capability declaration -----------------------------------------------------

// Machine-readable declaration of what this build's control surface
// actually supports, derived from the bound seams at call time.
struct AgentCapabilities {
    // Input levels (capability 1).
    bool input_semantic = false;
    bool input_raw_tap = false;
    bool input_key = false;
    // Readback senses (capability 2) — co-equal.
    bool sense_event_stream = false;       // pushed structured state changes
    bool sense_ui_state = false;           // structured state on demand
    bool sense_screenshot_full = false;    // full frames on demand
    bool sense_screenshot_delta = false;   // delta-encoded stream option
    // Sequences + on-device assertions (capability 5).
    bool sequences = true;
    bool assertions_on_device = false;     // needs a UI state source
    // Telemetry / crash / reset (capabilities 3-4).
    bool telemetry_console = true;         // built-in console ring always exists
    bool crash_retrieval = false;
    bool reset = false;
    // Hardware limits (board #1, CYD ESP32-2432S028 — SPEC-LOCKED
    // hardware-limits note; stated, not designed around).
    int panel_w = 240;
    int panel_h = 320;
    uint32_t frame_bytes = 153600;         // 240*320 RGB565
    const char *transport = "uart-ch340";  // no native USB on board #1
    uint32_t documented_baud = 460800;     // bench-documented flash rate
    int full_frame_seconds_min = 3;        // full-frame channel cost at
    int full_frame_seconds_max = 13;       // documented serial rates
    bool has_psram = false;
    uint32_t max_batch_steps = 64;
};
AgentCapabilities agent_capabilities();
std::string agent_capabilities_json();

// ---- input injection (through the physical UI path) ----------------------------

struct InputSink {
    virtual ~InputSink() = default;
    // Semantic action: activate a named UI element (e.g. a tile or
    // button id from the structured UI state). False = no such element.
    virtual bool semantic(const std::string &action, const std::string &target) = 0;
    // Raw tap in display coordinates.
    virtual bool tap_xy(int32_t x, int32_t y) = 0;
    // Named key: "back", "enter", "up", "down", ...
    virtual bool key(const std::string &name) = 0;
};
void agent_set_input_sink(InputSink *sink);  // device glue / tests

struct InputResult {
    bool ok = false;
    std::string message;
};
InputResult agent_input_semantic(const std::string &action, const std::string &target);
InputResult agent_input_tap(int32_t x, int32_t y);
InputResult agent_input_key(const std::string &name);

// ---- readback: co-equal senses ---------------------------------------------------

struct UiStateSource {
    virtual ~UiStateSource() = default;
    // Structured UI state as JSON (screen, elements, values).
    virtual bool ui_state_json(std::string &out) = 0;
    // Framebuffer as PNG bytes — a full frame, on demand.
    virtual bool screenshot_png(std::vector<uint8_t> &out) = 0;
    // Delta-encoded screenshot stream support (changed regions only).
    // Default: not supported — the capability declaration says so and
    // delta requests fail against the declaration.
    virtual bool supports_screenshot_delta() { return false; }
    // JSON array of changed regions since the previous delta frame.
    virtual bool screenshot_delta_json(std::string &) { return false; }
};
void agent_set_ui_source(UiStateSource *src);
bool agent_ui_state(std::string &out, std::string &why);
bool agent_screenshot(std::vector<uint8_t> &out, std::string &why);
// Delta frame as JSON; fails against the capability declaration when
// the bound source does not support delta encoding.
bool agent_screenshot_delta(std::string &out, std::string &why);

// ---- event stream (pushed structured state) ---------------------------------------

// Device glue pushes a structured state-change event (JSON) the
// moment it happens; the agent reads the stream via
// agent_state_events(after_seq) / GET /api/agent/events. Sequence
// numbers are monotonic from 1.
void agent_state_event_push(const std::string &event_json);
struct StateEvent {
    uint64_t seq = 0;
    std::string json;
};
std::vector<StateEvent> agent_state_events(uint64_t after_seq);

// ---- telemetry ----------------------------------------------------------------------

struct ConsoleSource {
    virtual ~ConsoleSource() = default;
    virtual void console_lines(std::vector<std::string> &out) = 0;  // newest last
};
struct CrashSource {
    virtual ~CrashSource() = default;
    virtual bool last_crash(std::string &summary) = 0;  // false = none recorded
    virtual std::string reset_reason() = 0;             // watchdog/power-on/...
};
void agent_set_console_source(ConsoleSource *src);
void agent_set_crash_source(CrashSource *src);
ConsoleSource &agent_console_source();
CrashSource *agent_crash_source();  // nullptr = none bound
// Built-in console ring: device glue feeds lines; the agent reads them.
void agent_console_feed(const std::string &line);

struct ResetSink {
    virtual ~ResetSink() = default;
    virtual bool reset_device(std::string &why) = 0;
};
void agent_set_reset_sink(ResetSink *sink);
InputResult agent_reset();

// ---- batched sequences with on-device assertions ---------------------------------------

struct BatchStep {
    std::string kind;    // set_knob | assert_knob | expect_state | tap |
                         // tap_xy | key | semantic | wait | ui_state |
                         // screenshot | screenshot_delta | checkpoint
    std::string feature, knob, target, action, key_name;
    int32_t value = 0, x = 0, y = 0, wait_ms = 0;
    // expect_state fields (evaluated on-device against the structured
    // UI state at the point the check sits in the sequence): the
    // device's screen id must equal expect_screen (when non-empty),
    // expect_present must appear in the state JSON, expect_absent
    // must not.
    std::string expect_screen, expect_present, expect_absent;
};

struct BatchTraceEntry {
    std::size_t index = 0;
    std::string kind;
    bool ok = false;
    std::string detail;  // read-back value, refusal reason, failed check + actual state...
    // Checkpoint snapshot carriage: a "checkpoint" entry (and an
    // expect_state entry) carries the structured state it captured;
    // a checkpoint also carries the full-frame screenshot size.
    std::string state_json;
    std::size_t screenshot_bytes = 0;
};

// Executes the whole sequence in this call and returns the trace.
// The header policy (stop_on_failure) governs what happens after a
// failed step or failed on-device assertion — the device never
// improvises past a failure under the stop policy. wait_ms is capped
// per step (kAgentMaxWaitMs) — a bench sequence is not a sleep
// service. Destructive kinds are refused by name, never executed.
// Steps naming a capability the declaration marks unsupported fail
// against the declaration.
constexpr int32_t kAgentMaxWaitMs = 10000;
std::vector<BatchTraceEntry> agent_run_batch(const std::vector<BatchStep> &steps,
                                             bool stop_on_failure = true);

} // namespace dash
} // namespace ctf
