// AI Brain platform: kernel registry + audio PTT contract + orb
// geometry (host-testable parts). Konan lane, Dec 24, 2026.
#include "features/aibrain_platform.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace aibrain {

// -------------------------------------------------------- kernel ABI
namespace {
IKernel *g_kernel = nullptr;
MicBoardClass g_mic = MicBoardClass::kNone;
MicBoardClass g_mic_override = MicBoardClass::kNone;
bool g_mic_override_set = false;
char g_ptt_err[96] = "no session";
bool g_ptt_active = false;
}  // namespace

bool bind_kernel(IKernel *k) {
    if (k == nullptr) return false;
    g_kernel = k;   // rebind allowed (host<->board swap mid-session)
    return true;
}
IKernel *bound_kernel() { return g_kernel; }
const char *kernel_backend_name() {
    return g_kernel ? g_kernel->desc().backend_name : "none bound";
}

// ---------------------------------------------------- audio capture
const char *mic_class_name(MicBoardClass c) {
    switch (c) {
        case MicBoardClass::kI2sInmp441: return "INMP441 (I2S MEMS)";
        case MicBoardClass::kI2sSph0645: return "SPH0645 (I2S MEMS)";
        case MicBoardClass::kM5Builtin: return "built-in (M5 class)";
        case MicBoardClass::kExternalUac: return "USB audio";
        case MicBoardClass::kNone: return "no microphone fitted";
    }
    return "?";
}
void mic_class_override_for_test(MicBoardClass c) {
    g_mic_override = c;
    g_mic_override_set = true;
}
MicBoardClass mic_class() {
    return g_mic_override_set ? g_mic_override : g_mic;
}
void mic_class_commit(MicBoardClass c) { g_mic = c; }  // device lane

bool ptt_audio_begin(AudioSink sink) {
    if (mic_class() == MicBoardClass::kNone) {
        std::snprintf(g_ptt_err, sizeof(g_ptt_err),
                      "no microphone fitted - voice path unavailable");
        return false;
    }
    if (sink == nullptr) {
        std::snprintf(g_ptt_err, sizeof(g_ptt_err), "no sink bound");
        return false;
    }
    g_ptt_active = true;
    std::snprintf(g_ptt_err, sizeof(g_ptt_err), "session open");
    return true;
}
bool ptt_audio_end() {
    if (!g_ptt_active) {
        std::snprintf(g_ptt_err, sizeof(g_ptt_err), "no active session");
        return false;
    }
    g_ptt_active = false;
    return true;
}
bool ptt_audio_active() { return g_ptt_active; }
const char *ptt_last_error() { return g_ptt_err; }

// --------------------------------------------------- orb geometry
namespace orb_ui {

bool orb_hit_test(int x, int y, const Layout &l) {
    // Circle test in pixel space; center derived from percent anchor.
    // (Screen dims arrive via the device lane; this core-form takes
    // pixels directly against a centered-radius model.)
    const int r = l.diameter_px / 2 + 8;  // touch forgiveness ring
    // Anchor conversion done by caller passing absolute center via
    // the layout_pct math; here we take the ANCHORED percentages as
    // x/y in a 0..100 virtual space against 240x320-class portrait:
    const int cx = l.x_pct * 240 / 100;
    const int cy = l.y_pct * 320 / 100;
    const int dx = x - cx, dy = y - cy;
    return dx * dx + dy * dy <= r * r;
}

}  // namespace orb_ui

}  // namespace aibrain
