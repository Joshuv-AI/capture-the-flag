// Host tests for the Wi-Fi frame builders (M104 deauth, M125 beacon).
// Build & run:
//   g++ -std=c++17 -g -O1 -fsanitize=address,undefined \
//       -Isrc/features tests/host/wifi_frames_logic.cpp \
//       src/features/red/wifi_frames.cpp -o /tmp/wifi_frames_logic && /tmp/wifi_frames_logic
#include "red/wifi_frames.h"

#include <cstdio>
#include <cstring>

static int failures = 0;
static void expect(bool cond, const char *what) {
    if (!cond) { std::printf("FAIL: %s\n", what); ++failures; }
    else std::printf("ok: %s\n", what);
}

int main() {
    const uint8_t ap[6] = {0xAA, 0xBB, 0xCC, 0x11, 0x22, 0x33};

    // ---- Beacon frame (M125)
    auto b = build_beacon_frame("TestNet", ap, 6);
    expect(b.size() == 36 + 2 + 7 + 2 + 8 + 2 + 1, "beacon size = hdr+fixed+tags");
    expect(b[0] == 0x80 && b[1] == 0x00, "beacon frame-control subtype 8");
    expect(std::memcmp(&b[4], kBroadcastMac, 6) == 0, "beacon addr1 broadcast");
    expect(std::memcmp(&b[10], ap, 6) == 0, "beacon addr2 = BSSID");
    expect(std::memcmp(&b[16], ap, 6) == 0, "beacon addr3 = BSSID");
    expect(b[32] == 100 && b[33] == 0, "beacon interval 100 TU");
    expect(b[36] == 0 && b[37] == 7 && std::memcmp(&b[38], "TestNet", 7) == 0,
           "SSID tag carries the SSID");
    expect(b[b.size() - 3] == 3 && b[b.size() - 1] == 6, "DS tag carries channel");
    auto hidden = build_beacon_frame("", ap, 1);
    expect(hidden[37] == 0, "empty SSID = hidden-network beacon");
    auto longssid = build_beacon_frame(std::string(40, 'x'), ap, 1);
    expect(longssid[37] == 32, "SSID truncated to the 32-byte 802.11 max");

    // ---- Deauth frame (M104)
    const uint8_t sta[6] = {0x10, 0x20, 0x30, 0x40, 0x50, 0x60};
    auto d = build_deauth_frame(ap, sta);
    expect(d.size() == 26, "deauth frame is 26 bytes");
    expect(d[0] == 0xC0 && d[1] == 0x00, "deauth frame-control subtype 12");
    expect(std::memcmp(&d[4], sta, 6) == 0, "deauth addr1 = client");
    expect(std::memcmp(&d[10], ap, 6) == 0, "deauth addr2 = AP");
    expect(d[24] == 7 && d[25] == 0, "deauth reason code 7");
    auto db = build_deauth_frame(ap, kBroadcastMac);
    expect(std::memcmp(&db[4], kBroadcastMac, 6) == 0, "broadcast deauth addr1");

    // ---- SSID sources (M125 modes: pack / random / list tooling)
    const auto &pack = rickroll_ssid_pack();
    expect(pack.size() == 8, "rickroll pack has 8 SSIDs");
    expect(pack[0] == "Never Gonna Give You Up", "rickroll pack first entry");
    uint32_t rng = 12345;
    auto r1 = random_ssid(rng);
    expect(r1.size() >= 8 && r1.size() <= 16, "random SSID length 8..16");
    uint32_t rng2 = 12345;
    expect(random_ssid(rng2) == r1, "random SSID deterministic per seed");
    uint32_t rng3 = 999;
    expect(random_ssid(rng3) != r1, "different seed, different SSID");

    std::printf(failures ? "WIFI_FRAMES: FAIL (%d)\n" : "WIFI_FRAMES: ALL OK\n", failures);
    return failures ? 1 : 0;
}
