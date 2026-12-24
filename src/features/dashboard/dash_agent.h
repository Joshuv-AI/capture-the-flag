#pragma once

// Agent control / bench automation over the USB dashboard channel
// (Joshua, Dec 24, 2026, 4:52 AM ET). A paired agent drives the REAL
// device end-to-end for testing — the bench-gap closer. Same rule as
// tuning: never drive blind. Every input goes through the physical UI
// path seam, and effects are verified by read-back (structured UI
// state / framebuffer / knob read-back), never assumed.
//
// Rails, built in — not policy text:
//   * Pairing: agent routes refuse until a pairing token matching the
//     device-side expected token is presented (agent_pair). No token
//     configured on the device = agent control disabled, said plainly.
//   * Visibility: agent_control_active() is exposed in /api/state and
//     the dashboard shows a banner while control is active; device
//     glue additionally drives the on-device indicator from the same
//     flag.
//   * Physical precedence: agent_note_physical_input() (called by the
//     device's touch path) pauses agent control; input injection and
//     batches refuse while paused until the agent resumes explicitly.
//   * Destructive actions are NOT agent-scriptable: the batch step
//     whitelist has no wipe / update-apply step, and naming one is a
//     named refusal in the trace. Wipe stays press-and-hold,
//     physical/dashboard-deliberate.
//   * No artificial rate limits for the paired owner's agent: batch
//     sequences execute server-side in one request with a checkpoint
//     trace, no per-step round trips.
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

// ---- pairing ---------------------------------------------------------------

// Device glue sets the expected pairing token (from the device's
// pairing flow). Empty (default) = agent control disabled.
void agent_set_expected_token(const std::string &token);
bool agent_pair(const std::string &token);   // true = paired
bool agent_paired();
void agent_unpair();
bool agent_control_active();                 // paired and not paused
bool agent_paused();
void agent_note_physical_input();            // touch path calls this
void agent_resume();                         // agent explicitly resumes

// ---- input injection (through the physical UI path) --------------------------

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

// ---- UI read-back ----------------------------------------------------------------

struct UiStateSource {
    virtual ~UiStateSource() = default;
    // Structured UI state as JSON (screen, elements, values).
    virtual bool ui_state_json(std::string &out) = 0;
    // Framebuffer as PNG bytes.
    virtual bool screenshot_png(std::vector<uint8_t> &out) = 0;
};
void agent_set_ui_source(UiStateSource *src);
bool agent_ui_state(std::string &out, std::string &why);
bool agent_screenshot(std::vector<uint8_t> &out, std::string &why);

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

// ---- batched sequences ---------------------------------------------------------------

struct BatchStep {
    std::string kind;    // set_knob | assert_knob | tap | tap_xy | key |
                         // semantic | wait | ui_state | screenshot
    std::string feature, knob, target, action, key_name;
    int32_t value = 0, x = 0, y = 0, wait_ms = 0;
};

struct BatchTraceEntry {
    std::size_t index = 0;
    std::string kind;
    bool ok = false;
    std::string detail;  // read-back value, refusal reason, state size...
};

// Executes the whole sequence in this call and returns the checkpoint
// trace. Stops at the first failed step (the trace says which and
// why). wait_ms is capped per step (kAgentMaxWaitMs) — a bench
// sequence is not a sleep service. Destructive kinds are refused by
// name, never executed.
constexpr int32_t kAgentMaxWaitMs = 10000;
std::vector<BatchTraceEntry> agent_run_batch(const std::vector<BatchStep> &steps);

} // namespace dash
} // namespace ctf
