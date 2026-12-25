// AI Brain platform-layer tests (aibrain.{h,cpp}): board gating,
// GGUF sanity, install state machine, fit math, orb state machine,
// honest unbound-runtime behavior. Konan lane, Dec 24, 2026.
#include "features/aibrain.h"

#include <cstdio>
#include <cstring>
#include <string>

static int failures = 0;
static void expect(bool cond, const char *what) {
    if (!cond) { std::printf("FAIL: %s\n", what); ++failures; }
    else std::printf("ok: %s\n", what);
}

using namespace aibrain;

// dashboard-lane extern satisfied by the test (paired=toggle)


int main() {
    // ---- board gating
    {
        BoardClass weak;  // defaults: no psram
        board_class_override_for_test(weak);
        expect(availability() == AiAvailable::kNoPsram, "no-psram class");
        expect(std::string(availability_note(availability())) ==
                   "needs a PSRAM board (8 MB class)",
               "no-psram note truthful");

        BoardClass ok{};
        ok.psram_ok = true;
        ok.psram_kb = 8192;
        ok.mic_present = true;
        board_class_override_for_test(ok);
        expect(availability() == AiAvailable::kNoModel,
               "psram board without models = kNoModel");
    }

    // ---- GGUF magic
    {
        const uint8_t g[4] = {'G', 'G', 'U', 'F'};
        expect(gguf_magic_ok(g, 4), "GGUF magic accepted");
        const uint8_t bad[4] = {'P', 'K', 3, 4};
        expect(!gguf_magic_ok(bad, 4), "non-GGUF refused");
        expect(!gguf_magic_ok(g, 2), "short head refused");
    }

    // ---- fit math
    {
        BoardClass ok{};
        ok.psram_ok = true;
        ok.psram_kb = 8192;
        ModelEntry m{};
        m.size_mb = 4;                     // 4096 KB weights
        expect(model_fits_board(m, ok, 2048), "4MB model + 2k ctx fits 8MB");
        ModelEntry big{};
        big.size_mb = 64;
        expect(!model_fits_board(big, ok, 8192),
               "64MB model refused on 8MB class (fit honesty)");
        // 25% headroom boundary: 8MB*0.75 = 6144; 5MB model + 1k kv =
        // 5120+1024 = 6144 => fits exactly.
        ModelEntry edge{};
        edge.size_mb = 5;
        expect(model_fits_board(edge, ok, 1024), "edge fit exactly at 75%");
        expect(kv_overhead_kb(1) == 256, "ctx floor clamps at 256");
    }

    // ---- install state machine
    {
        BoardClass ok{};
        ok.psram_ok = true;
        ok.psram_kb = 8192;
        board_class_override_for_test(ok);
        expect(install_begin(nullptr, 4) == false, "null name refused");
        expect(install_begin("", 4) == false, "empty name refused");
        expect(install_begin("tiny-q4.gguf", 4), "install begins");
        expect(install_state() == InstallStep::kReceiving, "receiving");
        const uint8_t g[4] = {'G', 'G', 'U', 'F'};
        expect(install_verify_chunk(g, 4), "chunks verified");
        expect(install_finish(), "finish -> listed");
        expect(install_state() == InstallStep::kListed, "listed state");
        expect(install_begin("tiny-q4.gguf", 4) == false,
               "duplicate install refused");
        expect(install_cancel(), "cancel returns to idle");
        expect(install_finish() == false,
               "finish without receive refused");
    }

    // ---- orb (M688) full journey
    {
        OrbController orb;
        expect(!orb.overlay_visible(), "orb hidden pre-model");
        orb.on_model_detected();
        // kKernelMissing (sinks unbound) still shows the orb with an
        // honest note - the button exists, pressing states truthfully.
        expect(orb.overlay_visible(), "orb appears on model detection");
        expect(std::string(orb.state_note()) == "hold to talk", "idle note");
        orb.on_press();
        expect(orb.state() == OrbState::kListening, "press -> listening");
        orb.on_release_send();
        expect(orb.state() == OrbState::kInferring, "release -> inferring");
        orb.set_progress_pct(50);
        expect(orb.progress_pct() == 50, "progress tracked");
        orb.on_first_token();
        expect(orb.state() == OrbState::kStreaming, "first token -> streaming");
        expect(orb.state_note() == std::string("responding..."),
               "streaming note");
        orb.on_done();
        expect(orb.state() == OrbState::kIdle && orb.progress_pct() == 0,
               "done -> idle, progress reset");
        // Cancel mid-inference.
        orb.on_release_send();
        orb.on_cancel();
        expect(orb.state() == OrbState::kIdle, "cancel returns to idle");
        orb.on_model_removed();
        expect(!orb.overlay_visible(), "model removed -> orb hidden");
    }

    // ---- prompt honesty without kernel
    {
        expect(!prompt_submit("hello"), "unbound runtime refuses prompt");
        // Bind sinks -> ready.
        static char last_prompt[64];
        static int tokens = 0;
        auto psink = +[](const char *p) {
            std::snprintf(last_prompt, sizeof(last_prompt), "%s", p);
        };
        auto tsink = +[](const char *) { ++tokens; };
        expect(bind_prompt_sink(psink), "prompt sink bound");
        expect(bind_token_sink(tsink), "token sink bound");
        expect(prompt_submit("hello"), "bound runtime accepts prompt");
        expect(std::string(last_prompt) == "hello", "prompt delivered");
        expect(availability() == AiAvailable::kReady,
               "model listed + sinks bound = genuinely ready");
    }

    // ---- agent-drive bridge (dash_agent contract ext)
    {
        expect(!agent_ai_allowed(), "unpaired agent refused");
        test_set_agent_paired(true);
        // runtime bound earlier in test; model listed -> allowed
        expect(agent_ai_allowed(), "paired + ready = allowed");
        expect(agent_ai_prompt("sd card status"), "agent submits prompt");
        expect(std::string(agent_ai_last_note()).find("submitted") != std::string::npos, "agent note reflects submit");
        test_set_agent_paired(false);
    }

    // ---- uninstall
    {
        expect(!model_uninstall("ghost.gguf"), "unknown uninstall refused");
    }

    if (failures == 0) std::printf("AIBRAIN: ALL OK\n");
    else std::printf("AIBRAIN: %d CHECK(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
