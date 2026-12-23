#include "alert_io.h"

namespace {

const BlueAlertSink *g_sink = nullptr;
uint8_t g_level = ALERT_NONE;
bool g_led_on_phase = false;
uint8_t g_last_backlight = 0xFF;

void emit_led(bool on) {
    if (g_sink == nullptr || g_sink->led == nullptr) return;
    const LedPattern p = blue_led_pattern(g_level);
    if (on) g_sink->led(p.r, p.g, p.b);
    else g_sink->led(0, 0, 0);
}

}  // namespace

LedPattern blue_led_pattern(uint8_t level) {
    switch (level) {
        case ALERT_INFO: return LedPattern{0, 40, 120, 0, 100};       // steady dim blue
        case ALERT_NOTICE: return LedPattern{120, 80, 0, 1000, 50};   // amber, 1 s blink
        case ALERT_URGENT: return LedPattern{160, 60, 0, 500, 50};    // orange, fast blink
        case ALERT_CRITICAL: return LedPattern{200, 0, 0, 250, 50};  // red, fastest blink
        default: return LedPattern{0, 0, 0, 0, 0};                    // off
    }
}

std::size_t blue_tone_sequence(uint8_t kind, ToneNote *out, std::size_t cap) {
    static const ToneNote kWatchlist[] = {{880, 120}, {1318, 200}};
    static const ToneNote kAttack[] = {{1174, 100}, {880, 100}, {587, 220}};
    static const ToneNote kSentry[] = {{1046, 150}};
    static const ToneNote kOutage[] = {{659, 200}, {659, 200}, {494, 400}};
    static const ToneNote kLocate[] = {{1568, 60}};
    const ToneNote *seq = kLocate;
    std::size_t count = 1;
    switch (kind) {
        case TONE_WATCHLIST_HIT: seq = kWatchlist; count = 2; break;
        case TONE_ATTACK: seq = kAttack; count = 3; break;
        case TONE_SENTRY_HIT: seq = kSentry; count = 1; break;
        case TONE_OUTAGE: seq = kOutage; count = 3; break;
        default: seq = kLocate; count = 1; break;
    }
    if (out == nullptr) return count;
    const std::size_t n = count < cap ? count : cap;
    for (std::size_t i = 0; i < n; ++i) out[i] = seq[i];
    return n;
}

uint8_t blue_backlight_pct(float lux) {
    if (lux <= 5.0f) return 35;
    if (lux <= 50.0f) return 55;
    if (lux <= 200.0f) return 75;
    return 100;
}

void blue_alert_bind(const BlueAlertSink *sink) { g_sink = sink; }

void blue_alert_set_level(uint8_t level) {
    g_level = level;
    g_led_on_phase = level != ALERT_NONE;
    emit_led(g_led_on_phase);
}

uint8_t blue_alert_level() { return g_level; }

void blue_alert_play(uint8_t tone_kind) {
    if (g_sink == nullptr || g_sink->tone == nullptr) return;
    ToneNote notes[3];
    const std::size_t n = blue_tone_sequence(tone_kind, notes, 3);
    for (std::size_t i = 0; i < n; ++i) g_sink->tone(notes[i].freq_hz, notes[i].dur_ms);
}

void blue_alert_tick(uint32_t now_ms, float lux) {
    const LedPattern p = blue_led_pattern(g_level);
    if (p.period_ms > 0) {
        const bool on = (now_ms % p.period_ms) < (p.period_ms * p.duty_pct / 100);
        if (on != g_led_on_phase) {
            g_led_on_phase = on;
            emit_led(on);
        }
    }
    if (lux >= 0.0f && g_sink != nullptr && g_sink->backlight != nullptr) {
        const uint8_t pct = blue_backlight_pct(lux);
        if (g_last_backlight == 0xFF ||
            (pct > g_last_backlight ? pct - g_last_backlight : g_last_backlight - pct) >= 10) {
            g_last_backlight = pct;
            g_sink->backlight(pct);
        }
    }
}
