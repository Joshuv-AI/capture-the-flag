// Fit-advisor tests: envelope math, verdict cards, JSON shape, and
// the "unknown/legacy board" honest states. Konan lane, Dec 24, 2026.
#include "features/aibrain_fitadvisor.h"

#include <cstdio>
#include <cstring>
#include <algorithm>
#include <string>

static int failures = 0;
static void expect(bool cond, const char *what) {
    if (!cond) { std::printf("FAIL: %s\n", what); ++failures; }
    else std::printf("ok: %s\n", what);
}

using namespace aibrain;

int main() {
    // ---- 8MB PSRAM class (the sweet-spot devkit)
    {
        BoardClass bc{};
        bc.psram_ok = true;
        bc.psram_kb = 8192;
        auto e = fit_envelope(bc);
        expect(e.known, "8MB class known");
        // budget 6144 KB; minus 1k kv = 5120 KB = 5 MB max weights
        expect(e.max_model_mb == 5, "8MB class: 5MB max weights");
        // verify a 5MB model at recommended ctx passes the SHARED gate
        ModelEntry m{};
        m.size_mb = e.max_model_mb;
        expect(model_fits_board(m, bc, e.recommended_ctx),
               "envelope model passes device fit gate (single math)");
        expect(e.note.find("5 MB") != std::string::npos,
               "plain statement names the envelope");
        expect(e.quant_recommendation.find("Q4_K_M") != std::string::npos,
               "quant guidance in community terms");
    }
    // ---- legacy/none
    {
        BoardClass none{};
        none.psram_ok = false;
        auto e = fit_envelope(none);
        expect(e.known && e.max_model_mb == 0, "legacy: known, zero local");
        expect(e.note.find("companion") != std::string::npos,
               "companion route offered for CYD-class");
        BoardClass ok{};
        ok.psram_ok = true;
        ok.psram_kb = 0;  // weird but reported
        auto e2 = fit_envelope(ok);
        expect(e2.note.find("companion") != std::string::npos ||
                   e2.note.find("no usable") != std::string::npos,
               "zero-psram anomaly handled honestly");
    }
    // ---- 16MB class scales up
    {
        BoardClass bc{};
        bc.psram_ok = true;
        bc.psram_kb = 16384;
        auto e = fit_envelope(bc);
        expect(e.max_model_mb == 11, "16MB class: 11MB max (12288-1024)");
        expect(e.note.find("11 MB") != std::string::npos, "16MB note");
    }
    // ---- verdict cards
    {
        BoardClass bc{};
        bc.psram_ok = true;
        bc.psram_kb = 8192;
        ModelEntry m{};
        m.size_mb = 2;
        auto v = fit_verdict(m, bc, 2048);
        expect(v.fits && v.card_line.find("fits") == 0, "small model fits");
        ModelEntry huge{};
        huge.size_mb = 32;
        auto vh = fit_verdict(huge, bc, 4096);
        expect(!vh.fits &&
                   vh.card_line.find("too big") == 0 &&
                   vh.card_line.find("smaller quant") != std::string::npos,
               "overflow card advises smaller quant");
        BoardClass none{};
        none.psram_ok = false;
        auto vn = fit_verdict(m, none, 2048);
        expect(!vn.fits &&
                   vn.card_line.find("companion") != std::string::npos,
               "CYD-class card routes to companion");
    }
    // ---- JSON shape
    {
        BoardClass bc{};
        bc.psram_ok = true;
        bc.psram_kb = 8192;
        auto js = fit_envelope_json(fit_envelope(bc));
        expect(js.find("\"known\":true") != std::string::npos &&
                   js.find("\"max_model_mb\":5") != std::string::npos,
               "json carries envelope");
        expect(js.find("\"quant\":\"") != std::string::npos,
               "json quant string");
        // parses-by-eye sanity: balanced braces
        expect(std::count(js.begin(), js.end(), '{') ==
                   std::count(js.begin(), js.end(), '}'),
               "json balanced");
    }

    if (failures == 0) std::printf("FITADVISOR: ALL OK\n");
    else std::printf("FITADVISOR: %d CHECK(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
