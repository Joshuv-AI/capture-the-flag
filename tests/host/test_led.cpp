// Host tests for the LED service (src/features/led/led_service.cpp):
// the semantic colour language in docs/SPEC-LOCKED.md. Every binding
// row in the spec table is asserted here, plus the pattern engine,
// priority, event expiry, auto-dim, and calibration steps. Pure
// logic, no LVGL, no Arduino — plain g++ with sanitizers, same shape
// as test_blue.cpp. Runner: tests/host/run_led_tests.sh.

#include <cstdio>

#include "features/led/led_service.h"

static int g_checks = 0;
static int g_fails = 0;
#define CHECK(cond, name)                                       \
    do {                                                        \
        ++g_checks;                                             \
        if (!(cond)) { ++g_fails; std::printf("FAIL: %s\n", name); } \
    } while (0)

namespace {
int g_sink_calls = 0;
uint8_t g_last_r = 0, g_last_g = 0, g_last_b = 0;
void capture_led(uint8_t r, uint8_t g, uint8_t b) {
    ++g_sink_calls;
    g_last_r = r; g_last_g = g; g_last_b = b;
}
const LedSink kSink = {capture_led};

bool binding(LedState s, LedColour c, LedPatternKind p, uint8_t brightness) {
    const LedRender r = led_render_for(s, 0.5f);
    return r.colour == c && r.pattern == p && r.brightness_pct == brightness;
}
}  // namespace

int main() {
    // ---- Spec binding table (docs/SPEC-LOCKED.md), row by row ----
    CHECK(binding(LED_STATE_SENTRY_QUIET, LED_COLOUR_GREEN, LED_PATTERN_BREATHE_SLOW, 25),
          "spec: sentry armed & quiet = dim breathing green");
    CHECK(binding(LED_STATE_NEW_DEVICE, LED_COLOUR_BLUE, LED_PATTERN_PULSE_SLOW, 70),
          "spec: new device seen = blue slow pulse");
    CHECK(binding(LED_STATE_CAUTION, LED_COLOUR_AMBER, LED_PATTERN_BREATHE_SLOW, 60),
          "spec: unclassified / grade drop = amber breathe");
    CHECK(binding(LED_STATE_WATCHLIST_HIT, LED_COLOUR_RED, LED_PATTERN_PULSE_SLOW, 90),
          "spec: watchlist/tracker hit = red slow pulse");
    CHECK(binding(LED_STATE_ACTIVE_ATTACK, LED_COLOUR_RED, LED_PATTERN_STROBE, 100),
          "spec: active attack = red strobe, full brightness");
    CHECK(binding(LED_STATE_OUTAGE, LED_COLOUR_RED, LED_PATTERN_PULSE_FAST, 100),
          "spec: confirmed outage = red fast pulse (not strobe)");
    CHECK(binding(LED_STATE_MESH_CHECKIN, LED_COLOUR_PURPLE, LED_PATTERN_PULSE_SLOW, 80),
          "spec: mesh check-in = purple slow pulse");
    CHECK(binding(LED_STATE_SYSTEM, LED_COLOUR_WHITE, LED_PATTERN_STEADY, 60),
          "spec: boot/updates = white steady");
    CHECK(binding(LED_STATE_OFF, LED_COLOUR_OFF, LED_PATTERN_STEADY, 0),
          "spec: off = dark");

    // Strobe reservation: ACTIVE_ATTACK is the ONLY strobing state.
    for (int s = 0; s <= LED_STATE_ACTIVE_ATTACK; ++s) {
        const LedRender r = led_render_for(static_cast<LedState>(s), 0.5f);
        CHECK((r.pattern == LED_PATTERN_STROBE) == (s == LED_STATE_ACTIVE_ATTACK),
              "spec: strobe reserved for active attack only");
    }

    // Locate hot-cold: blue steady, brightness rises with proximity.
    const LedRender far_r = led_render_for(LED_STATE_LOCATE, 0.0f);
    const LedRender mid_r = led_render_for(LED_STATE_LOCATE, 0.5f);
    const LedRender near_r = led_render_for(LED_STATE_LOCATE, 1.0f);
    CHECK(far_r.colour == LED_COLOUR_BLUE && far_r.pattern == LED_PATTERN_STEADY,
          "spec: locate = blue steady");
    CHECK(far_r.brightness_pct < mid_r.brightness_pct &&
          mid_r.brightness_pct < near_r.brightness_pct &&
          near_r.brightness_pct == 100,
          "spec: locate brightness rises with proximity (hot-cold)");
    CHECK(led_render_for(LED_STATE_LOCATE, 2.0f).brightness_pct == 100 &&
          led_render_for(LED_STATE_LOCATE, -1.0f).brightness_pct == 15,
          "locate: proximity clamped to 0..1");

    // Colour RGB sanity: each colour lights its named channels.
    CHECK(led_render_for(LED_STATE_SENTRY_QUIET, 0).g > 0 &&
          led_render_for(LED_STATE_SENTRY_QUIET, 0).r == 0, "colour: green is green channel");
    CHECK(led_render_for(LED_STATE_CAUTION, 0).r > 0 &&
          led_render_for(LED_STATE_CAUTION, 0).g > 0 &&
          led_render_for(LED_STATE_CAUTION, 0).b == 0, "colour: amber = red+green");
    CHECK(led_render_for(LED_STATE_MESH_CHECKIN, 0).r > 0 &&
          led_render_for(LED_STATE_MESH_CHECKIN, 0).b > 0 &&
          led_render_for(LED_STATE_MESH_CHECKIN, 0).g == 0, "colour: purple = red+blue");
    CHECK(led_render_for(LED_STATE_SYSTEM, 0).r == 255 &&
          led_render_for(LED_STATE_SYSTEM, 0).g == 255 &&
          led_render_for(LED_STATE_SYSTEM, 0).b == 255, "colour: white = all channels");

    // ---- Pattern engine ----
    CHECK(led_pattern_factor(LED_PATTERN_STEADY, 12345) == 100, "pattern: steady is always full");
    CHECK(led_pattern_factor(LED_PATTERN_PULSE_SLOW, 0) == 100 &&
          led_pattern_factor(LED_PATTERN_PULSE_SLOW, 300) == 0,
          "pattern: slow pulse 600 ms, 50% duty");
    CHECK(led_pattern_factor(LED_PATTERN_PULSE_FAST, 0) == 100 &&
          led_pattern_factor(LED_PATTERN_PULSE_FAST, 150) == 0,
          "pattern: fast pulse 300 ms, 50% duty");
    CHECK(led_pattern_factor(LED_PATTERN_STROBE, 0) == 100 &&
          led_pattern_factor(LED_PATTERN_STROBE, 50) == 0,
          "pattern: strobe is a short flash in a long dark");
    const uint8_t breathe_lo = led_pattern_factor(LED_PATTERN_BREATHE_SLOW, 0);
    const uint8_t breathe_hi = led_pattern_factor(LED_PATTERN_BREATHE_SLOW, 1200);
    CHECK(breathe_lo < breathe_hi && breathe_hi == 100 && breathe_lo >= 15,
          "pattern: breathe swells 15%..100% and never fully dark");

    // ---- Auto-dim: same curve as blue_backlight_pct; no feed = none ----
    CHECK(led_autodim_pct(-1.0f) == 100, "autodim: no lux feed applies no dimming (never faked)");
    CHECK(led_autodim_pct(2.0f) == 35 && led_autodim_pct(30.0f) == 55 &&
          led_autodim_pct(100.0f) == 75 && led_autodim_pct(500.0f) == 100,
          "autodim: night curve matches the Blue backlight curve");

    // ---- Service: states, priority, events, sink ----
    led_bind_sink(&kSink);
    g_sink_calls = 0;
    led_clear();
    led_tick(0, -1.0f);
    CHECK(led_current_state() == LED_STATE_OFF, "service: cleared state is off");

    led_sentry_quiet();
    CHECK(led_current_state() == LED_STATE_SENTRY_QUIET &&
          led_base_state() == LED_STATE_SENTRY_QUIET, "service: sentry_quiet sets base");
    led_tick(1200, -1.0f);  // breathe peak
    CHECK(g_last_g > 0 && g_last_r == 0 && g_last_b == 0, "service: sentry emits green");

    led_new_device(1200);
    CHECK(led_current_state() == LED_STATE_NEW_DEVICE, "service: new-device event outranks sentry");
    led_tick(1200 + 3001, -1.0f);
    CHECK(led_current_state() == LED_STATE_SENTRY_QUIET, "service: event expires, base returns");

    led_mesh_checkin(5000);
    CHECK(led_current_state() == LED_STATE_MESH_CHECKIN, "service: mesh check-in event shows");
    led_tick(5000 + 2501, -1.0f);
    CHECK(led_current_state() == LED_STATE_SENTRY_QUIET, "service: mesh event expires");

    led_watchlist_hit();
    CHECK(led_current_state() == LED_STATE_WATCHLIST_HIT, "service: watchlist outranks sentry");
    led_new_device(6000);
    CHECK(led_current_state() == LED_STATE_WATCHLIST_HIT,
          "service: lower-priority event does not mask watchlist");
    led_tick(9001, -1.0f);

    led_alert_state(LED_STATE_ACTIVE_ATTACK);
    CHECK(led_current_state() == LED_STATE_ACTIVE_ATTACK, "service: alert channel outranks base");
    led_tick(9200, -1.0f);  // strobe flash phase (9200 % 200 = 0 < 50)
    CHECK(g_last_r == 255 && g_last_g == 0, "service: attack strobe emits full red");
    led_tick(9250, -1.0f);  // strobe dark phase
    CHECK(g_last_r == 0, "service: attack strobe goes dark between flashes");
    led_alert_state(LED_STATE_OFF);
    CHECK(led_current_state() == LED_STATE_WATCHLIST_HIT, "service: alert clear returns base");

    // Night dimming reaches the driven output.
    led_clear();
    led_system();
    led_tick(10000, 500.0f);
    const uint8_t bright_r = g_last_r;
    led_tick(10000, 2.0f);
    CHECK(bright_r == 153 && g_last_r < bright_r,
          "service: dark room dims the LED (white 60% x 35% curve)");
    led_set_night_dim(false);
    led_tick(10000, 2.0f);
    CHECK(g_last_r == bright_r, "service: night_dim off disables dimming");
    led_set_night_dim(true);

    // Master enable.
    led_set_enabled(false);
    led_tick(11000, -1.0f);
    CHECK(g_last_r == 0 && g_last_g == 0 && g_last_b == 0, "service: disabled = LED dark");
    led_set_enabled(true);
    led_tick(11000, -1.0f);
    CHECK(g_last_r > 0, "service: re-enabled restores state");

    // Locate through the semantic API.
    led_locate_proximity(0.25f);
    led_tick(12000, -1.0f);
    const uint8_t cold_b = g_last_b;
    led_locate_proximity(1.0f);
    led_tick(12000, -1.0f);
    CHECK(g_last_b > cold_b && g_last_b == 255, "service: locate proximity drives hot-cold blue");

    // ---- Calibration steps cover every colour + every pattern ----
    bool seen_colour[7] = {};
    bool seen_pattern[5] = {};
    for (std::size_t i = 0; i < led_cal_step_count(); ++i) {
        seen_colour[led_cal_step(i).colour] = true;
        seen_pattern[led_cal_step(i).pattern] = true;
        CHECK(led_cal_step(i).label != nullptr, "cal: every step is labelled in plain words");
    }
    CHECK(seen_colour[LED_COLOUR_RED] && seen_colour[LED_COLOUR_GREEN] &&
          seen_colour[LED_COLOUR_BLUE] && seen_colour[LED_COLOUR_AMBER] &&
          seen_colour[LED_COLOUR_PURPLE] && seen_colour[LED_COLOUR_WHITE],
          "cal: steps cover every colour (pin->colour verification)");
    CHECK(seen_pattern[LED_PATTERN_STEADY] && seen_pattern[LED_PATTERN_BREATHE_SLOW] &&
          seen_pattern[LED_PATTERN_PULSE_SLOW] && seen_pattern[LED_PATTERN_PULSE_FAST] &&
          seen_pattern[LED_PATTERN_STROBE],
          "cal: steps cover every pattern");
    led_clear();
    led_cal_begin();
    CHECK(led_cal_active() && led_cal_index() == 0, "cal: begin starts at step 0");
    led_tick(13000, -1.0f);
    CHECK(g_last_r == 255 && g_last_g == 0, "cal: step 0 drives red steady");
    led_cal_next();
    led_tick(13000, -1.0f);
    CHECK(g_last_g == 200 && g_last_r == 0, "cal: step 1 drives green steady");
    led_cal_stop();
    CHECK(!led_cal_active(), "cal: stop ends calibration");
    led_tick(13000, -1.0f);
    CHECK(g_last_r == 0 && g_last_g == 0 && g_last_b == 0, "cal: stop restores base state (off)");

    // Legend words exist for every state.
    for (int s = 0; s <= LED_STATE_ACTIVE_ATTACK; ++s) {
        CHECK(led_state_name(static_cast<LedState>(s))[0] != '\0' &&
              led_state_meaning(static_cast<LedState>(s))[0] != '\0',
              "legend: every state has a name and a plain-words meaning");
    }

    led_bind_sink(nullptr);
    std::printf("LED TESTS: %d checks, %d failures\n", g_checks, g_fails);
    return g_fails ? 1 : 0;
}
