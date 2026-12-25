#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// AI Brain platform layer — Konan lane, Dec 24, 2026, M687/M688
// (matrix Part R). Board-gated model runner MANAGEMENT logic; the
// llama.cpp-class INFERENCE KERNEL itself is the platform lane's
// port job (recorded as the open decision in the matrix row) — this
// module owns everything around it that is groundable now:
//
//   1. Board capability probe: PSRAM/flash class -> AI Brain
//      available/grayed, with the truthful reason ("needs PSRAM").
//   2. Model registry: GGUF files on SD/the model dir, size/RAM-fit
//      math against board class, active-model pick, per-model notes
//      (quant, params, tokens-sec measured later by the kernel lane).
//   3. Install/uninstall state machine: uploaded -> verified (GGUF
//      magic + size sane) -> listed -> active; removal frees slot.
//   4. "No restriction" policy recorded: the device runs the user's
//      model as-is — content policy belongs to the model, never to
//      us; nothing in this layer filters prompts or outputs.
//   5. Orb overlay state machine (M688): idle/listening/inference/
//      streaming/cancel — screen-agnostic floating button contract
//      for the UI lane; progress semantics Joshua specced (spin =
//      thinking, fill = streaming tokens, tap = cancel).
//
// Honesty: no kernel on board => prompts enqueue but the orb states
// "runtime not installed yet" — never a fake completion.

namespace aibrain {

// ------------------------------------------------- board capability
struct BoardClass {
    bool psram_ok = false;        // >= 8 MB PSRAM detected
    uint32_t psram_kb = 0;
    uint32_t flash_free_kb = 0;   // app-partition free space
    bool mic_present = false;     // I2S mic class fitted
    bool speaker_present = false; // out (optional; orb works silent)
};

enum class AiAvailable : uint8_t {
    kNoPsram = 0,     // grayed: "needs a PSRAM board"
    kNoModel,         // board fine, zero models installed
    kReady,           // model(s) present, kernel bound
    kKernelMissing,   // models present, kernel lane not bound yet
};

BoardClass board_class();                       // device lane fills
void board_class_override_for_test(const BoardClass &bc);  // host/sim
AiAvailable availability();

const char *availability_note(AiAvailable a);   // honest UI text

// -------------------------------------------------- model registry
struct ModelEntry {
    char name[40] = {};        // file name stem
    uint32_t size_mb = 0;
    uint8_t quant = 0;         // 0=unknown, else enum id from pack
    uint32_t ctx_tokens = 0;   // chosen ctx at load
    bool active = false;       // exactly one active max
};

constexpr std::size_t kMaxModels = 8;

bool model_list(ModelEntry *out, std::size_t cap, std::size_t &count);
bool model_set_active(const char *name);
const ModelEntry *model_active();

// GGUF sanity: magic "GGUF" (public container format) + non-zero
// size + board fit (size_mb <= psram budget class math below).
bool gguf_magic_ok(const uint8_t *head, std::size_t len);

// Fit math (honest, conservative): weights+KV need ~(size_mb * 1024)
// KB + ctx_overhead_kb(ctx) ; require 25% PSRAM headroom.
uint32_t kv_overhead_kb(uint32_t ctx_tokens);
bool model_fits_board(const ModelEntry &m, const BoardClass &bc,
                      uint32_t ctx_tokens);

// Install/uninstall transitions (device lane performs IO; here the
// state transitions + naming hygiene).
enum class InstallStep : uint8_t {
    kIdle = 0, kReceiving, kVerifying, kListed, kActive, kFailed,
};
InstallStep install_state();
const char *install_note();     // includes failure reason verbatim
bool install_begin(const char *fname, uint32_t size_mb);
bool install_verify_chunk(const uint8_t *chunk, std::size_t len);
bool install_finish();          // magic + fit checked -> Listed
bool install_cancel();
bool model_uninstall(const char *name);

// Device-lane hook: publish the REAL board class (called once at
// boot by the hal lane after psram/flash/audio probes).
void board_class_commit(const BoardClass &bc);

// ------------------------------------------------ orb (M688)
enum class OrbState : uint8_t {
    kHidden = 0,   // no model/kernel -> no orb
    kIdle,         // visible, tap-hold to talk
    kListening,    // mic open (release to send)
    kInferring,    // spin: model thinking
    kStreaming,    // fill: tokens arriving
    kCancelled,
};

class OrbController {
public:
    void on_model_detected();      // Hidden -> Idle
    void on_press();               // Idle -> Listening
    void on_release_send();        // Listening -> Inferring
    void on_first_token();         // Inferring -> Streaming
    void on_done();                // Streaming/Inferring -> Idle
    void on_cancel();              // any -> Cancelled -> Idle
    void on_model_removed();       // any -> Hidden

    OrbState state() const { return st_; }
    bool overlay_visible() const { return st_ != OrbState::kHidden; }
    // Progress semantic for the renderer (0..100; spin when inferring).
    uint8_t progress_pct() const { return pct_; }
    void set_progress_pct(uint8_t p) { pct_ = p > 100 ? 100 : p; }
    const char *state_note() const;    // honest orb subtitle

private:
    OrbState st_ = OrbState::kHidden;
    uint8_t pct_ = 0;
};

// Prompt pipe (text in, tokens out) - the kernel lane binds sinks.
using PromptSink = void (*)(const char *prompt_utf8);
using TokenSink = void (*)(const char *token_utf8);
bool bind_prompt_sink(PromptSink fn);
bool bind_token_sink(TokenSink fn);
TokenSink bound_token_sink_get();
bool prompt_submit(const char *utf8);   // orb/pathway entry; queues

// Test seam (host suites): toggles paired state before glue exists.
void test_set_agent_paired(bool paired);

// ---- Agent-drive bridge (extends the existing dash_agent contract):
// a PARED PC agent (dash_agent token pairing, existing surface) can
// drive AI-Brain sessions remotely - submit prompts, watch orb state
// via the sense stream, stream tokens back over the dashboard
// transport. Same trust boundary as agent_control_active(): nothing
// happens without the pairing token; unpaired = refused, stated.
bool agent_ai_allowed();            // paired AND ai-available
bool agent_ai_prompt(const char *utf8);  // paired-agent submit path
const char *agent_ai_last_note();   // streamed status line for sense UI

}  // namespace aibrain
