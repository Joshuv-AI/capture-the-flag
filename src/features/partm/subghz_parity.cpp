#include "subghz_parity.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace ctf {

namespace {
uint64_t bits_to_u64(const std::vector<uint8_t> &b, size_t off, int n) {
    uint64_t v = 0;
    for (int i = 0; i < n && off + i < b.size(); ++i) v = (v << 1) | (b[off + i] & 1u);
    return v;
}
uint16_t crc16_modbus(const uint8_t *d, size_t n) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < n; ++i) {
        crc ^= d[i];
        for (int k = 0; k < 8; ++k)
            crc = (crc & 1) ? (uint16_t)((crc >> 1) ^ 0xA001) : (uint16_t)(crc >> 1);
    }
    return crc;
}
} // namespace

// ---------------------------------------------------------------- M646
FreqPeak freq_analyzer_peak(const std::vector<FreqSample> &samples,
                            int noise_floor_dbm, int min_rise_db) {
    FreqPeak p{0, 0, false};
    for (const auto &s : samples) {
        if (!p.present || s.rssi_dbm > p.rssi_dbm) {
            p.freq_hz = s.freq_hz;
            p.rssi_dbm = s.rssi_dbm;
            p.present = true;
        }
    }
    if (p.present && p.rssi_dbm < noise_floor_dbm + min_rise_db) p.present = false;
    return p;
}

// ---------------------------------------------------------------- Keeloq
uint32_t keeloq_encrypt(uint32_t plain, uint64_t key) {
    uint32_t x = plain;
    for (int i = 0; i < 528; ++i) {
        int idx = (int)((x >> 1) & 1) | (int)(((x >> 9) & 1) << 1) |
                  (int)(((x >> 20) & 1) << 2) | (int)(((x >> 26) & 1) << 3) |
                  (int)(((x >> 31) & 1) << 4);
        int nlf = (int)((0x3A5C742Eu >> idx) & 1u);
        int kbit = (int)((key >> (i % 64)) & 1u);
        int nb = (int)((x >> 16) & 1) ^ (int)(x & 1) ^ nlf ^ kbit;
        x = (x >> 1) | ((uint32_t)nb << 31);
    }
    return x;
}
uint32_t keeloq_decrypt(uint32_t crypt, uint64_t key) {
    uint32_t x = crypt;
    for (int i = 527; i >= 0; --i) {
        int nb = (int)((x >> 31) & 1); // the bit this round inserted
        // Pre-shift state: bits 1..31 are x's bits 0..30 shifted up;
        // bit 0 is the only unknown and no NLF tap reads it.
        uint32_t pre = (x << 1);
        int idx = (int)((pre >> 1) & 1) | (int)(((pre >> 9) & 1) << 1) |
                  (int)(((pre >> 20) & 1) << 2) | (int)(((pre >> 26) & 1) << 3) |
                  (int)(((pre >> 31) & 1) << 4);
        int nlf = (int)((0x3A5C742Eu >> idx) & 1u);
        int kbit = (int)((key >> (i % 64)) & 1u);
        int bit0 = nb ^ (int)((pre >> 16) & 1) ^ nlf ^ kbit;
        x = pre | (uint32_t)bit0;
    }
    return x;
}
bool keeloq_frame_build(uint64_t key, uint32_t serial, uint16_t counter,
                        uint8_t button, uint64_t &frame_out) {
    uint32_t hop_plain = (uint32_t)counter | ((uint32_t)(button & 0xF) << 28) |
                         ((serial & 0x3) << 16); // discrimination bits
    uint32_t enc = keeloq_encrypt(hop_plain, key);
    uint64_t fixed = (serial & 0x0FFFFFFFULL) | ((uint64_t)(button & 0xF) << 28);
    frame_out = ((uint64_t)enc << 32) | fixed;
    return true;
}
bool keeloq_frame_parse(uint64_t frame, uint64_t key, uint32_t &serial,
                        uint16_t &counter, uint8_t &button) {
    uint32_t enc = (uint32_t)(frame >> 32);
    uint32_t fixed = (uint32_t)(frame & 0xFFFFFFFFu);
    uint32_t plain = keeloq_decrypt(enc, key);
    serial = fixed & 0x0FFFFFFF;
    button = (uint8_t)((fixed >> 28) & 0xF);
    counter = (uint16_t)(plain & 0xFFFF);
    // Consistency: button in encrypted half must match fixed half.
    return ((plain >> 28) & 0xF) == button;
}

// ---------------------------------------------------------------- M647
namespace {
const char *kManualProtocols[] = {"Gate TX", "Nice Flo", "CAME", "DoorHan",
                                  "Keeloq", "Security+", "FAAC SLH"};
}
int subghz_manual_protocol_count() { return 7; }
const char *subghz_manual_protocol_at(int i) {
    if (i < 0 || i >= 7) return "";
    return kManualProtocols[i];
}
bool subghz_key_build(const SubghzKeySpec &spec, SubFile &out, std::string &err) {
    out = SubFile{};
    out.protocol = spec.protocol;
    out.frequency = 433920000;
    char hex[40];
    if (spec.protocol == "CAME") {
        out.bit = 12;
        out.te = 320;
        std::snprintf(hex, sizeof hex, "%03llX", (unsigned long long)(spec.key & 0xFFF));
    } else if (spec.protocol == "Nice Flo") {
        out.bit = 12;
        out.te = 700;
        std::snprintf(hex, sizeof hex, "%03llX", (unsigned long long)(spec.key & 0xFFF));
    } else if (spec.protocol == "Gate TX") {
        out.bit = 12;
        out.te = 300;
        std::snprintf(hex, sizeof hex, "%03llX", (unsigned long long)(spec.key & 0xFFF));
    } else if (spec.protocol == "DoorHan" || spec.protocol == "Keeloq") {
        uint64_t frame;
        uint64_t k = spec.learn_key ? spec.learn_key : spec.key;
        keeloq_frame_build(k, (uint32_t)spec.key, (uint16_t)spec.counter,
                           spec.button, frame);
        out.bit = 64;
        out.te = 400;
        std::snprintf(hex, sizeof hex, "%016llX", (unsigned long long)frame);
    } else if (spec.protocol == "FAAC SLH") {
        // Seed-driven: the transmitted block is Keeloq(seed) advanced
        // by the counter - the seed entry path the matrix names.
        uint32_t block = keeloq_encrypt(spec.counter, spec.seed);
        out.bit = 64;
        out.te = 460;
        std::snprintf(hex, sizeof hex, "%08X%08llX", block,
                      (unsigned long long)(spec.key & 0xFFFFFFFFULL));
    } else if (spec.protocol == "Security+") {
        // Security+ frame fields: fixed code + rolling counter packed
        // into the 64-bit key field (2.0 uses 128-bit on air; the
        // saved-key model here is the v1 64-bit shape, labeled in UI).
        uint64_t packed = (spec.key & 0xFFFFFFFFULL) |
                          ((uint64_t)spec.counter << 32) |
                          ((uint64_t)(spec.button & 0x3) << 56);
        out.bit = 64;
        out.te = 350;
        std::snprintf(hex, sizeof hex, "%016llX", (unsigned long long)packed);
    } else {
        err = "unknown protocol for add-manually";
        return false;
    }
    out.key_hex = hex;
    return true;
}

// ---------------------------------------------------------------- M648
namespace {
const char *kWeatherProtocols[] = {"Nexus-TH", "Oregon", "Acurite", "Ambient Weather",
                                   "LaCrosse", "GT-WT03", "inFactory", "Solight TE44",
                                   "Vevor", "Bresser"};
}
int weather_protocol_count() { return 10; }
const char *weather_protocol_at(int i) {
    if (i < 0 || i >= 10) return "";
    return kWeatherProtocols[i];
}
WeatherReading weather_decode(const std::string &protocol,
                              const std::vector<uint8_t> &bits) {
    WeatherReading r;
    r.protocol = protocol;
    if (protocol == "Nexus-TH") {
        // 36 bits: ID(8) battery(1) tx(1) channel(2) temp(12, signed,
        // 0.1C units) humidity(8, with constant 4-bit separator).
        if (bits.size() < 36) return r;
        r.sensor_id = (int)bits_to_u64(bits, 0, 8);
        r.battery_low = bits[8] == 0;
        r.channel = (int)bits_to_u64(bits, 10, 2) + 1;
        int raw = (int)bits_to_u64(bits, 12, 12);
        if (raw & 0x800) raw -= 0x1000;
        r.temp_c = raw / 10.0;
        r.humidity_pct = (int)bits_to_u64(bits, 28, 8);
        r.valid = true;
        return r;
    }
    if (protocol == "Oregon") {
        // Oregon Scientific v2/v3 nibble frames: sensor type in the
        // first 16 bits; THGR228-class layout carries temp BCD in
        // nibbles 10-12 and humidity in nibbles 16-17 (LSN-first
        // nibbles on air; modeled MSB-first here per the pool docs).
        if (bits.size() < 80) return r;
        auto nib = [&](int i) { return (int)bits_to_u64(bits, i * 4, 4); };
        r.sensor_id = (int)bits_to_u64(bits, 0, 16);
        r.channel = nib(5) == 0 ? 1 : nib(5);
        int t = nib(12) * 100 + nib(11) * 10 + nib(10);
        r.temp_c = t / 10.0;
        if (nib(15) & 0x8) r.temp_c = -r.temp_c;
        r.humidity_pct = nib(17) * 10 + nib(16);
        // Checksum: sum of nibbles 0..18 low byte == nibbles 19-20.
        int sum = 0;
        for (int i = 0; i <= 18; ++i) sum += nib(i);
        int chk = nib(20) * 16 + nib(19);
        r.valid = ((sum & 0xFF) == chk);
        return r;
    }
    if (protocol == "Acurite") {
        // Acurite 592TXR-class: 7 bytes, byte parity; message type in
        // byte 2 high nibble (8 = temp/humidity), temp is
        // ((b4&0x0F)<<7 | b5&0x7F) offset, humidity b6&0x7F.
        if (bits.size() < 56) return r;
        uint8_t by[7];
        for (int i = 0; i < 7; ++i) by[i] = (uint8_t)bits_to_u64(bits, i * 8, 8);
        for (int i = 0; i < 7; ++i) {
            int p = 0;
            for (int k = 0; k < 7; ++k) p ^= (by[i] >> k) & 1;
            if (((by[i] >> 7) & 1) != p) return r; // parity fail
        }
        r.sensor_id = by[0] & 0x3F;
        r.channel = ((by[1] >> 6) & 0x3);
        if (((by[2] >> 4) & 0xF) != 8) return r;
        int traw = ((by[4] & 0x0F) << 7) | (by[5] & 0x7F);
        // Sensor reports Fahrenheit x10 with a 1000 offset.
        r.temp_c = ((traw - 1000) / 10.0 - 32.0) * 5.0 / 9.0;
        r.humidity_pct = by[6] & 0x7F;
        r.valid = true;
        return r;
    }
    // Remaining registry protocols: frame-shape known, field layout
    // not public in the pool sources - report the ID field only where
    // the first byte is a documented device id, else invalid. No
    // invented readings.
    if (bits.size() >= 8) r.sensor_id = (int)bits_to_u64(bits, 0, 8);
    r.valid = false;
    return r;
}

// ---------------------------------------------------------------- M649
bool SubRemote::set_slot(int slot, const std::string &path, std::string &err) {
    if (slot < 0 || slot > 4) { err = "slot out of range"; return false; }
    if (path.empty() || path.find(".sub") == std::string::npos) {
        err = "slot must bind a .sub file";
        return false;
    }
    slot_path[slot] = path;
    return true;
}
std::string SubRemote::save() const {
    std::string s = "Filetype: CTF Sub-GHz Remote\nVersion: 1\n";
    char buf[300];
    for (int i = 0; i < 5; ++i) {
        std::snprintf(buf, sizeof buf, "Slot%d: %s\n", i + 1,
                      slot_path[i].empty() ? "-" : slot_path[i].c_str());
        s += buf;
    }
    return s;
}
bool SubRemote::load(const std::string &text, std::string &err) {
    for (int i = 0; i < 5; ++i) slot_path[i].clear();
    const char *p = text.c_str();
    int found = 0;
    while (*p) {
        const char *eol = std::strchr(p, '\n');
        std::string line(p, eol ? (size_t)(eol - p) : std::strlen(p));
        if (line.rfind("Slot", 0) == 0 && line.size() > 6) {
            int slot = line[4] - '1';
            std::string val = line.substr(6);
            if (!val.empty() && val[0] == ' ') val = val.substr(1);
            if (slot >= 0 && slot < 5 && val != "-") { slot_path[slot] = val; ++found; }
        }
        if (!eol) break;
        p = eol + 1;
    }
    if (found == 0) { err = "no slots in file"; return false; }
    return true;
}
int SubRemote::bound_count() const {
    int n = 0;
    for (int i = 0; i < 5; ++i) if (!slot_path[i].empty()) ++n;
    return n;
}

// ---------------------------------------------------------------- M650
bool playlist_parse(const std::string &text, std::vector<PlaylistItem> &out,
                    std::string &err) {
    out.clear();
    const char *p = text.c_str();
    while (*p) {
        const char *eol = std::strchr(p, '\n');
        std::string line(p, eol ? (size_t)(eol - p) : std::strlen(p));
        size_t b = line.find_first_not_of(" \t\r");
        if (b != std::string::npos) {
            line = line.substr(b);
            if (!line.empty() && line[0] != '#') {
                PlaylistItem it;
                size_t colon = line.rfind(':');
                // "path.sub" or "path.sub:delay_ms"
                if (colon != std::string::npos &&
                    line.find(".sub") != std::string::npos &&
                    colon > line.find(".sub")) {
                    it.path = line.substr(0, colon);
                    it.delay_ms = (uint32_t)std::strtoul(line.c_str() + colon + 1, nullptr, 10);
                } else {
                    it.path = line;
                    it.delay_ms = 250;
                }
                out.push_back(it);
            }
        }
        if (!eol) break;
        p = eol + 1;
    }
    if (out.empty()) { err = "empty playlist"; return false; }
    return true;
}
std::string playlist_write(const std::vector<PlaylistItem> &items) {
    std::string s;
    char buf[320];
    for (const auto &it : items) {
        std::snprintf(buf, sizeof buf, "%s:%u\n", it.path.c_str(), it.delay_ms);
        s += buf;
    }
    return s;
}
uint64_t playlist_total_delay_ms(const std::vector<PlaylistItem> &items) {
    uint64_t t = 0;
    for (const auto &it : items) t += it.delay_ms;
    return t;
}

// ---------------------------------------------------------------- M651
std::vector<uint8_t> chat_frame_encode(const ChatPacket &p) {
    std::vector<uint8_t> f;
    f.push_back(0xC7); // preamble/sync
    f.push_back(0x7C);
    uint8_t hdr = (uint8_t)((p.seq & 0x3F) | (p.more ? 0x80 : 0));
    f.push_back(hdr);
    f.push_back((uint8_t)p.text.size());
    for (char c : p.text) f.push_back((uint8_t)c);
    uint16_t crc = crc16_modbus(f.data(), f.size());
    f.push_back((uint8_t)(crc & 0xFF));
    f.push_back((uint8_t)(crc >> 8));
    return f;
}
bool chat_frame_decode(const std::vector<uint8_t> &frame, ChatPacket &out) {
    if (frame.size() < 6) return false;
    if (frame[0] != 0xC7 || frame[1] != 0x7C) return false;
    uint8_t len = frame[3];
    if (frame.size() != (size_t)4 + len + 2) return false;
    uint16_t crc = crc16_modbus(frame.data(), frame.size() - 2);
    uint16_t got = frame[frame.size() - 2] | ((uint16_t)frame[frame.size() - 1] << 8);
    if (crc != got) return false;
    out.seq = frame[2] & 0x3F;
    out.more = (frame[2] & 0x80) != 0;
    out.text.assign((const char *)frame.data() + 4, len);
    return true;
}
bool ChatAssembler::feed(const ChatPacket &p, std::string &complete_out) {
    if (have_seq && p.seq != expected_seq) {
        // Lost or duplicated fragment: drop the partial message
        // rather than deliver silently corrupted text.
        partial.clear();
        have_seq = false;
        return false;
    }
    partial += p.text;
    expected_seq = (uint8_t)((p.seq + 1) & 0x3F);
    have_seq = true;
    if (p.more) return false;
    complete_out = partial;
    partial.clear();
    have_seq = false;
    return true;
}

// ---------------------------------------------------------------- M652
std::string subdrive_csv_header() {
    return "ts,freq_hz,protocol,key,lat,lon,fix\n";
}
std::string subdrive_csv_line(const SubdriveRecord &r) {
    char buf[256];
    std::snprintf(buf, sizeof buf, "%u,%u,%s,%llX,%.6f,%.6f,%d\n", r.ts,
                  r.freq_hz, r.protocol.c_str(),
                  (unsigned long long)r.key, r.lat, r.lon, r.has_fix ? 1 : 0);
    return buf;
}
bool subdrive_record_accept(const SubdriveRecord &r) {
    if (r.freq_hz == 0 || r.protocol.empty()) return false;
    if (r.has_fix && (r.lat < -90 || r.lat > 90 || r.lon < -180 || r.lon > 180))
        return false;
    return true;
}

// ---------------------------------------------------------------- M653
namespace {
const char *kCounterProtocols[] = {"FAAC SLH", "BFT", "AN-Motors", "Alutech"};
}
int counter_protocol_count() { return 4; }
const char *counter_protocol_at(int i) {
    if (i < 0 || i >= 4) return "";
    return kCounterProtocols[i];
}
bool counter_edit_apply(SubFile &sub, uint16_t new_counter, CounterEdit &report,
                        std::string &err) {
    report.protocol = sub.protocol;
    // Only the registered counter-mode protocols carry their counter
    // in the low 16 bits of the saved key; editing any other saved
    // key with this layout would corrupt it, so refuse.
    bool known = false;
    for (int i = 0; i < counter_protocol_count(); ++i)
        if (sub.protocol == counter_protocol_at(i)) known = true;
    if (!known) { err = "protocol not counter-editable"; return false; }
    // The counter rides the low 16 bits of the saved key for the
    // SLH/BFT-class layouts this tool edits (documented on the rows).
    uint64_t key = 0;
    {
        char *end = nullptr;
        key = std::strtoull(sub.key_hex.c_str(), &end, 16);
        if (end == sub.key_hex.c_str()) { err = "key is not hex"; return false; }
    }
    report.old_counter = (uint16_t)(key & 0xFFFF);
    report.new_counter = new_counter;
    report.would_desync = new_counter <= report.old_counter;
    key = (key & ~0xFFFFULL) | new_counter;
    char hex[40];
    std::snprintf(hex, sizeof hex, "%0*llX", sub.bit > 32 ? 16 : 8,
                  (unsigned long long)key);
    sub.key_hex = hex;
    return true;
}

// ---------------------------------------------------------------- M654
bool nice_ocode_feed(uint64_t frame_key, uint16_t counter, NiceOcodeResult &r) {
    // O-Code frames carry the installer code in the fixed half of the
    // frame; two frames with the same fixed half and an advancing
    // counter confirm it (single-frame sightings, replays of the same
    // counter, and frames from another session stay unconfirmed).
    uint32_t fixed = (uint32_t)(frame_key & 0xFFFFFFFFu);
    r.frames_used += 1;
    if (r.have_last && r.last_fixed == fixed && counter != r.last_counter) {
        r.found = true;
        r.installer_code = (fixed >> 8) & 0xFFFFFF;
    }
    r.last_fixed = fixed;
    r.last_counter = counter;
    r.have_last = true;
    return r.found;
}
bool SecurityPinFinder::next(uint32_t &pin_out) {
    if (next_pin > 9999) return false;
    pin_out = next_pin++;
    return true;
}
bool SeedCapture::capture(uint32_t seed_value, uint16_t counter_value) {
    seed = seed_value;
    counter = counter_value;
    have_seed = true;
    return true;
}
uint32_t SeedCapture::next_block() const {
    if (!have_seed) return 0;
    return keeloq_encrypt(counter + 1, seed);
}

} // namespace ctf
