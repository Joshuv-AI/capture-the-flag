#pragma once

#include <cstddef>
#include <cstdint>

// CSI Room Sense (M15) — Blue original per docs/CURATED-FEATURES.md
// Blue #2; no upstream winner. Presence/motion ONLY — vitals and pose
// claims are cut by design (M77) and no API here can produce them.
//
// Spec: FT-50 with the Lane 6 DECIDED block (gap #15): the motion
// level is a disturbance index 0-100 — normalized CSI amplitude
// variance over a rolling 1 s window, scaled against the room's
// calibration (a 30 s empty-room calibration on first enable per room
// sets the noise floor). STILL < 10, WALKING 10-45, ACTIVE > 45. A
// state change requires the new band to hold for 5 s (hysteresis)
// before the display switches. Room binding: the AP the device is
// associated with; the room is the user-named place for that AP.

constexpr uint8_t kCsiStillMax = 10;
constexpr uint8_t kCsiWalkingMax = 45;
constexpr uint32_t kCsiHysteresisMs = 5000;
constexpr uint32_t kCsiCalibrationMs = 30000;

enum CsiBand : uint8_t { CSI_STILL = 0, CSI_WALKING, CSI_ACTIVE };

uint8_t csi_band_for_index(uint8_t index);
uint8_t csi_index(float variance, float noise_floor, float span);

void csi_reset();
void csi_bind_room(const char *room, const char *ap_bssid);
// Calibration: feed empty-room variance samples for 30 s; the floor
// is the mean. csi_calibrated() gates the display (uncalibrated
// rooms show "calibrating", never a guessed band).
void csi_calibration_feed(float variance, uint32_t now_ms);
bool csi_calibrated();
float csi_noise_floor();

// Live feed: raw variance samples; the engine keeps the rolling 1 s
// window and applies band hysteresis.
void csi_feed(float variance, uint32_t now_ms);
uint8_t csi_current_band();
uint8_t csi_current_index();
uint32_t csi_presence_since_ms();  // 0 when no presence (STILL)
const char *csi_band_name(uint8_t band);

void csi_summary(char *buf, std::size_t n);
