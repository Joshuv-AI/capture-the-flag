#include "keys_misc.h"

#include <cstdio>
#include <cstring>

namespace ctf {

uint8_t crc8_maxim(const uint8_t *d, size_t n) {
    uint8_t crc = 0;
    for (size_t i = 0; i < n; ++i) {
        crc ^= d[i];
        for (int k = 0; k < 8; ++k)
            crc = (crc & 1) ? (uint8_t)((crc >> 1) ^ 0x8C) : (uint8_t)(crc >> 1);
    }
    return crc;
}

// ---------------------------------------------------------------- M655
void IbuttonKey::finalize() {
    uint8_t buf[7] = {family, serial[0], serial[1], serial[2],
                      serial[3], serial[4], serial[5]};
    crc = crc8_maxim(buf, 7);
}
bool IbuttonKey::valid() const {
    uint8_t buf[7] = {family, serial[0], serial[1], serial[2],
                      serial[3], serial[4], serial[5]};
    return crc8_maxim(buf, 7) == crc;
}
std::string IbuttonKey::to_string() const {
    char buf[40];
    std::snprintf(buf, sizeof buf, "%02X %02X%02X%02X%02X%02X%02X %02X", family,
                  serial[0], serial[1], serial[2], serial[3], serial[4],
                  serial[5], crc);
    return buf;
}
bool IbuttonKey::parse(const std::string &s) {
    // Accept "01AABBCCDDEEFFCC" or spaced Flipper form.
    std::string hex;
    for (char c : s) if (c != ' ' && c != ':') hex += c;
    if (hex.size() != 16) return false;
    auto hv = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    uint8_t b[8];
    for (int i = 0; i < 8; ++i) {
        int hi = hv(hex[2 * i]), lo = hv(hex[2 * i + 1]);
        if (hi < 0 || lo < 0) return false;
        b[i] = (uint8_t)(hi * 16 + lo);
    }
    family = b[0];
    for (int i = 0; i < 6; ++i) serial[i] = b[1 + i];
    crc = b[7];
    return valid();
}
namespace {
const uint8_t kIbuttonDict[][6] = {
    {0, 0, 0, 0, 0, 1}, {0, 0, 0, 0, 0, 0}, {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF},
    {0, 0, 0, 1, 0, 0}, {0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC},
};
}
int ibutton_dictionary_count() { return 5; }
bool IbuttonFuzzer::next_dictionary(IbuttonKey &out) {
    if (cursor >= 5) return false;
    out = IbuttonKey{};
    for (int i = 0; i < 6; ++i) out.serial[i] = kIbuttonDict[cursor][i];
    out.finalize();
    ++cursor;
    return true;
}
bool IbuttonFuzzer::next_random(IbuttonKey &out) {
    // Numerical Recipes LCG; `seed` was declared for this mode and
    // previously unused. Deterministic per seed so a bench run can be
    // replayed exactly.
    out = IbuttonKey{};
    for (int i = 0; i < 6; ++i) {
        seed = seed * 1664525u + 1013904223u;
        out.serial[i] = (uint8_t)(seed >> 24);
    }
    out.finalize();
    ++cursor;
    return true;
}
bool IbuttonFuzzer::next_sequential(IbuttonKey &out) {
    out = IbuttonKey{};
    uint64_t v = cursor;
    for (int i = 5; i >= 0; --i) { out.serial[i] = (uint8_t)(v & 0xFF); v >>= 8; }
    out.finalize();
    ++cursor;
    return true;
}

// ---------------------------------------------------------------- M656
namespace {
const OneWireSensorType kSensors[] = {
    {"DS18B20", "1-Wire", true},  {"DS18S20", "1-Wire", true},
    {"DS1822", "1-Wire", true},   {"DS1825", "1-Wire", true},
    {"DS28EA00", "1-Wire", true}, {"DHT11", "GPIO", true},
    {"DHT22", "GPIO", true},      {"AM2320", "I2C", true},
    {"LM75", "I2C", false},       {"SHT31", "I2C", false},
    {"MAX31820", "1-Wire", true},
};
}
int onewire_sensor_count() { return 11; }
const OneWireSensorType &onewire_sensor_at(int i) {
    if (i < 0) i = 0;
    if (i > 10) i = 10;
    return kSensors[i];
}
bool ds18x20_decode(const uint8_t scratch[9], TempReading &out) {
    if (crc8_maxim(scratch, 8) != scratch[8]) return false;
    int16_t raw = (int16_t)(scratch[0] | (scratch[1] << 8));
    out.temp_c = raw / 16.0;
    out.valid = true;
    return true;
}
bool ds18x20_decode_family(const uint8_t scratch[9], uint8_t family,
                           TempReading &out) {
    if (family != 0x10) return ds18x20_decode(scratch, out);
    if (crc8_maxim(scratch, 8) != scratch[8]) return false;
    // DS18S20 datasheet: the plain reading is in 0.5 C steps (raw/2);
    // the extended-resolution form for non-negative readings is
    // (raw/2 - 0.25) + (COUNT_PER_C - COUNT_REMAIN) / COUNT_PER_C with
    // scratch[6]=COUNT_REMAIN, scratch[7]=COUNT_PER_C.
    int16_t raw = (int16_t)(scratch[0] | (scratch[1] << 8));
    if (raw >= 0 && scratch[7] != 0)
        out.temp_c = (raw >> 1) - 0.25 +
                     (double)(scratch[7] - scratch[6]) / (double)scratch[7];
    else
        out.temp_c = raw / 2.0;
    out.valid = true;
    return true;
}
bool dht_decode(const uint8_t frame[5], bool is_dht22, TempReading &out) {
    uint8_t sum = (uint8_t)(frame[0] + frame[1] + frame[2] + frame[3]);
    if (sum != frame[4]) return false;
    if (is_dht22) {
        out.humidity = ((frame[0] << 8) | frame[1]) / 10.0;
        int t = ((frame[2] & 0x7F) << 8) | frame[3];
        out.temp_c = t / 10.0;
        if (frame[2] & 0x80) out.temp_c = -out.temp_c;
    } else {
        out.humidity = frame[0];
        out.temp_c = frame[2];
    }
    out.valid = true;
    return true;
}

// ---------------------------------------------------------------- M657
HidReportKb hid_keynote_report(const std::string &action) {
    HidReportKb r;
    // USB HID keyboard usages: PageUp 0x4B, PageDown 0x4E, F5 0x3E,
    // Esc 0x29, B 0x05 (black screen), Home 0x4A.
    if (action == "next") r.keys[0] = 0x4E;
    else if (action == "prev") r.keys[0] = 0x4B;
    else if (action == "start") r.keys[0] = 0x3E;
    else if (action == "stop") r.keys[0] = 0x29;
    else if (action == "black") r.keys[0] = 0x05;
    return r;
}
HidReportMouse hid_tiktok_like(bool press) {
    HidReportMouse m;
    m.buttons = press ? 1 : 0; // caller sends press/release twice (double-click)
    return m;
}
HidReportMouse hid_tiktok_scroll(int dir) {
    HidReportMouse m;
    m.wheel = dir > 0 ? 1 : -1;
    return m;
}
HidReportConsumer hid_tiktok_volume(bool up) {
    HidReportConsumer c;
    c.usage = up ? 0xE9 : 0xEA; // Consumer: Volume Increment/Decrement
    return c;
}
bool MouseClicker::due(uint32_t now_ms, uint32_t started_ms) const {
    if (interval_ms == 0) return false;
    return (now_ms - started_ms) >= (clicks_done + 1) * interval_ms;
}
HidReportMouse MouseClicker::click_report(bool press) {
    HidReportMouse m;
    m.buttons = press ? 1 : 0;
    if (press) ++clicks_done;
    return m;
}

// ---------------------------------------------------------------- M662
bool sentry_plan(int a, int b, int c, std::vector<DialStep> &steps, std::string &err) {
    if (a < 0 || a > 99 || b < 0 || b > 99 || c < 0 || c > 99) {
        err = "combination numbers are 0-99";
        return false;
    }
    steps.clear();
    // Sentry/group-2 style opening sequence: 4 turns CW clearing,
    // then CW to a... standard 3-number dialer pattern: clear with
    // full turns, land numbers alternating direction.
    steps.push_back({a, +1, 4}); // clear + first number (CW)
    steps.push_back({b, -1, 2}); // CCW past once, land second
    steps.push_back({c, +1, 1}); // CW directly to third
    steps.push_back({0, -1, 0}); // CCW to stop / open
    return true;
}
bool SentryBrute::next(int &oa, int &ob, int &oc) {
    if (a > 99) return false;
    oa = a; ob = b; oc = c;
    ++tried;
    if (++c > 99) { c = 0; if (++b > 99) { b = 0; ++a; } }
    return true;
}

} // namespace ctf
