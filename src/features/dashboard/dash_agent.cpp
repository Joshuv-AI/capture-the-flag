#include "features/dashboard/dash_agent.h"

#include "features/dashboard/dash_tuning.h"  // verified knob paths

namespace ctf {
namespace dash {

// ---- contract version --------------------------------------------------------------

std::string agent_contract_version() {
    return std::to_string(kAgentContractMajor) + "." +
           std::to_string(kAgentContractMinor);
}

// ---- pairing / negotiation state -----------------------------------------------------
// NOTE (locked spec 7c, Dec 24, 2026, 4:54 AM ET): there is NO
// paused state in this module. Physical touch does not pause, stop
// or interrupt agent control, is not reported as a pause, and no
// resume exists. Do not re-add one.

static std::string g_expected_token;
static bool g_paired = false;
static int g_negotiated_major = 0;
static int g_negotiated_minor = 0;

void agent_set_expected_token(const std::string &token) {
    g_expected_token = token;
    if (token.empty()) g_paired = false;
}

PairResult agent_pair_negotiate(const std::string &token, int client_major,
                                int client_minor) {
    PairResult r;
    if (g_expected_token.empty()) {
        r.status = PairStatus::kDisabled;
        r.message = "Agent control is disabled on this device: no pairing "
                    "token is configured.";
        return r;
    }
    if (token != g_expected_token) {
        r.status = PairStatus::kBadToken;
        r.message = "Pairing refused: the token does not match.";
        return r;
    }
    if (client_major != kAgentContractMajor) {
        // Plain mismatch reporting: name both versions, refuse, and
        // never silently reinterpret the client's commands.
        r.status = PairStatus::kVersionMismatch;
        r.message = "Contract version mismatch: client speaks contract " +
                    std::to_string(client_major) + "." +
                    std::to_string(client_minor) + ", this device speaks " +
                    "contract " + agent_contract_version() +
                    ". Pairing refused; no commands were interpreted.";
        return r;
    }
    r.status = PairStatus::kPaired;
    r.negotiated_major = kAgentContractMajor;
    r.negotiated_minor =
        client_minor < kAgentContractMinor ? client_minor : kAgentContractMinor;
    g_negotiated_major = r.negotiated_major;
    g_negotiated_minor = r.negotiated_minor;
    g_paired = true;
    r.message = "Paired. Contract " + std::to_string(r.negotiated_major) + "." +
                std::to_string(r.negotiated_minor) +
                " negotiated. Agent control is active and shown on the device.";
    return r;
}

bool agent_pair(const std::string &token) {
    return agent_pair_negotiate(token, kAgentContractMajor, kAgentContractMinor)
               .status == PairStatus::kPaired;
}

bool agent_paired() { return g_paired; }
void agent_unpair() {
    g_paired = false;
    g_negotiated_major = 0;
    g_negotiated_minor = 0;
}
bool agent_control_active() { return g_paired; }

// Shared gate for every agent action.
static bool gate(InputResult &r) {
    if (!g_paired) {
        r.message = "Agent control is not paired on this device.";
        return false;
    }
    return true;
}

// ---- capability declaration ---------------------------------------------------------
// Derived from the seams actually bound right now, so the declaration
// can never claim a capability the build cannot perform.

static InputSink *g_input = nullptr;
static UiStateSource *g_ui = nullptr;
static CrashSource *g_crash = nullptr;
static ResetSink *g_reset = nullptr;

AgentCapabilities agent_capabilities() {
    AgentCapabilities c;
    c.input_semantic = g_input != nullptr;
    c.input_raw_tap = g_input != nullptr;
    c.input_key = g_input != nullptr;
    c.sense_event_stream = true;  // push ring is built into this module
    c.sense_ui_state = g_ui != nullptr;
    c.sense_screenshot_full = g_ui != nullptr;
    c.sense_screenshot_delta =
        g_ui != nullptr && g_ui->supports_screenshot_delta();
    c.assertions_on_device = g_ui != nullptr;
    c.crash_retrieval = g_crash != nullptr;
    c.reset = g_reset != nullptr;
    return c;
}

static const char *bstr(bool b) { return b ? "true" : "false"; }

std::string agent_capabilities_json() {
    AgentCapabilities c = agent_capabilities();
    std::string out = "{\"contract_version\":\"";
    out += agent_contract_version();
    out += "\",\"input\":{\"semantic\":";
    out += bstr(c.input_semantic);
    out += ",\"raw_tap\":";
    out += bstr(c.input_raw_tap);
    out += ",\"key\":";
    out += bstr(c.input_key);
    out += "},\"readback\":{\"event_stream\":";
    out += bstr(c.sense_event_stream);
    out += ",\"ui_state\":";
    out += bstr(c.sense_ui_state);
    out += ",\"screenshot_full\":";
    out += bstr(c.sense_screenshot_full);
    out += ",\"screenshot_delta\":";
    out += bstr(c.sense_screenshot_delta);
    out += "},\"sequences\":";
    out += bstr(c.sequences);
    out += ",\"assertions_on_device\":";
    out += bstr(c.assertions_on_device);
    out += ",\"telemetry_console\":";
    out += bstr(c.telemetry_console);
    out += ",\"crash_retrieval\":";
    out += bstr(c.crash_retrieval);
    out += ",\"reset\":";
    out += bstr(c.reset);
    out += ",\"hardware\":{\"panel_w\":";
    out += std::to_string(c.panel_w);
    out += ",\"panel_h\":";
    out += std::to_string(c.panel_h);
    out += ",\"frame_bytes\":";
    out += std::to_string(c.frame_bytes);
    out += ",\"transport\":\"";
    out += c.transport;
    out += "\",\"documented_baud\":";
    out += std::to_string(c.documented_baud);
    out += ",\"full_frame_seconds_min\":";
    out += std::to_string(c.full_frame_seconds_min);
    out += ",\"full_frame_seconds_max\":";
    out += std::to_string(c.full_frame_seconds_max);
    out += ",\"has_psram\":";
    out += bstr(c.has_psram);
    out += ",\"max_batch_steps\":";
    out += std::to_string(c.max_batch_steps);
    out += "}}";
    return out;
}

// Fails an operation against the declaration, by name, when the
// declaration marks it unsupported.
static bool declared(bool supported, const char *what, std::string &why) {
    if (supported) return true;
    why = std::string("Unsupported per the capability declaration: ") + what +
          " is not supported by this device's control surface.";
    return false;
}

// ---- input injection -----------------------------------------------------------------

void agent_set_input_sink(InputSink *sink) { g_input = sink; }

InputResult agent_input_semantic(const std::string &action,
                                 const std::string &target) {
    InputResult r;
    if (!gate(r)) return r;
    if (!declared(agent_capabilities().input_semantic, "semantic input",
                  r.message))
        return r;
    r.ok = g_input->semantic(action, target);
    r.message = r.ok ? "Injected through the UI path."
                     : "No UI element with that name on the current screen.";
    return r;
}

InputResult agent_input_tap(int32_t x, int32_t y) {
    InputResult r;
    if (!gate(r)) return r;
    if (!declared(agent_capabilities().input_raw_tap, "raw tap input",
                  r.message))
        return r;
    if (x < 0 || y < 0) {
        r.message = "Coordinates must be on-screen.";
        return r;
    }
    r.ok = g_input->tap_xy(x, y);
    r.message = r.ok ? "Injected through the UI path." : "The tap was refused by the UI path.";
    return r;
}

InputResult agent_input_key(const std::string &name) {
    InputResult r;
    if (!gate(r)) return r;
    if (!declared(agent_capabilities().input_key, "key input", r.message))
        return r;
    r.ok = g_input->key(name);
    r.message = r.ok ? "Injected through the UI path." : "No such key on this UI.";
    return r;
}

// ---- readback: co-equal senses ---------------------------------------------------------
// Event-streamed structured state is the fast-loop sense; full-frame
// screenshots are the co-equal visual-truth sense (full frames on
// demand, delta stream where the source supports it). Neither sense
// is a fallback for the other.

void agent_set_ui_source(UiStateSource *src) { g_ui = src; }

bool agent_ui_state(std::string &out, std::string &why) {
    InputResult g;
    if (!gate(g)) {
        why = g.message;
        return false;
    }
    if (!declared(agent_capabilities().sense_ui_state, "structured UI state",
                  why))
        return false;
    if (!g_ui->ui_state_json(out)) {
        why = "The UI state source could not produce a state.";
        return false;
    }
    return true;
}

bool agent_screenshot(std::vector<uint8_t> &out, std::string &why) {
    InputResult g;
    if (!gate(g)) {
        why = g.message;
        return false;
    }
    if (!declared(agent_capabilities().sense_screenshot_full,
                  "full-frame screenshots", why))
        return false;
    if (!g_ui->screenshot_png(out)) {
        why = "The framebuffer could not be captured on this build.";
        return false;
    }
    return true;
}

bool agent_screenshot_delta(std::string &out, std::string &why) {
    InputResult g;
    if (!gate(g)) {
        why = g.message;
        return false;
    }
    if (!declared(agent_capabilities().sense_screenshot_delta,
                  "delta-encoded screenshots", why))
        return false;
    if (!g_ui->screenshot_delta_json(out)) {
        why = "The framebuffer source could not produce a delta frame.";
        return false;
    }
    return true;
}

// ---- event stream ----------------------------------------------------------------------
// Device glue PUSHES state changes here as they happen; the ring is
// the transport for the streamed structured-state sense. Reading the
// stream never polls the UI source.

static std::vector<StateEvent> g_events;
static uint64_t g_event_seq = 0;
static constexpr std::size_t kEventRingMax = 200;

void agent_state_event_push(const std::string &event_json) {
    StateEvent e;
    e.seq = ++g_event_seq;
    e.json = event_json;
    g_events.push_back(e);
    if (g_events.size() > kEventRingMax)
        g_events.erase(g_events.begin());
}

std::vector<StateEvent> agent_state_events(uint64_t after_seq) {
    std::vector<StateEvent> out;
    for (const StateEvent &e : g_events)
        if (e.seq > after_seq) out.push_back(e);
    return out;
}

// ---- telemetry --------------------------------------------------------------------------------

static std::vector<std::string> g_console_ring;
static constexpr std::size_t kConsoleRingMax = 200;
void agent_console_feed(const std::string &line) {
    g_console_ring.push_back(line);
    if (g_console_ring.size() > kConsoleRingMax)
        g_console_ring.erase(g_console_ring.begin());
}

class RingConsoleSource : public ConsoleSource {
public:
    void console_lines(std::vector<std::string> &out) override { out = g_console_ring; }
};
static RingConsoleSource g_ring_console;
static ConsoleSource *g_console = &g_ring_console;
void agent_set_console_source(ConsoleSource *src) {
    g_console = src ? src : &g_ring_console;
}
void agent_set_crash_source(CrashSource *src) { g_crash = src; }

void agent_set_reset_sink(ResetSink *sink) { g_reset = sink; }

InputResult agent_reset() {
    InputResult r;
    if (!gate(r)) return r;
    if (!declared(agent_capabilities().reset, "software reset", r.message))
        return r;
    std::string why;
    r.ok = g_reset->reset_device(why);
    r.message = r.ok ? "Reset issued." : why;
    return r;
}

ConsoleSource &agent_console_source() { return *g_console; }
CrashSource *agent_crash_source() { return g_crash; }

// ---- batched sequences with on-device assertions --------------------------------------------------

static bool is_destructive(const std::string &kind) {
    return kind == "wipe" || kind == "update" || kind == "update_apply" ||
           kind == "format" || kind == "factory_reset";
}

// Extracts the value of a top-level "screen":"..." field from the
// structured state JSON, for expect_state screen checks.
static bool state_screen(const std::string &json, std::string &screen) {
    std::size_t p = json.find("\"screen\"");
    if (p == std::string::npos) return false;
    p = json.find(':', p);
    if (p == std::string::npos) return false;
    p = json.find('"', p);
    if (p == std::string::npos) return false;
    std::size_t e = json.find('"', p + 1);
    if (e == std::string::npos) return false;
    screen = json.substr(p + 1, e - p - 1);
    return true;
}

// On-device assertion: the device verifies its OWN structured state
// at this point in the sequence, at full speed — no agent round trip.
// The trace entry carries the failed check AND the actual state.
static void run_expect_state(const BatchStep &s, BatchTraceEntry &e) {
    std::string state, why;
    if (!agent_ui_state(state, why)) {
        e.detail = "expect_state could not read device state: " + why;
        return;
    }
    e.state_json = state;
    std::string failed;
    if (!s.expect_screen.empty()) {
        std::string actual;
        if (!state_screen(state, actual)) {
            failed = "expected screen '" + s.expect_screen +
                     "' but the state names no screen";
        } else if (actual != s.expect_screen) {
            failed = "expected screen '" + s.expect_screen +
                     "', actual screen '" + actual + "'";
        }
    }
    if (failed.empty() && !s.expect_present.empty() &&
        state.find(s.expect_present) == std::string::npos) {
        failed = "expected state to contain '" + s.expect_present + "'";
    }
    if (failed.empty() && !s.expect_absent.empty() &&
        state.find(s.expect_absent) != std::string::npos) {
        failed = "expected state to NOT contain '" + s.expect_absent + "'";
    }
    e.ok = failed.empty();
    e.detail = e.ok ? "on-device assertion passed"
                    : "on-device assertion FAILED: " + failed +
                          "; actual state: " + state;
}

std::vector<BatchTraceEntry> agent_run_batch(const std::vector<BatchStep> &steps,
                                             bool stop_on_failure) {
    std::vector<BatchTraceEntry> trace;
    AgentCapabilities caps = agent_capabilities();
    if (steps.size() > caps.max_batch_steps) {
        BatchTraceEntry e;
        e.kind = "batch";
        e.detail = "Refused per the capability declaration: batch of " +
                   std::to_string(steps.size()) + " steps exceeds max_batch_steps=" +
                   std::to_string(caps.max_batch_steps) + ".";
        trace.push_back(e);
        return trace;
    }
    for (std::size_t i = 0; i < steps.size(); ++i) {
        const BatchStep &s = steps[i];
        BatchTraceEntry e;
        e.index = i;
        e.kind = s.kind;
        if (is_destructive(s.kind)) {
            e.detail = "Refused: destructive actions are not agent-scriptable. "
                       "Wipe stays press-and-hold on the dashboard/device.";
            trace.push_back(e);
            break;  // destructive stops the sequence under either policy
        }
        InputResult g;
        if (!gate(g)) {
            e.detail = g.message;
            trace.push_back(e);
            break;
        }
        if (s.kind == "set_knob") {
            SetResult r = tuning_set_knob(tuning_store(), s.feature, s.knob, s.value);
            e.ok = r.ok;
            e.detail = r.message + " readback=" + std::to_string(r.readback);
        } else if (s.kind == "assert_knob") {
            const KnobDecl *d = find_knob(s.feature, s.knob);
            int32_t cur = 0;
            bool was_set = false;
            if (d && tuning_current(tuning_store(), *d, cur, was_set)) {
                e.ok = (cur == s.value);
                e.detail = "device holds " + std::to_string(cur) +
                           ", expected " + std::to_string(s.value);
            } else {
                e.detail = "No such knob is declared.";
            }
        } else if (s.kind == "expect_state") {
            run_expect_state(s, e);
        } else if (s.kind == "checkpoint") {
            // A checkpoint captures BOTH co-equal senses: the
            // structured state snapshot and a full-frame screenshot.
            std::string state, why;
            e.ok = agent_ui_state(state, why);
            if (e.ok) {
                e.state_json = state;
                std::vector<uint8_t> png;
                e.ok = agent_screenshot(png, why);
                if (e.ok) e.screenshot_bytes = png.size();
            }
            e.detail = e.ok ? "checkpoint: state " +
                                  std::to_string(e.state_json.size()) +
                                  " bytes, full frame " +
                                  std::to_string(e.screenshot_bytes) + " bytes"
                            : "checkpoint failed: " + why;
        } else if (s.kind == "tap_xy") {
            InputResult r = agent_input_tap(s.x, s.y);
            e.ok = r.ok;
            e.detail = r.message;
        } else if (s.kind == "tap" || s.kind == "semantic") {
            InputResult r = agent_input_semantic(s.action, s.target);
            e.ok = r.ok;
            e.detail = r.message;
        } else if (s.kind == "key") {
            InputResult r = agent_input_key(s.key_name);
            e.ok = r.ok;
            e.detail = r.message;
        } else if (s.kind == "wait") {
            int32_t w = s.wait_ms < 0 ? 0 : (s.wait_ms > kAgentMaxWaitMs ? kAgentMaxWaitMs : s.wait_ms);
            e.ok = true;
            e.detail = "wait " + std::to_string(w) + " ms (capped; executed by device glue timing)";
        } else if (s.kind == "ui_state") {
            std::string out, why;
            e.ok = agent_ui_state(out, why);
            e.detail = e.ok ? "ui state " + std::to_string(out.size()) + " bytes" : why;
        } else if (s.kind == "screenshot") {
            std::vector<uint8_t> png;
            std::string why;
            e.ok = agent_screenshot(png, why);
            e.detail = e.ok ? "full frame " + std::to_string(png.size()) + " bytes" : why;
        } else if (s.kind == "screenshot_delta") {
            std::string out, why;
            e.ok = agent_screenshot_delta(out, why);
            e.detail = e.ok ? "delta frame " + std::to_string(out.size()) + " bytes" : why;
        } else {
            e.detail = "Unknown step kind.";
        }
        trace.push_back(e);
        if (!e.ok && stop_on_failure) break;  // header policy governs
    }
    return trace;
}

} // namespace dash
} // namespace ctf
