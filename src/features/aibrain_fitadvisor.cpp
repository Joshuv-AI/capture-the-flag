// Fit advisor — implementation. All numbers derive from the SAME fit
// math the device enforces (model_fits_board); nothing doubled.
#include "features/aibrain_fitadvisor.h"

#include <algorithm>
#include <cstdio>

namespace aibrain {

FitEnvelope fit_envelope(const BoardClass &bc) {
    FitEnvelope e;
    if (!bc.psram_ok || bc.psram_kb == 0) {
        e.known = true;   // known: this board class cannot host locally
        e.note = bc.psram_ok
                     ? "board reports no usable PSRAM - use the companion "
                       "route (host runs the model, board is the remote)"
                     : "legacy class - companion route only";
        e.quant_recommendation = "n/a (companion route)";
        return e;
    }
    const uint32_t budget_kb = bc.psram_kb * 75u / 100u;  // headroom rule
    // Largest weights that fit with the SMALL viable ctx (1k tokens,
    // KV ~1 KB/token by the shared estimator):
    const uint32_t ctx_min = 1024;
    const uint32_t max_weights_kb =
        budget_kb > ctx_min ? budget_kb - kv_overhead_kb(ctx_min) : 0;
    e.known = true;
    e.max_model_mb = max_weights_kb / 1024u;
    // Recommended ctx: walk down from 4k until max-weight model fits.
    uint32_t ctx = 4096;
    while (ctx > ctx_min) {
        ModelEntry probe{};
        probe.size_mb = e.max_model_mb;
        if (model_fits_board(probe, bc, ctx)) break;
        ctx /= 2;
    }
    e.recommended_ctx = ctx;
    e.quant_recommendation =
        "choose Q4_K_M (or smaller quant) at or under " +
        std::to_string(e.max_model_mb) + " MB";
    char b[160];
    std::snprintf(b, sizeof(b),
                  "this board takes models up to %u MB (about %u-ish "
                  "params at Q4_K_M), %u-token context",
                  (unsigned)e.max_model_mb,
                  (unsigned)(e.max_model_mb * 250u),   // ~250M params/MB Q4
                  (unsigned)e.recommended_ctx);
    e.note = b;
    return e;
}

FitVerdict fit_verdict(const ModelEntry &m, const BoardClass &bc,
                       uint32_t ctx_tokens) {
    FitVerdict v;
    if (!bc.psram_ok) {
        v.fits = false;
        v.card_line =
            "companion route only - this board cannot host models";
        return v;
    }
    const uint32_t budget_kb = bc.psram_kb * 75u / 100u;
    const uint32_t need_kb = m.size_mb * 1024u + kv_overhead_kb(ctx_tokens);
    const bool fits = need_kb <= budget_kb;
    char b[160];
    if (fits) {
        const uint32_t margin_pct =
            budget_kb > 0 ? 100u - (need_kb * 100u / budget_kb) : 0;
        std::snprintf(b, sizeof(b),
                      "fits: %u MB + %u ctx uses %u%% of budget",
                      (unsigned)m.size_mb, (unsigned)ctx_tokens,
                      (unsigned)(100 - margin_pct));
    } else {
        std::snprintf(b, sizeof(b),
                      "too big for this board: %u MB + %u ctx needs %u KB, "
                      "budget is %u KB (pick a smaller quant or fewer ctx)",
                      (unsigned)m.size_mb, (unsigned)ctx_tokens,
                      (unsigned)need_kb, (unsigned)budget_kb);
    }
    v.fits = fits;
    v.card_line = b;
    return v;
}

std::string fit_envelope_json(const FitEnvelope &e) {
    std::string o = "{\"fit\":{";
    o += "\"known\":" + std::string(e.known ? "true" : "false");
    o += ",\"max_model_mb\":" + std::to_string(e.max_model_mb);
    o += ",\"recommended_ctx\":" + std::to_string(e.recommended_ctx);
    // Plain-string JSON, quotes escaped minimally (notes are ours).
    std::string note = e.note, quant = e.quant_recommendation;
    for (auto &s : {&note, &quant})
        for (std::size_t i = 0; i < s->size(); ++i)
            if ((*s)[i] == '"') s->insert(i++, "\\");
    o += ",\"quant\":\"" + quant + "\",\"note\":\"" + note + "\"";
    o += "}}";
    return o;
}

}  // namespace aibrain
