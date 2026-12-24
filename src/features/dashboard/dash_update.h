#pragma once

// Update candidate evaluation (requirement 7): a candidate is offered
// only when it is strictly newer than what is installed AND its image
// passes Ed25519 verification over the image's SHA-256 (the signed /
// verified-write principles — an unverified image is counted, named
// as rejected in the UI, and never offered or flashed).

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "features/dashboard/dash_logic.h"

namespace ctf {
namespace dash {

struct RawCandidate {
    std::string kind;      // "firmware" | "definitions"
    std::string version;
    std::string notes;           // 128-char one-line summary (manifest)
    std::string release_notes;   // multi-line notes (manifest, DC-4/G7)
    const uint8_t *image = nullptr;
    std::size_t image_size = 0;
    uint8_t signature[64] = {};
    bool has_signature = false;
};

// DC-4 (G7): release notes carried in the signed manifest are capped
// at 4 KB of plain text. A manifest whose notes exceed the cap is
// REJECTED at candidate intake (manifest parse) — never truncated
// silently, never partially shown.
constexpr std::size_t kReleaseNotesMaxBytes = 4096;
bool dash_manifest_notes_acceptable(const std::string &release_notes);

// ---- last-applied record (DC-4 / G7) -----------------------------------
// Persisted in the dashboard state store as JSON (the representation
// below); the dashboard update panel shows it as "Last updated" and
// the device About & Board surface carries the firmware version plus
// a pointer to the dashboard for the notes.
struct LastApplied {
    bool present = false;
    std::string kind;           // "firmware" | "definitions"
    std::string version;
    std::string notes;          // the applied candidate's release notes
    uint32_t applied_at = 0;    // device clock (unix seconds) at apply
    bool clock_synced = false;  // honest clock state at apply time (G5)
};
void dash_record_applied(const std::string &kind, const std::string &version,
                         const std::string &notes, uint32_t applied_at,
                         bool clock_synced);
bool dash_last_applied(LastApplied &out);
void dash_clear_last_applied();
std::string dash_last_applied_json();               // state-store form
bool dash_last_applied_from_json(const std::string &json);  // reload path
// One line for the on-device About & Board surface: last-applied
// firmware version + pointer to the dashboard for its notes (the
// 240x320 screen does not render 4 KB of notes and never pretends to).
std::string dash_about_update_line();
// Apply-time clock seam (device glue binds the real clock + sync
// state; the default is the host/device std::time, unsynced=false
// unless glue says the clock was synced).
using DashClockFn = uint32_t (*)();
void dash_set_apply_clock(DashClockFn fn, bool clock_synced);
uint32_t dash_apply_now();
bool dash_apply_clock_synced();

// Verifies sig over SHA-256(image) under the pack/firmware public key.
bool dash_verify_image(const uint8_t *image, std::size_t n,
                       const uint8_t signature[64],
                       const uint8_t pubkey[32]);

// installed: map of kind -> installed version. Candidates that are
// not newer, or fail verification, land in unverified_count only when
// they were newer but unverifiable (older candidates are just noise).
UpdateStatus dash_evaluate_updates(
    const std::vector<std::pair<std::string, std::string>> &installed,
    const std::vector<RawCandidate> &candidates,
    const uint8_t pubkey[32]);

} // namespace dash
} // namespace ctf
