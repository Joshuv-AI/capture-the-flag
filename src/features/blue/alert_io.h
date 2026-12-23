#pragma once

#include <cstddef>
#include <cstdint>

// Blue alert outputs — hardware backing per Joshua's reference
// update (Dec 23, 2026, ~1:50 PM ET): the CYD board HAS an RGB LED,
// a light sensor, and amplified speaker output. Blue alert surfaces
// use them:
//   - speaker: Watchlist-hit tone, Attack-Against-You alert tone,
//     Sentry hit tone, Outage tone, Locate beeps.
//   - RGB LED: alert-state color/blink (this file's pattern table).
//   - light sensor: ambient dimming for Blue screens (curve below).
// GPIO budget note: the board's spare connector GPIOs are only
// 22/27/35 (35 input-only) and touch owns 25/32/33/39/36 — this
// layer claims NO GPIO: the LED, speaker, and light sensor are
// onboard peripherals driven by the platform HAL.
//
// This file is the decision layer (pure, host-tested). Actual pin /
// I2S / ADC driving is the platform lane's HAL; it binds real
// outputs through blue_alert_bind(). Until bound, emits are no-ops
// and nothing in Blue blocks on hardware.

enum BlueAlertLevel : uint8_t {
    ALERT_NONE = 0,
    ALERT_INFO,      // locate active, sentry scanning
    ALERT_NOTICE,    // follower flag, wrong-hour, new persistent
    ALERT_URGENT,    // watchlist hit, attack detected
    ALERT_CRITICAL,  // confirmed outage event
};

enum BlueToneKind : uint8_t {
    TONE_WATCHLIST_HIT = 0,
    TONE_ATTACK,
    TONE_SENTRY_HIT,
    TONE_OUTAGE,
    TONE_LOCATE_BEEP,
};

struct LedPattern {  // legacy alert_io table type (the LED service pattern enum is LedPatternKind)
    uint8_t r, g, b;
    uint16_t period_ms;  // 0 = steady
    uint8_t duty_pct;    // on-time within the period
};
LedPattern blue_led_pattern(uint8_t level);

struct ToneNote {
    uint16_t freq_hz;
    uint16_t dur_ms;
};
// Fills up to cap notes; returns the count. Locate beeps are a
// single note whose repetition interval is locate_beep_interval_ms()
// (locate.h) — the speaker layer only plays what it is given.
std::size_t blue_tone_sequence(uint8_t kind, ToneNote *out, std::size_t cap);

// Ambient dimming curve (light sensor, lux -> backlight %):
// <= 5 lux -> 35% · <= 50 -> 55% · <= 200 -> 75% · above -> 100%.
// Konan defaults; a dark room never gets a full-bright alert screen.
uint8_t blue_backlight_pct(float lux);

// Output sink bound by the platform HAL. Any pointer may be null.
struct BlueAlertSink {
    void (*led)(uint8_t r, uint8_t g, uint8_t b);
    void (*tone)(uint16_t freq_hz, uint16_t dur_ms);
    void (*backlight)(uint8_t pct);
};
void blue_alert_bind(const BlueAlertSink *sink);

// Level state + blink engine, driven by blue_module's 1 s poll (and
// directly by tests). set_level re-emits the LED state immediately;
// tick() applies blink phase and re-applies ambient dimming when the
// lux reading changes by more than 10%.
void blue_alert_set_level(uint8_t level);
uint8_t blue_alert_level();
void blue_alert_play(uint8_t tone_kind);
void blue_alert_tick(uint32_t now_ms, float lux);
