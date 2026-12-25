#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "features/aibrain.h"

// Dashboard Fit Advisor — Konan lane, Dec 24, 2026 (M687 amendment).
// Answers the user's ONE pre-download question honestly:
//   "how big a model can THIS connected board take?"
// The board self-reports its class over the pairing connection (the
// same link that serves the dashboard), the advisor turns that into:
//   - a plain-envelope statement (max model MB, usable ctx)
//   - a per-candidate verdict for the picker's upload cards
//   - quant guidance in community terms (Q4_K_M default)
// NO estimator theater: every number derives from the board_class
// structure + the same fit math the device enforces (model_fits_board).
// Unknown/legacy boards get the honest "capacity unknown until the
// board reports" state — never a guessed envelope.

namespace aibrain {

struct FitEnvelope {
    bool known = false;             // board class reported?
    uint32_t max_model_mb = 0;      // headline: biggest bundle-able weights
    uint32_t recommended_ctx = 0;   // ctx that fits WITH max model
    std::string quant_recommendation;  // "Q4_K_M or smaller"
    std::string note;               // one-line plain-language summary
};

// From a reported board class (the dashboard receives the same struct
// the device publishes over /api/state — sensing "thru the board").
FitEnvelope fit_envelope(const BoardClass &bc);

// Verdict for one candidate upload (picker card / upload pre-check).
struct FitVerdict {
    bool fits = false;
    std::string card_line;    // picker card text, honest
};
FitVerdict fit_verdict(const ModelEntry &m, const BoardClass &bc,
                       uint32_t ctx_tokens);

// JSON fragment for the dashboard (embedded in /api/state extension).
std::string fit_envelope_json(const FitEnvelope &e);

}  // namespace aibrain
