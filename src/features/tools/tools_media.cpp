// M181 media playback logic — see tools_media.h. Original code.
#include "tools_media.h"

#include <cctype>

namespace ctf {
namespace {
std::string ext_of(const std::string &path) {
    std::size_t dot = path.find_last_of('.');
    if (dot == std::string::npos) return "";
    std::string e = path.substr(dot + 1);
    for (char &c : e) c = static_cast<char>(std::tolower((unsigned char)c));
    return e;
}
bool in(const std::string &e, std::initializer_list<const char *> set) {
    for (const char *s : set) if (e == s) return true;
    return false;
}
} // namespace

MediaKind media_kind_for_path(const std::string &path) {
    const std::string e = ext_of(path);
    if (in(e, {"mp3", "wav", "ogg", "flac", "m4a"})) return MediaKind::kAudio;
    if (in(e, {"bmp", "jpg", "jpeg", "png", "gif"})) return MediaKind::kImage;
    if (in(e, {"mp4", "avi", "mkv", "mov"})) return MediaKind::kVideo;
    if (in(e, {"txt", "md", "csv", "json", "log"})) return MediaKind::kText;
    return MediaKind::kNone;
}

const char *media_decoder_note(MediaKind kind) {
    switch (kind) {
        case MediaKind::kAudio: return "I2S DAC decode (bench-owed)";
        case MediaKind::kImage: return "on-screen image decode";
        case MediaKind::kVideo: return "not playable on this hardware";
        case MediaKind::kText: return "text viewer";
        default: return "not a media file";
    }
}

std::size_t MediaPlayer::load(const std::vector<std::string> &paths) {
    queue.clear();
    for (const auto &p : paths) {
        MediaKind k = media_kind_for_path(p);
        if (k == MediaKind::kAudio || k == MediaKind::kImage) queue.push_back(p);
    }
    index = queue.empty() ? -1 : 0;
    playing = false; position_ms = 0; duration_ms = 0;
    return queue.size();
}

bool MediaPlayer::select(int i) {
    if (i < 0 || i >= static_cast<int>(queue.size())) return false;
    index = i; position_ms = 0; return true;
}
bool MediaPlayer::next() {
    if (index + 1 >= static_cast<int>(queue.size())) return false;
    ++index; position_ms = 0; return true;
}
bool MediaPlayer::prev() {
    if (index <= 0) return false;
    --index; position_ms = 0; return true;
}
bool MediaPlayer::tick(uint32_t elapsed_ms) {
    if (!playing || index < 0) return false;
    position_ms += elapsed_ms;
    if (duration_ms > 0 && position_ms >= duration_ms) {
        position_ms = 0;
        if (!next()) { playing = false; }
        return true;
    }
    return false;
}
std::string MediaPlayer::now_playing_line() const {
    if (index < 0) return "Media: nothing queued";
    const std::string &p = queue[static_cast<std::size_t>(index)];
    return std::string(playing ? "Playing: " : "Paused: ") + p + " (" +
           media_decoder_note(media_kind_for_path(p)) + ")";
}

} // namespace ctf
