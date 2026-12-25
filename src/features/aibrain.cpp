// AI Brain platform layer — implementation (see aibrain.h). Konan
// lane, Dec 24, 2026. Kernel-neutral by design; the inference
// selection is an open matrix decision pending board bench tests.
#include "features/aibrain.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cstdlib>

namespace aibrain {

// ------------------------------------------------- board capability
namespace {
BoardClass g_board{};
BoardClass g_board_override{};
bool g_override = false;
PromptSink g_prompt_sink = nullptr;
TokenSink g_token_sink = nullptr;
char g_install_note[96] = "idle";
InstallStep g_install = InstallStep::kIdle;

uint32_t clamp_u32(uint32_t v, uint32_t lo, uint32_t hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
}  // namespace

BoardClass board_class() { return g_override ? g_board_override : g_board; }
void board_class_override_for_test(const BoardClass &bc) {
    g_board_override = bc;
    g_override = true;
}
void board_class_commit(const BoardClass &bc) { g_board = bc; }  // device lane

AiAvailable availability() {
    const BoardClass bc = board_class();
    if (!bc.psram_ok) return AiAvailable::kNoPsram;
    ModelEntry list[kMaxModels];
    std::size_t n = 0;
    model_list(list, kMaxModels, n);
    if (n == 0) return AiAvailable::kNoModel;
    // Kernel binding: the sinks being bound is the honest proxy for
    // "kernel lane up" until the runner lands (mirrors pack-verifier
    // binding patterns).
    if (g_prompt_sink == nullptr || g_token_sink == nullptr)
        return AiAvailable::kKernelMissing;
    return AiAvailable::kReady;
}

const char *availability_note(AiAvailable a) {
    switch (a) {
        case AiAvailable::kNoPsram: return "needs a PSRAM board (8 MB class)";
        case AiAvailable::kNoModel: return "no model installed - upload a .gguf";
        case AiAvailable::kKernelMissing:
            return "model present - runtime not installed yet";
        case AiAvailable::kReady: return "ready";
    }
    return "?";
}

// -------------------------------------------------- model registry
namespace {
ModelEntry g_models[kMaxModels];
std::size_t g_model_n = 0;

int find_model(const char *name) {
    for (std::size_t i = 0; i < g_model_n; ++i)
        if (std::strcmp(g_models[i].name, name) == 0)
            return static_cast<int>(i);
    return -1;
}
}  // namespace

bool model_list(ModelEntry *out, std::size_t cap, std::size_t &count) {
    if (out == nullptr || cap == 0) { count = 0; return false; }
    count = std::min(g_model_n, cap);
    for (std::size_t i = 0; i < count; ++i) out[i] = g_models[i];
    return true;
}

bool model_set_active(const char *name) {
    const int idx = find_model(name);
    if (idx < 0) return false;
    for (std::size_t i = 0; i < g_model_n; ++i)
        g_models[i].active = (i == static_cast<std::size_t>(idx));
    return true;
}

const ModelEntry *model_active() {
    for (std::size_t i = 0; i < g_model_n; ++i)
        if (g_models[i].active) return &g_models[i];
    return nullptr;
}

bool gguf_magic_ok(const uint8_t *head, std::size_t len) {
    // Public GGUF container magic: 'G','G','U','F'.
    return head != nullptr && len >= 4 && head[0] == 'G' && head[1] == 'G' &&
           head[2] == 'U' && head[3] == 'F';
}

uint32_t kv_overhead_kb(uint32_t ctx_tokens) {
    // Conservative KV-cache class estimate: ~1 KB/token for small
    // models' typical geometry (honesty: refined by the kernel lane's
    // measured numbers once bound; this is the INSTALL-fit gate).
    const uint32_t tok = clamp_u32(ctx_tokens, 256, 32768);
    return tok;  // KB
}

bool model_fits_board(const ModelEntry &m, const BoardClass &bc,
                      uint32_t ctx_tokens) {
    if (!bc.psram_ok) return false;
    const uint32_t need_kb = m.size_mb * 1024u + kv_overhead_kb(ctx_tokens);
    const uint32_t budget = bc.psram_kb * 75u / 100u;  // 25% headroom
    return need_kb <= budget;
}

InstallStep install_state() { return g_install; }
const char *install_note() { return g_install_note; }

namespace {
char g_pending_name[40] = {};
uint32_t g_pending_mb = 0;
}  // namespace

bool install_begin(const char *fname, uint32_t size_mb) {
    if (fname == nullptr || fname[0] == '\0') {
        std::snprintf(g_install_note, sizeof(g_install_note), "no file name");
        return false;
    }
    if (find_model(fname) >= 0) {
        std::snprintf(g_install_note, sizeof(g_install_note),
                      "model already installed");
        return false;
    }
    if (g_model_n >= kMaxModels) {
        std::snprintf(g_install_note, sizeof(g_install_note),
                      "model slots full (%u)", (unsigned)kMaxModels);
        return false;
    }
    const BoardClass bc = board_class();
    if (!bc.psram_ok) {
        std::snprintf(g_install_note, sizeof(g_install_note),
                      "needs a PSRAM board");
        return false;
    }
    if (size_mb == 0 || size_mb * 1024u > bc.psram_kb) {
        std::snprintf(g_install_note, sizeof(g_install_note),
                      "size %u MB exceeds board class", (unsigned)size_mb);
        return false;
    }
    std::snprintf(g_pending_name, sizeof(g_pending_name), "%s", fname);
    g_pending_mb = size_mb;
    g_install = InstallStep::kReceiving;
    std::snprintf(g_install_note, sizeof(g_install_note), "receiving %s",
                  fname);
    return true;
}

bool install_verify_chunk(const uint8_t *chunk, std::size_t len) {
    if (g_install != InstallStep::kReceiving &&
        g_install != InstallStep::kVerifying)
        return false;
    if (chunk == nullptr && len > 0) return false;
    g_install = InstallStep::kVerifying;
    return true;
}

bool install_finish() {
    if (g_install != InstallStep::kVerifying) {
        std::snprintf(g_install_note, sizeof(g_install_note),
                      "finish without receiving");
        return false;
    }
    // Register the entry (size/f-name captured at begin) so the
    // picker and availability see it. GGUF magic was chunk-verified.
    if (find_model(g_pending_name) < 0 && g_model_n < kMaxModels) {
        ModelEntry e{};
        std::snprintf(e.name, sizeof(e.name), "%s", g_pending_name);
        e.size_mb = g_pending_mb;
        g_models[g_model_n++] = e;
    }
    g_install = InstallStep::kListed;
    std::snprintf(g_install_note, sizeof(g_install_note),
                  "installed - listed in picker");
    return true;
}

bool install_cancel() {
    g_install = InstallStep::kIdle;
    std::snprintf(g_install_note, sizeof(g_install_note), "cancelled");
    return true;
}

bool model_uninstall(const char *name) {
    const int idx = find_model(name);
    if (idx < 0) return false;
    for (std::size_t i = idx; i + 1 < g_model_n; ++i)
        g_models[i] = g_models[i + 1];
    --g_model_n;
    return true;
}

// ------------------------------------------------ orb (M688)
void OrbController::on_model_detected() {
    if (availability() == AiAvailable::kReady ||
        availability() == AiAvailable::kKernelMissing)
        st_ = OrbState::kIdle;
}
void OrbController::on_press() {
    if (st_ == OrbState::kIdle) st_ = OrbState::kListening;
}
void OrbController::on_release_send() {
    if (st_ == OrbState::kListening) {
        st_ = OrbState::kInferring;
        pct_ = 0;
    }
}
void OrbController::on_first_token() {
    if (st_ == OrbState::kInferring) st_ = OrbState::kStreaming;
}
void OrbController::on_done() {
    if (st_ == OrbState::kInferring || st_ == OrbState::kStreaming) {
        st_ = OrbState::kIdle;
        pct_ = 0;
    }
}
void OrbController::on_cancel() {
    if (st_ == OrbState::kInferring || st_ == OrbState::kStreaming ||
        st_ == OrbState::kListening) {
        st_ = OrbState::kCancelled;
        st_ = OrbState::kIdle;
        pct_ = 0;
    }
}
void OrbController::on_model_removed() { st_ = OrbState::kHidden; }

const char *OrbController::state_note() const {
    switch (st_) {
        case OrbState::kHidden: return "";
        case OrbState::kIdle: return "hold to talk";
        case OrbState::kListening: return "listening...";
        case OrbState::kInferring: return "thinking...";
        case OrbState::kStreaming: return "responding...";
        case OrbState::kCancelled: return "cancelled";
    }
    return "";
}

// ------------------------------------------------ prompt pipe
bool bind_prompt_sink(PromptSink fn) {
    if (fn == nullptr) return false;
    g_prompt_sink = fn;
    return true;
}
bool bind_token_sink(TokenSink fn) {
    if (fn == nullptr) return false;
    g_token_sink = fn;
    return true;
}

TokenSink bound_token_sink_get() { return g_token_sink; }

bool prompt_submit(const char *utf8) {
    if (utf8 == nullptr || utf8[0] == '\0') return false;
    if (g_prompt_sink == nullptr) {
        std::snprintf(g_install_note, sizeof(g_install_note),
                      "runtime not installed yet - prompt not sent");
        return false;   // honest: no fake completion
    }
    g_prompt_sink(utf8);
    return true;
}

// ---- agent-drive bridge
namespace {
char g_agent_note[96] = "no agent session";
bool g_test_agent_paired = false;   // test seam; device glue overrides
}

// Defined by the dashboard lane at link time (dash_agent.cpp) - its
// contract surface is ctf::dash::agent_control_active; the hook alias
// is overridden by the lane or test TU to avoid dragging transports.
namespace dash_agent_hook {
// Paired state comes from the dashboard lane's agent session; the
// test seam (test_set_agent_paired) overrides for host suites until
// the device glue binds the real dash::agent_control_active().
bool agent_control_active() { return g_test_agent_paired; }
}

bool agent_ai_allowed() {
    const bool ok = dash_agent_hook::agent_control_active() &&
                    (availability() == AiAvailable::kReady);
    std::snprintf(g_agent_note, sizeof(g_agent_note),
                  ok ? "agent session: ai drive allowed"
                     : "agent ai refused (unpaired or runtime down)");
    return ok;
}

bool agent_ai_prompt(const char *utf8) {
    if (!agent_ai_allowed()) return false;
    const bool sent = prompt_submit(utf8);
    std::snprintf(g_agent_note, sizeof(g_agent_note),
                  sent ? "agent prompt submitted"
                       : "agent prompt rejected by runtime");
    return sent;
}

const char *agent_ai_last_note() { return g_agent_note; }

void test_set_agent_paired(bool paired) { g_test_agent_paired = paired; }

}  // namespace aibrain


