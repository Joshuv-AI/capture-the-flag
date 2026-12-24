// Lane 7 host tests (Dec 24, 2026): M246 subset JS engine, M181 media
// playback logic, M557 on-feed rendering half.
// Build & run:
//   g++ -std=c++17 -g -O1 -fsanitize=address,undefined -Isrc -Isrc/features
//       -Itests/host/sim tests/host/lane7_logic.cpp
//       src/features/tools/tools_js.cpp src/features/tools/tools_media.cpp
//       src/features/tools/tools_scripts.cpp src/features/tools/tools_emulator.cpp src/features/tools/tools_storage.cpp
//       src/features/tools/ctf_crypto.cpp src/features/blue/observe.cpp
//       src/core/feed_format.cpp src/core/baseline.cpp
//       src/features/scan/fingerprints.cpp src/features/scan/subghz_bands.cpp
//       -o /tmp/lane7_logic && /tmp/lane7_logic
#include <cstdio>
#include <cstring>
#include <string>

#include "blue/observe.h"
#include "tools/tools_js.h"
#include "tools/tools_media.h"
#include "tools/tools_emulator.h"

static int failures = 0;
static void expect(bool cond, const char *what) {
    if (!cond) { std::printf("FAIL: %s\n", what); ++failures; }
    else std::printf("ok: %s\n", what);
}

int main() {
    using namespace ctf;
    // ---------- M246 subset JS ----------
    std::string out, err;
    expect(js_subset_run("var x = 2 + 3 * 4; print(x);", out, err) == ScriptRunStatus::kOk && out == "14\n", "js: precedence 2+3*4=14");
    expect(js_subset_run("let s = 'a' + \"b\"; s += 'c'; print(s);", out, err) == ScriptRunStatus::kOk && out == "abc\n", "js: string concat + compound assign");
    expect(js_subset_run("const a = 10; var b = a % 3; print(b - 1);", out, err) == ScriptRunStatus::kOk && out == "0\n", "js: modulo + var read");
    expect(js_subset_run("// comment\nprint(String(42)); /* block */ print(Number('7') + 1);", out, err) == ScriptRunStatus::kOk && out == "42\n8\n", "js: comments + String/Number");
    expect(js_subset_run("print(nope);", out, err) == ScriptRunStatus::kEngineError && err.find("undefined") != std::string::npos, "js: undefined variable is an honest error");
    expect(js_subset_run("while (1) {}", out, err) == ScriptRunStatus::kEngineError, "js: unsupported syntax errors, never silently passes");
    expect(js_subset_run("print(1 / 0);", out, err) == ScriptRunStatus::kEngineError, "js: division by zero errors");
    SubsetJsEngine eng;
    expect(eng.run("print('hi');", out) == ScriptRunStatus::kOk && out == "hi\n", "js: ScriptEngine seam runs");
    expect(std::string(eng.name()).find("subset") != std::string::npos, "js: engine name is honest about scope");

    // ---------- M181 media playback ----------
    expect(media_kind_for_path("/music/Song.MP3") == MediaKind::kAudio, "media: mp3 is audio (case-insensitive)");
    expect(media_kind_for_path("/img/a.png") == MediaKind::kImage, "media: png is image");
    expect(media_kind_for_path("/v/a.mp4") == MediaKind::kVideo, "media: mp4 classified video");
    expect(std::string(media_decoder_note(MediaKind::kVideo)).find("not playable") != std::string::npos, "media: video honestly not playable");
    MediaPlayer p;
    expect(p.load({"/a.mp3", "/b.txt", "/c.wav", "/d.bin", "/e.jpg"}) == 3, "media: queue keeps audio+image only");
    expect(p.now_playing_line().find("/a.mp3") != std::string::npos, "media: first track selected");
    p.play(); p.duration_ms = 1000;
    expect(p.tick(400) == false && p.position_ms == 400, "media: tick advances position");
    expect(p.tick(700) == true && p.index == 1 && p.position_ms == 0, "media: track end auto-advances");
    expect(p.next() && p.index == 2, "media: next");
    expect(!p.next(), "media: next at queue end refuses");
    expect(p.prev() && p.index == 1, "media: prev");
    p.pause(); expect(p.tick(5000) == false, "media: paused tick does nothing");

    // ---------- M557 on-feed rendering ----------
    char row[128];
    tdongle_feed_row(row, sizeof(row), 5, 0, 13 * 3600 + 42 * 60);
    expect(std::strstr(row, "T-Dongle S3\n") == row, "tdongle feed: name line");
    expect(std::strstr(row, "1:42 PM") != nullptr, "tdongle feed: 12h time");
    expect(std::strstr(row, "DETECT") != nullptr && std::strstr(row, "ALERT") != nullptr, "tdongle feed: detect row carries ALERT badge");
    tdongle_feed_row(row, sizeof(row), 5, 60000, 0);
    expect(std::strstr(row, "IDLE") != nullptr && std::strstr(row, "KNOWN") != nullptr, "tdongle feed: idle row carries KNOWN badge");
    expect(std::strstr(row, "12:00 AM") != nullptr, "tdongle feed: midnight formats 12h");


    // ---------- M366 cartridge load layer ----------
    {
        std::vector<uint8_t> rom(0x8000, 0);
        // Nintendo logo at 0x0104 (published cartridge-header sequence).
        static const uint8_t kLogo[48] = {
            0xCE,0xED,0x66,0x66,0xCC,0x0D,0x00,0x0B,0x03,0x73,0x00,0x83,
            0x00,0x0C,0x00,0x0D,0x00,0x08,0x11,0x1F,0x88,0x89,0x00,0x0E,
            0xDC,0xCC,0x6E,0xE6,0xDD,0xDD,0xD9,0x99,0xBB,0xBB,0x67,0x63,
            0x6E,0x0E,0xEC,0xCC,0xDD,0xDC,0x99,0x9F,0xBB,0xB9,0x33,0x3E};
        std::memcpy(&rom[0x0104], kLogo, 48);
        std::memcpy(&rom[0x0134], "LANE7TEST", 9);
        rom[0x0147] = 0x03;  // MBC1 + RAM + battery
        rom[0x0148] = 0x01;  // 64 KiB ROM
        rom[0x0149] = 0x03;  // 32 KiB RAM
        uint8_t chk = 0;
        for (int a = 0x0134; a <= 0x014C; ++a) chk = chk - rom[a] - 0x19;
        rom[0x014D] = chk;
        GbCartInfo info;
        expect(gb_cart_parse(rom.data(), rom.size(), info), "gb: valid cart parses");
        expect(info.title == "LANE7TEST" && info.mbc == "MBC1" && info.has_ram && info.has_battery, "gb: header fields decoded");
        expect(info.rom_bytes == 65536 && info.ram_bytes == 32768, "gb: ROM/RAM sizes decoded");
        rom[0x014D] ^= 0xFF;
        expect(!gb_cart_parse(rom.data(), rom.size(), info), "gb: bad header checksum rejected");
        rom[0x014D] ^= 0xFF; rom[0x0104] = 0x00;
        expect(!gb_cart_parse(rom.data(), rom.size(), info), "gb: bad logo rejected");
        expect(!gb_cart_parse(rom.data(), 0x100, info), "gb: truncated image rejected");
    }

    std::printf(failures ? "LANE7: FAIL (%d)\n" : "LANE7: ALL OK\n", failures);
    return failures ? 1 : 0;
}
