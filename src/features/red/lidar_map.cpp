#include "features/red/lidar_map.h"

#include <cstdio>

// CRC-8 table merged from the pooled MIT source (Stevee87 /
// sudo_solder, Tactical-Radar-System-ESP32-P4 transmitter sketch) —
// the LD19 datasheet table, reproduced under MIT with attribution in
// docs/PROVENANCE.md.
static const uint8_t kCrcTable[256] = {
    0x00, 0x4d, 0x9a, 0xd7, 0x79, 0x34, 0xe3, 0xae, 0xf2, 0xbf, 0x68, 0x25, 0x8b, 0xc6, 0x11, 0x5c,
    0xa9, 0xe4, 0x33, 0x7e, 0xd0, 0x9d, 0x4a, 0x07, 0x5b, 0x16, 0xc1, 0x8c, 0x22, 0x6f, 0xb8, 0xf5,
    0x1f, 0x52, 0x85, 0xc8, 0x66, 0x2b, 0xfc, 0xb1, 0xed, 0xa0, 0x77, 0x3a, 0x94, 0xd9, 0x0e, 0x43,
    0xb6, 0xfb, 0x2c, 0x61, 0xcf, 0x82, 0x55, 0x18, 0x44, 0x09, 0xde, 0x93, 0x3d, 0x70, 0xa7, 0xea,
    0x3e, 0x73, 0xa4, 0xe9, 0x47, 0x0a, 0xdd, 0x90, 0xcc, 0x81, 0x56, 0x1b, 0xb5, 0xf8, 0x2f, 0x62,
    0x97, 0xda, 0x0d, 0x40, 0xee, 0xa3, 0x74, 0x39, 0x65, 0x28, 0xff, 0xb2, 0x1c, 0x51, 0x86, 0xcb,
    0x21, 0x6c, 0xbb, 0xf6, 0x58, 0x15, 0xc2, 0x8f, 0xd3, 0x9e, 0x49, 0x04, 0xaa, 0xe7, 0x30, 0x7d,
    0x88, 0xc5, 0x12, 0x5f, 0xf1, 0xbc, 0x6b, 0x26, 0x7a, 0x37, 0xe0, 0xad, 0x03, 0x4e, 0x99, 0xd4,
    0x7c, 0x31, 0xe6, 0xab, 0x05, 0x48, 0x9f, 0xd2, 0x8e, 0xc3, 0x14, 0x59, 0xf7, 0xba, 0x6d, 0x20,
    0xd5, 0x98, 0x4f, 0x02, 0xac, 0xe1, 0x36, 0x7b, 0x27, 0x6a, 0xbd, 0xf0, 0x5e, 0x13, 0xc4, 0x89,
    0x63, 0x2e, 0xf9, 0xb4, 0x1a, 0x57, 0x80, 0xcd, 0x91, 0xdc, 0x0b, 0x46, 0xe8, 0xa5, 0x72, 0x3f,
    0xca, 0x87, 0x50, 0x1d, 0xb3, 0xfe, 0x29, 0x64, 0x38, 0x75, 0xa2, 0xef, 0x41, 0x0c, 0xdb, 0x96,
    0x42, 0x0f, 0xd8, 0x95, 0x3b, 0x76, 0xa1, 0xec, 0xb0, 0xfd, 0x2a, 0x67, 0xc9, 0x84, 0x53, 0x1e,
    0xeb, 0xa6, 0x71, 0x3c, 0x92, 0xdf, 0x08, 0x45, 0x19, 0x54, 0x83, 0xce, 0x60, 0x2d, 0xfa, 0xb7,
    0x5d, 0x10, 0xc7, 0x8a, 0x24, 0x69, 0xbe, 0xf3, 0xaf, 0xe2, 0x35, 0x78, 0xd6, 0x9b, 0x4c, 0x01,
    0xf4, 0xb9, 0x6e, 0x23, 0x8d, 0xc0, 0x17, 0x5a, 0x06, 0x4b, 0x9c, 0xd1, 0x7f, 0x32, 0xe5, 0xa8};

namespace {
uint8_t g_frame[kLd19FrameLen];
std::size_t g_pos = 0;
bool g_header_found = false;
uint32_t g_ok = 0, g_crc_bad = 0, g_bytes = 0;
uint16_t g_bins[360] = {};
uint8_t g_bin_int[360] = {};
bool g_bin_set[360] = {};
int32_t g_offset = 0;
uint8_t g_zoom = 1;  // 4 m default
bool g_present = false;

uint8_t crc8(const uint8_t *data, std::size_t len) {
    uint8_t crc = 0;
    for (std::size_t i = 0; i < len; ++i) crc = kCrcTable[(crc ^ data[i]) & 0xFF];
    return crc;
}
uint16_t le16(const uint8_t *p) { return static_cast<uint16_t>(p[0] | (p[1] << 8)); }

void parse_frame() {
    if (crc8(g_frame, kLd19FrameLen - 1) != g_frame[kLd19FrameLen - 1]) {
        ++g_crc_bad;
        return;
    }
    ++g_ok;
    const float start = (le16(&g_frame[4]) % 36000) / 100.0f;
    const float end = (le16(&g_frame[42]) % 36000) / 100.0f;
    float diff = end - start;
    if (diff < 0) diff += 360.0f;
    const float step = diff / (kLd19PointsPerPack - 1);
    for (int i = 0; i < kLd19PointsPerPack; ++i) {
        const uint8_t *p = &g_frame[6 + i * 3];
        const uint16_t dist = le16(p);
        if (dist == 0) continue;  // upstream drops no-return points
        float angle = start + step * i;
        if (angle >= 360.0f) angle -= 360.0f;
        int32_t cdeg = static_cast<int32_t>(angle * 100.0f) + g_offset;
        cdeg %= 36000;
        if (cdeg < 0) cdeg += 36000;
        const uint16_t bin = static_cast<uint16_t>(cdeg / 100);
        g_bins[bin] = dist;
        g_bin_int[bin] = p[2];
        g_bin_set[bin] = true;
    }
}
}  // namespace

uint8_t lidar_crc8(const uint8_t *data, std::size_t len) { return crc8(data, len); }

void lidar_reset() {
    g_pos = 0;
    g_header_found = false;
    g_ok = g_crc_bad = g_bytes = 0;
    for (int i = 0; i < 360; ++i) {
        g_bins[i] = 0;
        g_bin_int[i] = 0;
        g_bin_set[i] = false;
    }
}

std::size_t lidar_feed(const uint8_t *bytes, std::size_t n) {
    std::size_t decoded = 0;
    for (std::size_t i = 0; i < n; ++i) {
        const uint8_t b = bytes[i];
        ++g_bytes;
        if (!g_header_found) {
            if (g_pos == 0 && b == kLd19Header) {
                g_frame[0] = b;
                g_pos = 1;
            } else if (g_pos == 1) {
                if (b == kLd19Verlen) {
                    g_frame[1] = b;
                    g_pos = 2;
                    g_header_found = true;
                } else {
                    g_pos = 0;
                }
            }
        } else {
            g_frame[g_pos++] = b;
            if (g_pos >= kLd19FrameLen) {
                const uint32_t before = g_ok;
                parse_frame();
                if (g_ok > before) ++decoded;
                g_header_found = false;
                g_pos = 0;
            }
        }
    }
    return decoded;
}

void lidar_stats(uint32_t &frames_ok, uint32_t &crc_bad, uint32_t &bytes_seen) {
    frames_ok = g_ok;
    crc_bad = g_crc_bad;
    bytes_seen = g_bytes;
}

void lidar_set_angle_offset(int32_t offset_cdeg) { g_offset = offset_cdeg; }

bool lidar_bin(uint16_t angle_deg, uint16_t &dist_mm, uint8_t &intensity) {
    if (angle_deg >= 360 || !g_bin_set[angle_deg]) return false;
    dist_mm = g_bins[angle_deg];
    intensity = g_bin_int[angle_deg];
    return true;
}

std::size_t lidar_populated_bins() {
    std::size_t n = 0;
    for (bool s : g_bin_set)
        if (s) ++n;
    return n;
}

uint16_t lidar_nearest_mm() {
    uint16_t best = 0;
    for (int i = 0; i < 360; ++i)
        if (g_bin_set[i] && (best == 0 || g_bins[i] < best)) best = g_bins[i];
    return best;
}

uint8_t lidar_zoom_step() { return g_zoom; }
void lidar_zoom_in() { if (g_zoom > 0) --g_zoom; }
void lidar_zoom_out() { if (g_zoom < 3) ++g_zoom; }
uint16_t lidar_zoom_range_mm() {
    static const uint16_t kRanges[4] = {2000, 4000, 8000, 16000};
    return kRanges[g_zoom];
}

void lidar_sonar(uint16_t nearest_mm, uint16_t &freq_hz, uint16_t &interval_ms) {
    if (nearest_mm == 0 || nearest_mm > 8000) {
        freq_hz = 0;
        interval_ms = 0;
        return;
    }
    // Upstream mapping: 600 Hz far -> 1600 Hz near; 1200 ms -> 60 ms.
    const float t = 1.0f - (nearest_mm / 8000.0f);
    freq_hz = static_cast<uint16_t>(600.0f + 1000.0f * t);
    interval_ms = static_cast<uint16_t>(1200.0f - 1140.0f * t);
}

bool lidar_sensor_present() { return g_present; }
void lidar_set_sensor_present(bool present) { g_present = present; }

void lidar_summary(char *buf, std::size_t n) {
    std::snprintf(buf, n, "M628: %u bins, nearest %u mm, %u frames ok / %u CRC bad",
                  static_cast<unsigned>(lidar_populated_bins()),
                  static_cast<unsigned>(lidar_nearest_mm()), static_cast<unsigned>(g_ok),
                  static_cast<unsigned>(g_crc_bad));
}
