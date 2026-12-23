// Alert sink binding — Lane 5 shell/platform integration, Dec 23, 2026.
//
// Lane 2's alert_io is a decision layer (LED patterns, tone
// sequences, dimming curve) that emits through a BlueAlertSink bound
// via blue_alert_bind(). This file is that binding for the CYD
// board's onboard peripherals (Joshua reference update, Dec 23,
// 2026): RGB LED + amplified speaker. Blue claims no GPIO; these are
// fixed onboard lines, not the spare 22/27/35 expansion pins.
//
// CYD onboard lines (board schematic conventions for the
// ESP32-2432S028 family):
//   RGB LED  pins from the board header's bench-verify config table
//            (BOARD_LED_PIN_R/G/B in include/boards/cyd_2432s028.h;
//            defaults R=GPIO4, G=GPIO16, B=GPIO17, active-low).
//            NOTE: GPIO17 is RESERVED for this RGB LED (Joshua,
//            Dec 23, 2026) — it is not shared with any adapter.
//            Which colour GPIO17 actually drives is datasheet-audit
//            open item 19 (sources disagree); the LED service works
//            in colours and this binding maps colour channels to
//            pins strictly through that config table, so the bench
//            correction lands in the header, never in feature code.
//            The LED service (src/features/led/) owns what this sink
//            is told to show; alert_io delegates its LED half to it
//            and forwards this sink via blue_alert_bind().
//            The earlier GPIO17 contention with RX5808 LE is
//            resolved: FPV LE was re-planned off GPIO17 entirely
//            (LE is derived on the RX5808 adapter; see
//            include/boards header and docs/FPV-WATCH.md), so no
//            adapter writer contends for this line.
//   Speaker  GPIO26 (DAC/amp output); Arduino tone() drives it.
//   Backlight sink: NOT bound yet — the display HAL owns the
//            backlight through LovyanGFX (tft.setBrightness) and
//            exposes no setter, and blue_module still feeds lux=-1
//            ("until the HAL feeds real readings"), so dimming is
//            inert by design until the HAL lane adds
//            hal_display_set_backlight_pct() + a lux source (LDR is
//            on GPIO34, ADC1). The sink's backlight member stays
//            null, which alert_io explicitly permits.
//
// Hardware state: binding compiles into the device build; LED/tone
// output on the physical board is bench-owed, NOT verified here.

#include "alert_bind.h"

#include "boards/board_config.h"
#include "features/blue/alert_io.h"

#if defined(CTF_HOST_TEST)

// Host/sim: the decision layer is exercised directly by the sim;
// there is no sink to bind.
void alert_bind_init() {}

#else

#include <Arduino.h>

namespace {

#ifdef BOARD_LED_PIN_R
constexpr int kLedR = BOARD_LED_PIN_R;
constexpr int kLedG = BOARD_LED_PIN_G;
constexpr int kLedB = BOARD_LED_PIN_B;
#else
constexpr int kLedR = 4;
constexpr int kLedG = 16;
constexpr int kLedB = 17;
#endif
constexpr int kSpeakerPin = 26;

void sink_led(uint8_t r, uint8_t g, uint8_t b) {
    // Active-low lines (BOARD_LED_ACTIVE_LOW): a channel is ON when
    // driven low. Map the 0-255 intensity to on/off (the binding is
    // digital; per-channel PWM brightness is bench/HAL-owed).
    digitalWrite(kLedR, r > 127 ? LOW : HIGH);
    digitalWrite(kLedG, g > 127 ? LOW : HIGH);
    digitalWrite(kLedB, b > 127 ? LOW : HIGH);
}

void sink_tone(uint16_t freq_hz, uint16_t dur_ms) {
    if (freq_hz == 0) return;
    tone(kSpeakerPin, freq_hz, dur_ms);
}

const BlueAlertSink kSink = {sink_led, sink_tone, nullptr};

}  // namespace

void alert_bind_init() {
    pinMode(kLedR, OUTPUT);
    pinMode(kLedG, OUTPUT);
    pinMode(kLedB, OUTPUT);
    digitalWrite(kLedR, HIGH);
    digitalWrite(kLedG, HIGH);
    digitalWrite(kLedB, HIGH);
    blue_alert_bind(&kSink);
}

#endif
