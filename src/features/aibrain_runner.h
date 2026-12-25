#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "features/aibrain.h"
#include "features/aibrain_platform.h"

// Bundled llama.cpp runner — the IKernel implementation the firmware
// ships for PSRAM-class boards (M687 amendment: runtime built-in,
// user just adds a .gguf). Konan lane, Dec 24, 2026.
//
// STRUCTURE (device-lane boundary): this header + the state machine
// and token plumbing below are host-testable (aibrain_runner_tests).
// The llama.h CALLS live in one clearly-marked device-lane section
// (LLAMA_CPP_CALLS guard) so the host suites exercise the state
// machine with the stub kernel, while the device lane compiles the
// real thing — same file, one ifdef, no divergence.
//
// Decode loop (upstream simple-chat shape, simplified):
//   tokenize prompt -> llama_decode ctx -> sampler chain (greedy or
//   mirostat-lite) -> token-to-piece -> TokenSink per token ->
//   eos or n_past budget -> Finished.

namespace aibrain {

class LlamaRunner : public IKernel {
public:
    KernelDesc desc() const override {
#ifdef AIBRAIN_LLAMA_CPP_CALLS
        return KernelDesc{"llamacpp-bundled", true};
#else
        return KernelDesc{"llamacpp-bundled (stub)", true};
#endif
    }

    bool load(const ModelEntry &m, uint32_t ctx_tokens, char *note,
              std::size_t note_n) override;
    bool generate_start(const char *prompt_utf8) override;
    void generate_cancel() override;
    bool pump(Event &out) override;

    // Runner params (dashboard config panel drives these).
    struct Params {
        uint32_t n_predict_max = 256;
        float temperature = 0.8f;
        uint32_t top_k = 40;
        float top_p = 0.95f;
        uint32_t seed = 0;   // 0 = derive from time (device lane)
    };
    void set_params(const Params &p) { params_ = p; }
    const Params &params() const { return params_; }

private:
    Params params_{};
    ModelEntry model_{};
    uint32_t ctx_tokens_ = 0;
    std::vector<uint8_t> prompt_;   // utf8 bytes of pending prompt
    bool generating_ = false;
    uint32_t tokens_emitted_ = 0;

#ifdef AIBRAIN_LLAMA_CPP_CALLS
    // opaque pointers to the llama structs (kept void* to avoid
    // leaking llama.h into every includer):
    void *model_ = nullptr;   // llama_model*
    void *ctx_ = nullptr;     // llama_context*
    void *sampler_ = nullptr; // llama_sampler*
    std::vector<llama_token> tokens_;  // needs llama.h: device-lane only
#endif
};

// Singleton accessor the dashboard module binds as the default kernel
// on PSRAM-class boards.
LlamaRunner &bundled_runner();

}  // namespace aibrain
