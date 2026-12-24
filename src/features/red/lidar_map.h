#pragma once

#include <cstddef>
#include <cstdint>

// M628 — LiDAR point-cloud mapper (handheld). Adopted from the
// @sudo_solder handheld LiDAR build (Stevee87, MIT — sources/
// Tactical-Radar-System-ESP32-P4-elcrow-Display): the LD19 UART frame
// parser (header 0x54, verlen 0x2C, 47-byte frame, 12 points/packet,
// CRC-8 table) is merged from that source; the accumulated point-cloud
// model, 2/4/8/16 m zoom steps and the proximity-sonar mapping are its
// display model, re-expressed for board #1 (CYD, no PSRAM — the cloud
// is one 1-degree-binned rotation, not the P4's raw accumulation).
// SLAM mode is upstream-experimental (reboot issue noted by its
// author) and is NOT part of this row's first milestone.
//
// Adapter-gated: the LiDAR sensor is an add-on on a free UART at
// 230400 baud on a 5 V rail. Absent sensor -> the tile stays visible
// with its sub-features grayed out ("needs a LiDAR sensor").

constexpr uint8_t kLd19Header = 0x54;
constexpr uint8_t kLd19Verlen = 0x2C;
constexpr std::size_t kLd19FrameLen = 47;
constexpr int kLd19PointsPerPack = 12;

struct LidarPoint {
    uint16_t angle_cdeg = 0;  // 0..35999 (0.01 degree units)
    uint16_t dist_mm = 0;
    uint8_t intensity = 0;
};

void lidar_reset();
uint8_t lidar_crc8(const uint8_t *data, std::size_t len);  // LD19 frame CRC-8
// Stream parser: feed UART bytes in any chunking; returns the number
// of complete, CRC-valid frames decoded by this call.
std::size_t lidar_feed(const uint8_t *bytes, std::size_t n);
void lidar_stats(uint32_t &frames_ok, uint32_t &crc_bad, uint32_t &bytes_seen);

// Point cloud: latest full rotation, binned to 1-degree cells.
// angle_offset_cdeg is the bench calibration (mounting orientation).
void lidar_set_angle_offset(int32_t offset_cdeg);
bool lidar_bin(uint16_t angle_deg, uint16_t &dist_mm, uint8_t &intensity);
std::size_t lidar_populated_bins();
uint16_t lidar_nearest_mm();  // 0 = nothing seen

// View model: zoom steps 2/4/8/16 m (upstream gesture model).
uint8_t lidar_zoom_step();            // index 0..3
void lidar_zoom_in();
void lidar_zoom_out();
uint16_t lidar_zoom_range_mm();       // 2000/4000/8000/16000

// Proximity sonar (upstream mapping): frequency rises and interval
// shrinks as the nearest target closes; 0 Hz = silent (no target).
void lidar_sonar(uint16_t nearest_mm, uint16_t &freq_hz, uint16_t &interval_ms);

bool lidar_sensor_present();
void lidar_set_sensor_present(bool present);
void lidar_summary(char *buf, std::size_t n);
