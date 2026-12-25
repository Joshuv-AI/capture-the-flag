// Bundled llama.cpp runner — state machine + device-lane call sites.
// The ifdef keeps host suites exercising the real state machine while
// the device lane compiles the true llama.h calls in the marked
// section. See aibrain_runner.h; assessment: docs/AIBRAIN-RUNTIME-PORT.md.
#include "features/aibrain_runner.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

#ifdef AIBRAIN_LLAMA_CPP_CALLS
#include "llama.h"
#endif

namespace aibrain {

bool LlamaRunner::load(const ModelEntry &m, uint32_t ctx_tokens,
                       char *note, std::size_t note_n) {
    model_ = m;
    ctx_tokens_ = ctx_tokens;
    if (!model_fits_board(m, board_class(), ctx_tokens)) {
        std::snprintf(note, note_n,
                      "model does not fit this board class (honesty gate)");
        return false;
    }
#ifdef AIBRAIN_LLAMA_CPP_CALLS
    // ---- LLAMA_CPP_CALLS section (device lane with real vendored lib)
    // Path on SD/flash: model name stems from the picker entry.
    char path[96];
    std::snprintf(path, sizeof(path), "/models/%s", m.name);
    llama_model_params mp = llama_model_default_params();
    // n_gpu_layers = 0 (CPU backend); use_mmap via VFS fatmm.
    mp.use_mmap = true;
    llama_model *lm = llama_model_load_from_file(path, mp);
    if (lm == nullptr) {
        std::snprintf(note, note_n, "llama_model_load failed: %s", path);
        return false;
    }
    llama_context_params cp = llama_context_default_params();
    cp.n_ctx = ctx_tokens_;
    cp.n_batch = 512;   // prompt absorb width (RAM-gated upstream)
    cp.n_threads = 2;   // S3 dual core; bench tunes
    llama_context *lc = llama_init_from_model(lm, cp);
    if (lc == nullptr) {
        llama_model_free(lm);
        std::snprintf(note, note_n, "llama_init_from_model failed");
        return false;
    }
    model_ = lm;
    ctx_ = lc;
    // Sampler chain: greedy-free config per dashboard params.
    llama_sampler_chain_params sp = llama_sampler_chain_default_params();
    llama_sampler *s = llama_sampler_init_chain(sp);
    llama_sampler_add(s, llama_sampler_init_top_k(params_.top_k));
    llama_sampler_add(s, llama_sampler_init_top_p(params_.top_p, 1));
    llama_sampler_add(s, llama_sampler_init_temp(params_.temperature));
    llama_sampler_add(s, llama_sampler_init_dist(params_.seed));
    sampler_ = s;
    std::snprintf(note, note_n, "loaded (backend: bundled llama.cpp)");
#else
    std::snprintf(note, note_n, "loaded (stub state machine)");
#endif
    return true;
}

bool LlamaRunner::generate_start(const char *prompt_utf8) {
    if (generating_) return false;   // kBusy semantics up top
    if (prompt_utf8 == nullptr || prompt_utf8[0] == '\0') return false;
    prompt_.assign(prompt_utf8, prompt_utf8 + std::strlen(prompt_utf8));
    tokens_emitted_ = 0;
    generating_ = true;
#ifdef AIBRAIN_LLAMA_CPP_CALLS
    // Tokenize + absorb prompt (decode) - device lane.
    const llama_vocab *vocab = llama_model_get_vocab(
        static_cast<llama_model *>(model_));
    const int n_tok = -llama_tokenize(vocab, prompt_.data(),
                                      (int32_t)prompt_.size(), nullptr, 0,
                                      true, true);
    std::vector<llama_token> toks(n_tok);
    llama_tokenize(vocab, prompt_.data(), (int32_t)prompt_.size(),
                   toks.data(), n_tok, true, true);
    llama_batch b = llama_batch_get_one(toks.data(), n_tok);
    if (llama_decode(static_cast<llama_context *>(ctx_), b) != 0) {
        generating_ = false;
        return false;
    }
#endif
    return true;
}

void LlamaRunner::generate_cancel() {
    generating_ = false;
    prompt_.clear();
#ifdef AIBRAIN_LLAMA_CPP_CALLS
    // Upstream: cancellation = stop accepting; sampler state drops at
    // next generate_start (chain reset there).
#endif
}

bool LlamaRunner::pump(Event &out) {
    if (!generating_) return false;
    if (tokens_emitted_ >= params_.n_predict_max) {
        generating_ = false;
        out.kind = KernelEvent::kFinished;
        return true;
    }
#ifdef AIBRAIN_LLAMA_CPP_CALLS
    llama_context *lc = static_cast<llama_context *>(ctx_);
    llama_sampler *s = static_cast<llama_sampler *>(sampler_);
    const llama_vocab *vocab = llama_model_get_vocab(
        static_cast<llama_model *>(model_));
    llama_token t = llama_sampler_sample(s, lc, -1);
    if (llama_vocab_is_eog(vocab, t)) {
        generating_ = false;
        out.kind = KernelEvent::kFinished;
        return true;
    }
    char piece[64];
    const int n = llama_token_to_piece(vocab, t, piece, sizeof(piece), 0,
                                       true);
    if (n <= 0) { out.kind = KernelEvent::kError; out.payload = "piece"; return true; }
    out.kind = KernelEvent::kToken;
    out.payload.assign(piece, (std::size_t)n);
    ++tokens_emitted_;
    llama_batch nb = llama_batch_get_one(&t, 1);
    if (llama_decode(lc, nb) != 0) {
        generating_ = false;
        out.kind = KernelEvent::kFinished;   // ctx exhausted honestly
        return true;
    }
    return true;
#else
    // STUB (host suites): deterministic single token then finish.
    ++tokens_emitted_;
    if (tokens_emitted_ >= 2) {
        generating_ = false;
        out.kind = KernelEvent::kFinished;
    } else {
        out.kind = KernelEvent::kToken;
        out.payload = "[stub]";
    }
    return true;
#endif
}

LlamaRunner &bundled_runner() {
    static LlamaRunner r;
    return r;
}

}  // namespace aibrain
