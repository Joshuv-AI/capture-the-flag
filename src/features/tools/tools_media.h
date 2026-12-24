#pragma once

// M181 media playback — Lane 7 completion (Dec 24, 2026).
//
// The M181 data layer (tools_files.cpp) shipped listings; its inherited
// requirement "media view/playback hooks" was recorded not built.
// This file is the playback half as pure, host-tested logic:
// classification of a listing entry into a playable kind, and the
// player state machine (queue / play / pause / next / prev / position)
// the Files screen drives. The actual decoders are bench/board-owed
// and named per kind, never faked:
//   - audio (mp3/wav): I2S DAC path — M335 header logic exists in
//     tools_residual.cpp; sample output is bench-owed.
//   - image (bmp/jpg/png): LVGL image decode on the Files screen.
//   - video: NOT playable on this class of hardware — the player
//     reports that plainly instead of pretending.

#include <cstdint>
#include <string>
#include <vector>

namespace ctf {

enum class MediaKind : uint8_t { kNone, kAudio, kImage, kVideo, kText };

MediaKind media_kind_for_path(const std::string &path);
// Decoder surface a kind needs, in plain words ("" = none/playable logic-only).
const char *media_decoder_note(MediaKind kind);

struct MediaPlayer {
    std::vector<std::string> queue;   // playable paths, listing order
    int index = -1;                   // -1 = nothing selected
    bool playing = false;
    uint32_t position_ms = 0;
    uint32_t duration_ms = 0;         // 0 = unknown (streams, images)

    // Build the queue from listing paths, keeping only playable kinds
    // (audio/image). Returns the queue size.
    std::size_t load(const std::vector<std::string> &paths);
    bool select(int i);
    bool next();
    bool prev();
    void play() { playing = index >= 0; }
    void pause() { playing = false; }
    void stop() { playing = false; position_ms = 0; }
    // Advance playback; returns true when the track ended (and the
    // player auto-advanced or stopped at the queue end).
    bool tick(uint32_t elapsed_ms);
    std::string now_playing_line() const;
};

} // namespace ctf
