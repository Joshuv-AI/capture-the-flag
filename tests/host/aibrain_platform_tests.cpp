// AI Brain platform tests: kernel ABI binding + swap, audio PTT
// contract per mic class, orb hit geometry. Konan lane, Dec 24, 2026.
#include "features/aibrain_platform.h"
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

namespace {
// Fake kernel implementing the ABI (the shape the llama.cpp port or
// the companion proxy will take).
class FakeKernel : public IKernel {
public:
    KernelDesc desc() const override {
        return KernelDesc{"fake-backend", true};
    }
    bool load(const ModelEntry &, uint32_t, char *note,
              std::size_t n) override {
        std::snprintf(note, n, "loaded");
        return true;
    }
    bool generate_start(const char *) override { return true; }
    void generate_cancel() override {}
    bool pump(Event &out) override {
        out.kind = KernelEvent::kToken;
        out.payload = "hi";
        return true;
    }
};
}  // namespace

int main() {
    // ---- kernel registry
    {
        expect(kernel_backend_name() == std::string("none bound"),
               "no backend bound initially");
        FakeKernel k;
        expect(bind_kernel(&k), "kernel binds");
        expect(kernel_backend_name() == std::string("fake-backend"),
               "backend name surfaces (dashboard honesty)");
        FakeKernel k2;
        expect(bind_kernel(&k2), "rebind allowed (host/board swap)");
        expect(bound_kernel() == &k2, "latest binding wins");
    }

    // ---- audio contract
    {
        mic_class_override_for_test(MicBoardClass::kNone);
        AudioSink sink = [](const AudioFrame &) {};
        expect(!ptt_audio_begin(sink), "no-mic begin refused");
        expect(std::string(ptt_last_error()).find("no microphone") !=
                   std::string::npos,
               "refusal reason states mic absence");
        expect(!ptt_audio_end(), "end without session refused");

        mic_class_override_for_test(MicBoardClass::kI2sInmp441);
        expect(std::string(mic_class_name(mic_class())) ==
                   "INMP441 (I2S MEMS)",
               "INMP441 class named");
        expect(ptt_audio_begin(sink), "mic present: session opens");
        expect(ptt_audio_active(), "active flag");
        expect(ptt_audio_end(), "session ends");
        expect(!ptt_audio_active(), "inactive after end");
        expect(ptt_audio_begin(nullptr) == false, "null sink refused");
    }

    // ---- orb geometry (hit test)
    {
        orb_ui::Layout l;  // 82%/78% on 240x320 -> (196, 249), r=30
        expect(orb_ui::orb_hit_test(196, 249, l), "center hits");
        expect(orb_ui::orb_hit_test(210, 260, l), "within forgiveness ring");
        expect(!orb_ui::orb_hit_test(20, 20, l), "far corner misses");
        expect(!orb_ui::orb_hit_test(196, 249 - 60, l),
               "just above ring misses");
        // Drag persistence = same layout struct; renderer's problem,
        // geometry already proven.
        l.x_pct = 15;
        expect(orb_ui::orb_hit_test(36, 249, l), "dragged anchor re-hits");
    }

    // ---- cross-check: kernel binding upgrades availability story
    {
        // (doc-level tie: aibrain.h availability + platform kernel = UX)
        expect(bound_kernel() != nullptr,
               "brain layer sees live kernel for status rendering");
    }

    if (failures == 0) std::printf("AIBRAIN_PLATFORM: ALL OK\n");
    else std::printf("AIBRAIN_PLATFORM: %d CHECK(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
