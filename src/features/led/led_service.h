#pragma once

#include <cstddef>
#include <cstdint>

// LED service — the board RGB LED's semantic colour language
// (docs/SPEC-LOCKED.md "RGB LED — semantic colour language", Joshua
// approved Dec 23, 2026). Konan original; see docs/PROVENANCE.md.
//
// THE RULE: features call this API by MEANING and never touch raw
// GPIO or raw RGB. The service owns colour (= category), pattern
// (= urgency), brightness (= proximity/confidence), priority between
// competing states, night auto-dim, and the single pin sink (bound
// through src/app/alert_bind.cpp, the same binding layer alert_io
// uses). GPIO17 is RESERVED for this LED and is never an adapter
// line; the pin->colour mapping is a bench-verified config table in
// the board header (BOARD_LED_*), not an assumption in this code —
// this layer works purely in colours, never in pins.
//
// This file is the decision layer (pure, host-tested, LVGL-free).
// Until a sink is bound, emits are no-ops and nothing blocks.

enum LedColour : uint8_t {
    LED_COLOUR_OFF = 0,
    LED_COLOUR_BLUE,    // Blue Team / defensive
    LED_COLOUR_RED,     // Red Team / danger
    LED_COLOUR_GREEN,   // all-clear
    LED_COLOUR_AMBER,   // caution / unknown
    LED_COLOUR_PURPLE,  // mesh / comms
    LED_COLOUR_WHITE,   // system
};

// Pattern = urgency. Colour-blind safe by design: the pattern alone
// carries the urgency, colour is never the only signal.
enum LedPatternKind : uint8_t {
    LED_PATTERN_STEADY = 0,     // state
    LED_PATTERN_BREATHE_SLOW,   // noticed, no action needed
    LED_PATTERN_PULSE_SLOW,     // noticed, worth a look
    LED_PATTERN_PULSE_FAST,     // act now
    LED_PATTERN_STROBE,         // ACTIVE ATTACK ONLY — reserved
};

enum LedState : uint8_t {
    LED_STATE_OFF = 0,
    LED_STATE_SENTRY_QUIET,   // green breathe, dim
    LED_STATE_LOCATE,         // blue steady, brightness = proximity
    LED_STATE_NEW_DEVICE,     // blue slow pulse (transient event)
    LED_STATE_MESH_CHECKIN,   // purple slow pulse (transient event)
    LED_STATE_SYSTEM,         // white steady (boot / updates)
    LED_STATE_CAUTION,        // amber breathe (unclassified / grade drop)
    LED_STATE_WATCHLIST_HIT,  // red slow pulse
    LED_STATE_OUTAGE,         // red fast pulse (confirmed outage)
    LED_STATE_ACTIVE_ATTACK,  // red strobe — the ONLY strobe
};

// The static binding for one state: colour + pattern + base
// brightness (0-100%) before pattern phase and auto-dim are applied.
// For LED_STATE_LOCATE the brightness is proximity-driven instead:
// led_render_for() takes the proximity argument.
struct LedRender {
    LedColour colour;
    LedPatternKind pattern;
    uint8_t brightness_pct;
    uint8_t r, g, b;  // colour at full brightness
};
LedRender led_render_for(LedState state, float proximity);

// Pattern engine (pure): brightness factor 0-100% at now_ms.
uint8_t led_pattern_factor(LedPatternKind pattern, uint32_t now_ms);
uint32_t led_pattern_period_ms(LedPatternKind pattern);

// Night auto-dim scale 0-100%: the SAME ambient curve as the Blue
// backlight dimming (blue_backlight_pct in alert_io). lux < 0 means
// "no lux feed" and applies NO dimming — sensor data is never faked.
uint8_t led_autodim_pct(float lux);

// Plain words for the Settings legend screen.
const char *led_state_name(LedState state);
const char *led_state_meaning(LedState state);
const char *led_colour_name(LedColour colour);
const char *led_pattern_name(LedPatternKind pattern);

// ---- semantic API (features call these, by meaning) ----
// Persistent base states:
void led_sentry_quiet();
void led_locate_proximity(float proximity);  // 0 = far/cold, 1 = on top of it
void led_caution();
void led_watchlist_hit();
void led_active_attack();
void led_system();
void led_clear();
// Transient events (show for their event window, then the base
// state returns). now_ms is the caller's tick (lv_tick_get()/millis()
// on device, scripted time in tests).
void led_new_device(uint32_t now_ms);
void led_mesh_checkin(uint32_t now_ms);

// Alert channel: the Blue alert layer (alert_io) delegates its LED
// half here. An alert state outranks the base state while set;
// LED_STATE_OFF clears the channel. Speaker/backlight stay alert_io's.
void led_alert_state(LedState state);

// Master enable (Settings "led.enabled", 1 = on / 0 = off).
void led_set_enabled(bool enabled);
bool led_enabled();

// Night auto-dim toggle (Settings "led.night_dim", 1 = on / 0 = off).
// On: led_tick's lux input scales brightness via led_autodim_pct().
// Off: no dimming regardless of lux.
void led_set_night_dim(bool on);
bool led_night_dim();

// Engine: call every poll tick. Applies event expiry, priority,
// calibration override, pattern phase, and auto-dim; emits through
// the bound sink only when the driven RGB actually changes.
void led_tick(uint32_t now_ms, float lux);
LedState led_current_state();          // effective state (what the legend shows)
LedState led_base_state();
float led_current_proximity();

// Output sink bound by the platform binding layer (alert_bind).
// nullptr (or a null member) = unbound, emits are no-ops.
struct LedSink {
    void (*led)(uint8_t r, uint8_t g, uint8_t b);
};
void led_bind_sink(const LedSink *sink);

// ---- bench calibration (LED Test screen) ----
// Steps through every colour and pattern, one at a time, so the
// bench can verify the pin->colour config against the spec table.
// While calibration is active it overrides all other states.
struct LedCalStep {
    LedColour colour;
    LedPatternKind pattern;
    const char *label;  // what the bench should see, in plain words
};
std::size_t led_cal_step_count();
const LedCalStep &led_cal_step(std::size_t index);
void led_cal_begin();
void led_cal_next();       // advance (wraps to the start)
void led_cal_stop();
bool led_cal_active();
std::size_t led_cal_index();
