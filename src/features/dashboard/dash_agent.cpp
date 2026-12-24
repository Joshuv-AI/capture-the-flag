#include "features/dashboard/dash_agent.h"

#include "features/dashboard/dash_tuning.h"  // verified knob paths

namespace ctf {
namespace dash {

// ---- pairing / precedence state -------------------------------------------------

static std::string g_expected_token;
static bool g_paired = false;
static bool g_paused = false;

void agent_set_expected_token(const std::string &token) {
    g_expected_token = token;
    if (token.empty()) g_paired = false;
}

bool agent_pair(const std::string &token) {
    if (g_expected_token.empty()) return false;  // disabled on this device
    if (token != g_expected_token) return false;
    g_paired = true;
    g_paused = false;
    return true;
}

bool agent_paired() { return g_paired; }
void agent_unpair() {
    g_paired = false;
    g_paused = false;
}
bool agent_control_active() { return g_paired && !g_paused; }
bool agent_paused() { return g_paused; }
void agent_note_physical_input() {
    if (g_paired) g_paused = true;  // physical touch takes precedence
}
void agent_resume() {
    if (g_paired) g_paused = false;
}

// Shared gate for every agent action.
static bool gate(InputResult &r) {
    if (!g_paired) {
        r.message = "Agent control is not paired on this device.";
        return false;
    }
    if (g_paused) {
        r.message = "Agent control is paused: physical input took precedence. "
                    "Resume explicitly to continue.";
        return false;
    }
    return true;
}

// ---- input injection ---------------------------------------------------------------

static InputSink *g_input = nullptr;
void agent_set_input_sink(InputSink *sink) { g_input = sink; }

InputResult agent_input_semantic(const std::string &action,
                                 const std::string &target) {
    InputResult r;
    if (!gate(r)) return r;
    if (!g_input) {
        r.message = "The input path is not bound on this build yet.";
        return r;
    }
    r.ok = g_input->semantic(action, target);
    r.message = r.ok ? "Injected through the UI path."
                     : "No UI element with that name on the current screen.";
    return r;
}

InputResult agent_input_tap(int32_t x, int32_t y) {
    InputResult r;
    if (!gate(r)) return r;
    if (!g_input) {
        r.message = "The input path is not bound on this build yet.";
        return r;
    }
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
    if (!g_input) {
        r.message = "The input path is not bound on this build yet.";
        return r;
    }
    r.ok = g_input->key(name);
    r.message = r.ok ? "Injected through the UI path." : "No such key on this UI.";
    return r;
}

// ---- UI read-back ------------------------------------------------------------------------

static UiStateSource *g_ui = nullptr;
void agent_set_ui_source(UiStateSource *src) { g_ui = src; }

bool agent_ui_state(std::string &out, std::string &why) {
    InputResult g;
    if (!gate(g)) {
        why = g.message;
        return false;
    }
    if (!g_ui) {
        why = "No UI state source is bound on this build yet.";
        return false;
    }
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
    if (!g_ui) {
        why = "No framebuffer source is bound on this build yet.";
        return false;
    }
    if (!g_ui->screenshot_png(out)) {
        why = "The framebuffer could not be captured on this build.";
        return false;
    }
    return true;
}

// ---- telemetry ------------------------------------------------------------------------------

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
static CrashSource *g_crash = nullptr;
void agent_set_console_source(ConsoleSource *src) {
    g_console = src ? src : &g_ring_console;
}
void agent_set_crash_source(CrashSource *src) { g_crash = src; }

static ResetSink *g_reset = nullptr;
void agent_set_reset_sink(ResetSink *sink) { g_reset = sink; }

InputResult agent_reset() {
    InputResult r;
    if (!gate(r)) return r;
    if (!g_reset) {
        r.message = "The reset path is not bound on this build yet.";
        return r;
    }
    std::string why;
    r.ok = g_reset->reset_device(why);
    r.message = r.ok ? "Reset issued." : why;
    return r;
}

// Console/crash accessors used by the API layer (kept out of the
// public header's seam set; the routes live in dash_api.cpp).
ConsoleSource &agent_console_source() { return *g_console; }
CrashSource *agent_crash_source() { return g_crash; }

// ---- batched sequences ---------------------------------------------------------------------------

static bool is_destructive(const std::string &kind) {
    return kind == "wipe" || kind == "update" || kind == "update_apply" ||
           kind == "format" || kind == "factory_reset";
}

std::vector<BatchTraceEntry> agent_run_batch(const std::vector<BatchStep> &steps) {
    std::vector<BatchTraceEntry> trace;
    for (std::size_t i = 0; i < steps.size(); ++i) {
        const BatchStep &s = steps[i];
        BatchTraceEntry e;
        e.index = i;
        e.kind = s.kind;
        if (is_destructive(s.kind)) {
            e.detail = "Refused: destructive actions are not agent-scriptable. "
                       "Wipe stays press-and-hold on the dashboard/device.";
            trace.push_back(e);
            break;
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
            e.detail = e.ok ? "framebuffer " + std::to_string(png.size()) + " bytes" : why;
        } else {
            e.detail = "Unknown step kind.";
        }
        trace.push_back(e);
        if (!e.ok) break;  // checkpoint semantics: stop at first failure
    }
    return trace;
}

} // namespace dash
} // namespace ctf
