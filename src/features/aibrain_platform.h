#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "features/aibrain.h"  // ModelEntry + orb state types

// AI Brain — kernel ABI + audio capture abstraction + orb renderer
// contract (Konan lane, Dec 24, 2026). Closes the three recorded
// gaps in a majority-users direction:
//
//   KERNEL ABI (M687): backend-neutral. llama.cpp-class runtimes
//   implement this; the device lane never knows which. Majority
//   strategy: the SAME abi runs the PSRAM micro-port AND a
//   companion/PC host (M626 node) — boards that can't run a model
//   locally still get full brain UX by proxying to the user's own
//   machine over the dashboard transport. No user left behind by
//   silicon.
//
//   AUDIO (I2S device lane): board-class capture matrix with the
//   common setups covered (INMP441/SPH0645 mic classes, M5Stack
//   builtin), PTT-gated; the orb drives it.
//
//   ORB RENDERER (M688): LVGL component — floating draggable circle,
//   state-colored, progress arc; renders above every screen via the
//   top layer; hit-tested without stealing focus.

namespace aibrain {

// -------------------------------------------------------- kernel ABI
enum class KernelEvent : uint8_t {
    kLoaded = 0,     // model in RAM/flash-mmap, ready
    kToken,          // one token decoded (utf8 chunk in payload)
    kFinished,       // generation complete
    kError,          // payload carries human note
    kBusy,           // refuse soft: already generating
};

struct KernelDesc {
    const char *backend_name = "";   // "llamacpp-esp", "llamacpp-host", ...
    bool local_to_board = true;      // false = companion/host proxy
};

// The runtime implements these; the device lane registers one.
class IKernel {
public:
    virtual ~IKernel() = default;
    virtual KernelDesc desc() const = 0;
    // Load the active model; returns false with note on failure.
    virtual bool load(const ModelEntry &m, uint32_t ctx_tokens,
                      char *note, std::size_t note_n) = 0;
    virtual bool generate_start(const char *prompt_utf8) = 0;
    virtual void generate_cancel() = 0;
    // Poll-driven (no blocking tasks in UI lane): pump returns events.
    struct Event {
        KernelEvent kind = KernelEvent::kFinished;
        std::string payload;   // token text / note
    };
    virtual bool pump(Event &out) = 0;
};

// Registry: exactly one bound kernel at a time (the dashboard shows
// which backend is live — honesty, and lets users swap host/board).
bool bind_kernel(IKernel *k);
IKernel *bound_kernel();
const char *kernel_backend_name();

// ---------------------------------------------------- audio capture
enum class MicBoardClass : uint8_t {
    kNone = 0,       // no mic fitted: orb text-only (types via UI)
    kI2sInmp441,     // the common $3 I2S MEMS mic (majority DIY)
    kI2sSph0645,     // Adafruit/SEEED class
    kM5Builtin,      // M5Stack-class integrated
    kExternalUac,    // USB microphone class (S3/USB host boards)
};

const char *mic_class_name(MicBoardClass c);
void mic_class_override_for_test(MicBoardClass c);
MicBoardClass mic_class();

// PTT-capture session contract (device lane implements the DMA; the
// orb drives begin/end; samples land in 16 kHz mono s16 frames for
// the transcription path — whisper-class onboard or companion).
struct AudioFrame {
    const int16_t *samples = nullptr;
    std::size_t count = 0;      // mono samples
};
using AudioSink = std::function<void(const AudioFrame &)>;
bool ptt_audio_begin(AudioSink sink);   // false = no mic (honest)
bool ptt_audio_end();                    // finalize, flush remains
bool ptt_audio_active();
const char *ptt_last_error();            // verbatim failure reason

// --------------------------------------------------- orb renderer
// LVGL-side contract (compiled only where lvgl is; declaration here,
// definition in the device/sim UI lane). Floating, draggable, all-
// screens overlay on lv_layer_top().
namespace orb_ui {

enum class Skin : uint8_t { kDark = 0, kLight };

struct Layout {
    int16_t x_pct = 82;     // default anchor (right-low quadrant)
    int16_t y_pct = 78;
    int16_t diameter_px = 44;
};

// Lifecycle the module calls on every screen change (cheap: orb sits
// on lv_layer_top(), so usually a no-op re-affirm).
void orb_ensure_visible(const Layout &l);
void orb_hide();
// Render current OrbState + progress (spin arc / fill ring).
void orb_render(class OrbStateView state_view);
// Hit-region query for input routing (does a tap intersect the orb?).
bool orb_hit_test(int x, int y, const Layout &l);

}  // namespace orb_ui

}  // namespace aibrain
