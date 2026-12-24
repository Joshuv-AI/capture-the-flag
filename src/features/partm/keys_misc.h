#pragma once
// Lane 5 Part M - keys/bench miscellany: M655 + M656 + M657 + M662.
// M655/M656 gate on the 1-Wire contact adapter (AdapterKind::kOneWire)
// at the screen layer; M657 is USB/BLE HID (no gate); M662 is GPIO.
// Sources (docs/PROVENANCE.md): iButton fuzzer community set (license
// check at build - behavior modeled), quen0n/unitemp (GPL-3.0),
// Flipper hid_app (GPL-3.0, in pool), Sentry Safe catalog app
// (license check at build - behavior modeled). CRC8/MAXIM and the
// DS18x20/DHT frame formats are the published Dallas/datasheet specs.
#include <cstdint>
#include <string>
#include <vector>

namespace ctf {

// ---------------------------------------------------------------- shared
uint8_t crc8_maxim(const uint8_t *d, size_t n); // Dallas 1-Wire CRC8

// ---------------------------------------------------------------- M655
struct IbuttonKey {
    uint8_t family = 0x01; // DS1990A
    uint8_t serial[6] = {};
    uint8_t crc = 0;
    void finalize(); // compute crc over family+serial
    bool valid() const;
    std::string to_string() const; // "01 AABBCCDDEEFF CC" Flipper style
    bool parse(const std::string &s);
};
struct IbuttonFuzzer {
    uint32_t cursor = 0;
    uint32_t seed = 1;
    bool next_dictionary(IbuttonKey &out);
    bool next_sequential(IbuttonKey &out); // serial walk from cursor
    bool next_random(IbuttonKey &out);     // LCG walk from `seed`
};
int ibutton_dictionary_count();

// ---------------------------------------------------------------- M656
struct OneWireSensorType {
    const char *name;
    const char *bus; // "1-Wire" or "GPIO" or "I2C"
    bool needs_pullup;
};
int onewire_sensor_count(); // 11 types (Unitemp-class registry)
const OneWireSensorType &onewire_sensor_at(int i);
struct TempReading { double temp_c = 0; double humidity = -1; bool valid = false; };
// DS18B20/DS18S20/DS1822 scratchpad (9 bytes, CRC-checked).
bool ds18x20_decode(const uint8_t scratch[9], TempReading &out);
// Family-aware variant: DS18S20 (family 0x10) counts in 0.5 C steps
// with the count-remain correction; the /16 families (0x28 DS18B20,
// 0x22 DS1822, 0x3B DS1825, 0x42 MAX31820) use the plain form above.
bool ds18x20_decode_family(const uint8_t scratch[9], uint8_t family,
                           TempReading &out);
// DHT11/DHT22 40-bit frame: [hum_hi, hum_lo, temp_hi, temp_lo, cksum].
bool dht_decode(const uint8_t frame[5], bool is_dht22, TempReading &out);

// ---------------------------------------------------------------- M657
struct HidReportKb { uint8_t mods = 0; uint8_t keys[6] = {}; };
struct HidReportMouse { uint8_t buttons = 0; int8_t dx = 0, dy = 0, wheel = 0; };
struct HidReportConsumer { uint16_t usage = 0; };
// Keynote clicker mode: next/prev slide, start/stop presentation.
HidReportKb hid_keynote_report(const std::string &action);
// TikTok controller mode: like (double-click), scroll (wheel), volume.
HidReportMouse hid_tiktok_like(bool press); // press/release pair x2 = like
HidReportMouse hid_tiktok_scroll(int dir);
HidReportConsumer hid_tiktok_volume(bool up);
// Mouse Clicker mode: click schedule (interval walk).
struct MouseClicker {
    uint32_t interval_ms = 1000;
    uint32_t clicks_done = 0;
    bool due(uint32_t now_ms, uint32_t started_ms) const;
    HidReportMouse click_report(bool press);
};

// ---------------------------------------------------------------- M662
// Sentry Safe driver: plans the dial rotation sequence for a
// 3-number combination and the brute-force walk over the space.
// The GPIO motor driving itself is bench hardware; the plan math -
// direction alternation and full-turn clears - is the app logic.
struct DialStep { int target; int direction; int full_turns; }; // dir +1 CW / -1 CCW
bool sentry_plan(int a, int b, int c, std::vector<DialStep> &steps, std::string &err);
struct SentryBrute {
    int a = 0, b = 0, c = 0;
    bool next(int &oa, int &ob, int &oc); // odometer walk, false at end
    uint32_t tried = 0;
};

} // namespace ctf
