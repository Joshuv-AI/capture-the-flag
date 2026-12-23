// LED service implementation — see led_service.h for the contract.
// Pure logic + one bound sink; no LVGL, no Arduino, no GPIO. The
// pin driving lives in src/app/alert_bind.cpp behind LedSink.

#include "led_service.h"

#include "features/blue/alert_io.h"  // blue_backlight_pct: the shared ambient curve

namespace {

struct ColourRgb { uint8_t r, g, b; };

ColourRgb colour_rgb(LedColour c) {
    switch (c) {
        case LED_COLOUR_BLUE: return {0, 80, 255};
        case LED_COLOUR_RED: return {255, 0, 0};
        case LED_COLOUR_GREEN: return {0, 200, 0};
        case LED_COLOUR_AMBER: return {255, 160, 0};
        case LED_COLOUR_PURPLE: return {160, 0, 255};
        case LED_COLOUR_WHITE: return {255, 255, 255};
        default: return {0, 0, 0};
    }
}

int state_priority(LedState s) {
    switch (s) {
        case LED_STATE_ACTIVE_ATTACK: return 100;
        case LED_STATE_OUTAGE: return 90;
        case LED_STATE_WATCHLIST_HIT: return 80;
        case LED_STATE_CAUTION: return 70;
        case LED_STATE_SYSTEM: return 60;
        case LED_STATE_MESH_CHECKIN: return 50;
        case LED_STATE_NEW_DEVICE: return 40;
        case LED_STATE_LOCATE: return 30;
        case LED_STATE_SENTRY_QUIET: return 20;
        default: return 0;
    }
}

uint32_t event_window_ms(LedState s) {
    switch (s) {
        case LED_STATE_NEW_DEVICE: return 3000;
        case LED_STATE_MESH_CHECKIN: return 2500;
        default: return 0;
    }
}

const LedSink *g_sink = nullptr;
bool g_enabled = true;
bool g_night_dim = true;
LedState g_base = LED_STATE_OFF;
LedState g_alert = LED_STATE_OFF;
LedState g_event = LED_STATE_OFF;
uint32_t g_event_until = 0;
float g_proximity = 0.0f;
LedState g_effective = LED_STATE_OFF;
bool g_cal_active = false;
std::size_t g_cal_index = 0;
uint32_t g_last_tick_ms = 0;
float g_last_lux = -1.0f;
uint8_t g_last_r = 0xFF, g_last_g = 0xFF, g_last_b = 0xFF;

void emit(uint8_t r, uint8_t g, uint8_t b) {
    if (r == g_last_r && g == g_last_g && b == g_last_b) return;
    g_last_r = r; g_last_g = g; g_last_b = b;
    if (g_sink != nullptr && g_sink->led != nullptr) g_sink->led(r, g, b);
}

// Recompute + emit at the last tick's time/lux (state changes apply
// immediately, not at the next poll).
void refresh() { led_tick(g_last_tick_ms, g_last_lux); }

void set_base(LedState s) {
    g_base = s;
    refresh();
}

void fire_event(LedState s, uint32_t now_ms) {
    g_event = s;
    g_event_until = now_ms + event_window_ms(s);
    g_last_tick_ms = now_ms;
    refresh();
}

}  // namespace

LedRender led_render_for(LedState state, float proximity) {
    LedRender out{LED_COLOUR_OFF, LED_PATTERN_STEADY, 0, 0, 0, 0};
    switch (state) {
        case LED_STATE_SENTRY_QUIET:
            out.colour = LED_COLOUR_GREEN; out.pattern = LED_PATTERN_BREATHE_SLOW;
            out.brightness_pct = 25; break;
        case LED_STATE_NEW_DEVICE:
            out.colour = LED_COLOUR_BLUE; out.pattern = LED_PATTERN_PULSE_SLOW;
            out.brightness_pct = 70; break;
        case LED_STATE_LOCATE: {
            if (proximity < 0.0f) proximity = 0.0f;
            if (proximity > 1.0f) proximity = 1.0f;
            out.colour = LED_COLOUR_BLUE; out.pattern = LED_PATTERN_STEADY;
            out.brightness_pct = static_cast<uint8_t>(15 + 85 * proximity); break;
        }
        case LED_STATE_CAUTION:
            out.colour = LED_COLOUR_AMBER; out.pattern = LED_PATTERN_BREATHE_SLOW;
            out.brightness_pct = 60; break;
        case LED_STATE_WATCHLIST_HIT:
            out.colour = LED_COLOUR_RED; out.pattern = LED_PATTERN_PULSE_SLOW;
            out.brightness_pct = 90; break;
        case LED_STATE_OUTAGE:
            out.colour = LED_COLOUR_RED; out.pattern = LED_PATTERN_PULSE_FAST;
            out.brightness_pct = 100; break;
        case LED_STATE_ACTIVE_ATTACK:
            out.colour = LED_COLOUR_RED; out.pattern = LED_PATTERN_STROBE;
            out.brightness_pct = 100; break;
        case LED_STATE_MESH_CHECKIN:
            out.colour = LED_COLOUR_PURPLE; out.pattern = LED_PATTERN_PULSE_SLOW;
            out.brightness_pct = 80; break;
        case LED_STATE_SYSTEM:
            out.colour = LED_COLOUR_WHITE; out.pattern = LED_PATTERN_STEADY;
            out.brightness_pct = 60; break;
        default: break;  // OFF
    }
    const ColourRgb rgb = colour_rgb(out.colour);
    out.r = rgb.r; out.g = rgb.g; out.b = rgb.b;
    return out;
}

uint32_t led_pattern_period_ms(LedPatternKind pattern) {
    switch (pattern) {
        case LED_PATTERN_BREATHE_SLOW: return 2400;
        case LED_PATTERN_PULSE_SLOW: return 600;
        case LED_PATTERN_PULSE_FAST: return 300;
        case LED_PATTERN_STROBE: return 200;
        default: return 0;  // STEADY
    }
}

uint8_t led_pattern_factor(LedPatternKind pattern, uint32_t now_ms) {
    const uint32_t period = led_pattern_period_ms(pattern);
    if (period == 0) return 100;
    const uint32_t phase = now_ms % period;
    switch (pattern) {
        case LED_PATTERN_BREATHE_SLOW: {
            // Smooth triangle 15%..100%..15% — a breath, never a blink.
            const uint32_t half = period / 2;
            const uint32_t tri = phase < half ? phase : period - phase;
            return static_cast<uint8_t>(15 + (85 * tri) / half);
        }
        case LED_PATTERN_PULSE_SLOW:
        case LED_PATTERN_PULSE_FAST:
            return phase < period / 2 ? 100 : 0;
        case LED_PATTERN_STROBE:
            // Short flash, long dark: unmistakable, and reserved.
            return phase < period / 4 ? 100 : 0;
        default: return 100;
    }
}

uint8_t led_autodim_pct(float lux) {
    if (lux < 0.0f) return 100;  // no lux feed: no dimming, never faked
    return blue_backlight_pct(lux);
}

const char *led_state_name(LedState state) {
    switch (state) {
        case LED_STATE_SENTRY_QUIET: return "Sentry quiet";
        case LED_STATE_LOCATE: return "Locate";
        case LED_STATE_NEW_DEVICE: return "New device seen";
        case LED_STATE_MESH_CHECKIN: return "Mesh check-in";
        case LED_STATE_SYSTEM: return "System";
        case LED_STATE_CAUTION: return "Caution";
        case LED_STATE_WATCHLIST_HIT: return "Watchlist hit";
        case LED_STATE_OUTAGE: return "Outage";
        case LED_STATE_ACTIVE_ATTACK: return "Active attack";
        default: return "Off";
    }
}

const char *led_state_meaning(LedState state) {
    switch (state) {
        case LED_STATE_SENTRY_QUIET: return "Sentry is armed and nothing needs you.";
        case LED_STATE_LOCATE: return "Locate is running. Brighter means closer to the device.";
        case LED_STATE_NEW_DEVICE: return "A device not seen before just appeared.";
        case LED_STATE_MESH_CHECKIN: return "A mesh node just checked in.";
        case LED_STATE_SYSTEM: return "The device is booting or applying updates.";
        case LED_STATE_CAUTION: return "Something unclassified, or a posture grade dropped. Worth a look.";
        case LED_STATE_WATCHLIST_HIT: return "A watchlist or tracker device was seen.";
        case LED_STATE_OUTAGE: return "A confirmed outage event. Act now.";
        case LED_STATE_ACTIVE_ATTACK: return "An active attack against you, right now.";
        default: return "The status light is off.";
    }
}

const char *led_colour_name(LedColour colour) {
    switch (colour) {
        case LED_COLOUR_BLUE: return "blue";
        case LED_COLOUR_RED: return "red";
        case LED_COLOUR_GREEN: return "green";
        case LED_COLOUR_AMBER: return "amber";
        case LED_COLOUR_PURPLE: return "purple";
        case LED_COLOUR_WHITE: return "white";
        default: return "off";
    }
}

const char *led_pattern_name(LedPatternKind pattern) {
    switch (pattern) {
        case LED_PATTERN_BREATHE_SLOW: return "slow breathe";
        case LED_PATTERN_PULSE_SLOW: return "slow pulse";
        case LED_PATTERN_PULSE_FAST: return "fast pulse";
        case LED_PATTERN_STROBE: return "strobe";
        default: return "steady";
    }
}

void led_sentry_quiet() { set_base(LED_STATE_SENTRY_QUIET); }
void led_caution() { set_base(LED_STATE_CAUTION); }
void led_watchlist_hit() { set_base(LED_STATE_WATCHLIST_HIT); }
void led_active_attack() { set_base(LED_STATE_ACTIVE_ATTACK); }
void led_system() { set_base(LED_STATE_SYSTEM); }
void led_clear() { set_base(LED_STATE_OFF); }

void led_locate_proximity(float proximity) {
    if (proximity < 0.0f) proximity = 0.0f;
    if (proximity > 1.0f) proximity = 1.0f;
    g_proximity = proximity;
    set_base(LED_STATE_LOCATE);
}

void led_new_device(uint32_t now_ms) { fire_event(LED_STATE_NEW_DEVICE, now_ms); }
void led_mesh_checkin(uint32_t now_ms) { fire_event(LED_STATE_MESH_CHECKIN, now_ms); }

void led_alert_state(LedState state) {
    g_alert = state;
    refresh();
}

void led_set_enabled(bool enabled) {
    g_enabled = enabled;
    refresh();
}
bool led_enabled() { return g_enabled; }

void led_set_night_dim(bool on) {
    g_night_dim = on;
    refresh();
}
bool led_night_dim() { return g_night_dim; }

LedState led_base_state() { return g_base; }
float led_current_proximity() { return g_proximity; }
LedState led_current_state() { return g_effective; }

void led_bind_sink(const LedSink *sink) {
    g_sink = sink;
    // Force the next tick to emit the current state to the new sink.
    g_last_r = 0xFF; g_last_g = 0xFF; g_last_b = 0xFF;
    refresh();
}

void led_tick(uint32_t now_ms, float lux) {
    g_last_tick_ms = now_ms;
    g_last_lux = lux;
    if (g_event != LED_STATE_OFF &&
        static_cast<int32_t>(now_ms - g_event_until) >= 0) {
        g_event = LED_STATE_OFF;
    }

    LedColour colour = LED_COLOUR_OFF;
    LedPatternKind pattern = LED_PATTERN_STEADY;
    uint8_t brightness = 0;
    if (g_cal_active) {
        const LedCalStep &step = led_cal_step(g_cal_index);
        colour = step.colour;
        pattern = step.pattern;
        brightness = 100;
        g_effective = g_base;  // legend keeps showing the real state
    } else {
        LedState eff = g_base;
        if (state_priority(g_alert) > state_priority(eff)) eff = g_alert;
        if (g_event != LED_STATE_OFF &&
            state_priority(g_event) > state_priority(eff)) eff = g_event;
        g_effective = eff;
        const LedRender r = led_render_for(eff, g_proximity);
        colour = r.colour;
        pattern = r.pattern;
        brightness = r.brightness_pct;
    }
    if (!g_enabled) { colour = LED_COLOUR_OFF; brightness = 0; }

    const ColourRgb rgb = colour_rgb(colour);
    const uint32_t scaled = static_cast<uint32_t>(brightness) *
                            led_pattern_factor(pattern, now_ms) *
                            (g_night_dim ? led_autodim_pct(lux) : 100);
    const auto chan = [&](uint8_t c) {
        // scaled is brightness% x pattern% x dim% (three percentages):
        // divide by 100^3 to land back on the 0-255 channel scale.
        return static_cast<uint8_t>((static_cast<uint32_t>(c) * scaled) / 1000000);
    };
    emit(chan(rgb.r), chan(rgb.g), chan(rgb.b));
}

// ---- bench calibration ----

namespace {
const LedCalStep kCalSteps[] = {
    {LED_COLOUR_RED, LED_PATTERN_STEADY, "Red steady - the red channel alone"},
    {LED_COLOUR_GREEN, LED_PATTERN_STEADY, "Green steady - the green channel alone"},
    {LED_COLOUR_BLUE, LED_PATTERN_STEADY, "Blue steady - the blue channel alone"},
    {LED_COLOUR_AMBER, LED_PATTERN_STEADY, "Amber steady - red + green together"},
    {LED_COLOUR_PURPLE, LED_PATTERN_STEADY, "Purple steady - red + blue together"},
    {LED_COLOUR_WHITE, LED_PATTERN_STEADY, "White steady - all three channels"},
    {LED_COLOUR_GREEN, LED_PATTERN_BREATHE_SLOW, "Green slow breathe - Sentry quiet pattern"},
    {LED_COLOUR_RED, LED_PATTERN_PULSE_SLOW, "Red slow pulse - watchlist pattern"},
    {LED_COLOUR_RED, LED_PATTERN_PULSE_FAST, "Red fast pulse - outage pattern"},
    {LED_COLOUR_RED, LED_PATTERN_STROBE, "Red strobe - bench test only; in use it means active attack"},
    {LED_COLOUR_OFF, LED_PATTERN_STEADY, "Off - all channels dark"},
};
}  // namespace

std::size_t led_cal_step_count() { return sizeof(kCalSteps) / sizeof(kCalSteps[0]); }

const LedCalStep &led_cal_step(std::size_t index) {
    if (index >= led_cal_step_count()) index = led_cal_step_count() - 1;
    return kCalSteps[index];
}

void led_cal_begin() {
    g_cal_active = true;
    g_cal_index = 0;
    refresh();
}
void led_cal_next() {
    if (!g_cal_active) { led_cal_begin(); return; }
    g_cal_index = (g_cal_index + 1) % led_cal_step_count();
    refresh();
}
void led_cal_stop() {
    g_cal_active = false;
    refresh();
}
bool led_cal_active() { return g_cal_active; }
std::size_t led_cal_index() { return g_cal_index; }
