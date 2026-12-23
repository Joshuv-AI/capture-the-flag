#include "features/red/rf_toolkit.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>

// Implementation notes: pure logic only. No radio is touched in this
// file — transmit paths end at the TxQueue; the adapter-present radio
// producer is bench-owed (see the lane report).

namespace redrf {

const char *adapter_name(Adapter a) {
    switch (a) {
        case Adapter::kCc1101: return "CC1101";
        case Adapter::kNrf24: return "NRF24";
        case Adapter::kPn532: return "PN532";
        case Adapter::kChameleon: return "Chameleon Ultra";
        case Adapter::kFmTx: return "FM TX module";
        case Adapter::kIr: return "IR TX/RX";
        case Adapter::kCount: break;
    }
    return "?";
}

const char *adapter_requirement(Adapter a) {
    switch (a) {
        case Adapter::kCc1101:
            return "Needs: CC1101 on CN1 (GPIO22/27, CSn tied low, SO on GPIO35)";
        case Adapter::kNrf24:
            return "Needs: NRF24 on CN1 (GPIO22/27 + GPIO35)";
        case Adapter::kPn532:
            return "Needs: PN532 I2C on CN1 (22=SCL, 27=SDA, IRQ=GPIO35)";
        case Adapter::kChameleon:
            return "Needs: Chameleon Ultra companion (BLE/UART)";
        case Adapter::kFmTx:
            return "Needs: FM transmitter module on CN1 (GPIO22/27)";
        case Adapter::kIr:
            return "Needs: IR TX on GPIO27, IR RX on GPIO35";
        case Adapter::kCount: break;
    }
    return "";
}

ActionOutcome action_outcome(bool adapter_present) {
    return adapter_present ? ActionOutcome::kQueued : ActionOutcome::kExplainer;
}

bool TxQueue::push(const TxRequest &req) {
    if (count_ >= kCapacity) { ++dropped_; return false; }
    buf_[(head_ + count_) % kCapacity] = req;
    ++count_;
    return true;
}

bool TxQueue::pop(TxRequest &out) {
    if (count_ == 0) return false;
    out = buf_[head_];
    head_ = (head_ + 1) % kCapacity;
    --count_;
    return true;
}

// ------------------------------------------------------------ .sub --

namespace {

std::string trim(const std::string &s) {
    std::size_t b = 0, e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

bool parse_u64(const std::string &s, uint64_t &out) {
    if (s.empty()) return false;
    char *end = nullptr;
    out = std::strtoull(s.c_str(), &end, 0);
    return end != s.c_str() && *end == '\0';
}

}  // namespace

SubFile parse_sub(const std::string &text) {
    SubFile f;
    std::size_t pos = 0;
    bool saw_filetype = false;
    while (pos <= text.size()) {
        std::size_t nl = text.find('\n', pos);
        std::string line = trim(text.substr(pos, nl == std::string::npos
                                                     ? std::string::npos
                                                     : nl - pos));
        pos = (nl == std::string::npos) ? text.size() + 1 : nl + 1;
        if (line.empty() || line[0] == '#') continue;
        std::size_t colon = line.find(':');
        if (colon == std::string::npos) {
            f.error = "line without 'Key:' separator";
            return f;
        }
        const std::string key = trim(line.substr(0, colon));
        const std::string val = trim(line.substr(colon + 1));
        uint64_t num = 0;
        if (key == "Filetype") { f.filetype = val; saw_filetype = true; }
        else if (key == "Version") { if (parse_u64(val, num)) f.version = static_cast<uint32_t>(num); }
        else if (key == "Frequency") { if (parse_u64(val, num)) f.frequency = static_cast<uint32_t>(num); }
        else if (key == "Preset") { f.preset = val; }
        else if (key == "Protocol") { f.protocol = val; }
        else if (key == "Bit") { if (parse_u64(val, num)) f.bits = static_cast<int>(num); }
        else if (key == "Key") {
            // Flipper writes the key as space-separated hex bytes.
            uint64_t k = 0; bool any = false;
            std::size_t p = 0;
            while (p <= val.size()) {
                std::size_t sp = val.find(' ', p);
                std::string tok = trim(val.substr(p, sp == std::string::npos ? std::string::npos : sp - p));
                p = (sp == std::string::npos) ? val.size() + 1 : sp + 1;
                if (tok.empty()) continue;
                uint64_t byte = 0;
                if (!parse_u64("0x" + tok, byte) && !parse_u64(tok, byte)) continue;
                k = (k << 8) | (byte & 0xFF); any = true;
            }
            if (any) { f.key = k; f.has_key = true; }
        }
        else if (key == "TE") { if (parse_u64(val, num)) f.te = static_cast<int32_t>(num); }
        else if (key == "RAW_Data") {
            std::size_t p = 0;
            while (p <= val.size()) {
                std::size_t sp = val.find(' ', p);
                std::string tok = trim(val.substr(p, sp == std::string::npos ? std::string::npos : sp - p));
                p = (sp == std::string::npos) ? val.size() + 1 : sp + 1;
                if (tok.empty()) continue;
                f.raw_data.push_back(static_cast<int32_t>(std::strtol(tok.c_str(), nullptr, 10)));
            }
        }
        // Unknown keys are tolerated (forward compatibility), as in
        // the Flipper parser.
    }
    if (!saw_filetype) { f.error = "missing Filetype"; return f; }
    if (f.protocol.empty()) { f.error = "missing Protocol"; return f; }
    if (f.protocol == "RAW" && f.raw_data.empty()) {
        f.error = "RAW protocol without RAW_Data";
        return f;
    }
    f.valid = true;
    return f;
}

std::string write_sub(const SubFile &f) {
    std::string out;
    char buf[160];
    out += "Filetype: " + (f.filetype.empty()
                               ? std::string("Flipper SubGhz Key File")
                               : f.filetype) + "\n";
    std::snprintf(buf, sizeof(buf), "Version: %u\n", f.version);
    out += buf;
    std::snprintf(buf, sizeof(buf), "Frequency: %u\n", f.frequency);
    out += buf;
    if (!f.preset.empty()) out += "Preset: " + f.preset + "\n";
    out += "Protocol: " + f.protocol + "\n";
    if (f.bits > 0) {
        std::snprintf(buf, sizeof(buf), "Bit: %d\n", f.bits);
        out += buf;
    }
    if (f.has_key) {
        // Canonical Flipper form: bytes MSB-first, space-separated.
        int nbytes = 0;
        uint64_t k = f.key;
        do { ++nbytes; k >>= 8; } while (k != 0);
        if (f.bits > 0) nbytes = (f.bits + 7) / 8;
        out += "Key:";
        for (int i = nbytes - 1; i >= 0; --i) {
            std::snprintf(buf, sizeof(buf), " %02X",
                          static_cast<unsigned>((f.key >> (8 * i)) & 0xFF));
            out += buf;
        }
        out += "\n";
    }
    if (f.te > 0) {
        std::snprintf(buf, sizeof(buf), "TE: %d\n", f.te);
        out += buf;
    }
    // RAW data in lines of at most 8 timings (Flipper writer style).
    for (std::size_t i = 0; i < f.raw_data.size(); i += 8) {
        out += "RAW_Data:";
        for (std::size_t j = i; j < i + 8 && j < f.raw_data.size(); ++j) {
            std::snprintf(buf, sizeof(buf), " %d", f.raw_data[j]);
            out += buf;
        }
        out += "\n";
    }
    return out;
}

bool subghz_freq_legal(uint32_t freq_hz) {
    return (freq_hz >= 300000000u && freq_hz <= 348000000u) ||
           (freq_hz >= 387000000u && freq_hz <= 464000000u) ||
           (freq_hz >= 779000000u && freq_hz <= 928000000u);
}

std::size_t subghz_scan_plan(uint32_t *out_freqs_hz, std::size_t cap) {
    // 64 channels: 16 in 300-348, 24 in 387-464, 24 in 779-928 MHz.
    static const struct { uint32_t lo, hi; int n; } kBands[] = {
        {300000000u, 348000000u, 16},
        {387000000u, 464000000u, 24},
        {779000000u, 928000000u, 24},
    };
    std::size_t idx = 0;
    for (const auto &b : kBands) {
        for (int i = 0; i < b.n; ++i) {
            const uint32_t f = b.lo + static_cast<uint32_t>(
                (static_cast<uint64_t>(b.hi - b.lo) * i) / b.n);
            if (out_freqs_hz != nullptr && idx < cap) out_freqs_hz[idx] = f;
            ++idx;
        }
    }
    return idx;  // 64
}

const SubProtocol kSubProtocols[] = {
    {"Princeton", 24, "OOK"},       {"Nice FLO", 12, "OOK"},
    {"Nice FLOR-S", 52, "OOK"},     {"CAME", 12, "OOK"},
    {"CAME Twin", 24, "OOK"},       {"FAAC SLH", 72, "OOK/Keeloq"},
    {"Keeloq", 66, "OOK/Keeloq"},   {"Star Line", 36, "OOK/Keeloq"},
    {"Nero Sketch", 56, "OOK"},     {"Nero Radio", 57, "OOK"},
    {"IDO", 64, "OOK/Keeloq"},      {"Somfy Telis", 56, "OOK"},
    {"Somfy Keytis", 70, "OOK"},    {"Hormann HSM", 44, "FSK"},
    {"Linear", 10, "OOK"},          {"MegaCode", 24, "OOK"},
    {"Security+ 1.0", 42, "OOK"},   {"Security+ 2.0", 62, "OOK"},
    {"Dickert MAHS", 46, "FSK"},    {"Dooya", 40, "OOK"},
    {"Alutech AT-4N", 64, "OOK"},   {"Nice Smilo", 64, "OOK/Keeloq"},
    {"BFT Mitto", 64, "OOK/Keeloq"},{"Beninca", 64, "OOK/Keeloq"},
    {"Marantec", 52, "OOK"},        {"SMC5326", 25, "OOK"},
    {"Holtek", 40, "OOK"},          {"Power Smart", 53, "OOK"},
};
const std::size_t kSubProtocolCount =
    sizeof(kSubProtocols) / sizeof(kSubProtocols[0]);

const SubProtocol *sub_protocol_by_name(const char *name) {
    if (name == nullptr) return nullptr;
    for (std::size_t i = 0; i < kSubProtocolCount; ++i)
        if (std::strcmp(kSubProtocols[i].name, name) == 0)
            return &kSubProtocols[i];
    return nullptr;
}

std::string sub_decode_summary(const SubFile &f) {
    if (!f.valid) return "unparseable .sub";
    char buf[192];
    if (f.protocol == "RAW") {
        std::snprintf(buf, sizeof(buf), "RAW: %u timing(s) captured",
                      static_cast<unsigned>(f.raw_data.size()));
        return buf;
    }
    const SubProtocol *p = sub_protocol_by_name(f.protocol.c_str());
    if (p != nullptr) {
        std::snprintf(buf, sizeof(buf), "%s: %d-bit %s key file, TE %d us",
                      p->name, f.bits > 0 ? f.bits : p->typical_bits,
                      p->modulation, f.te);
    } else {
        std::snprintf(buf, sizeof(buf), "%s: %d-bit capture (decoder: generic OOK)",
                      f.protocol.c_str(), f.bits);
    }
    return buf;
}

std::vector<uint8_t> de_bruijn_sequence(unsigned bits) {
    if (bits < 1) bits = 1;
    if (bits > 12) bits = 12;
    // FKM algorithm (prefer-one generation), k=2.
    std::vector<uint8_t> seq;
    std::vector<int> a(bits * 2, 0);
    std::function<void(int, int)> db = [&](int t, int p) {
        if (t > static_cast<int>(bits)) {
            if (bits % p == 0)
                for (unsigned i = 1; i <= static_cast<unsigned>(p); ++i)
                    seq.push_back(static_cast<uint8_t>(a[i]));
            return;
        }
        a[t] = a[t - p];
        db(t + 1, p);
        for (int j = a[t - p] + 1; j < 2; ++j) {
            a[t] = j;
            db(t + 1, t);
        }
    };
    db(1, 1);
    // Linearise: append the first n-1 symbols so every window shows.
    for (unsigned i = 0; i + 1 < bits && i < seq.size(); ++i)
        seq.push_back(seq[i]);
    return seq;
}

const char *signal_library_note() {
    return "Signal library browses .sub files on SD. The upstream "
           "3,190-file pack is not shipped (provenance unperfected); "
           "add your own .sub files to /subghz on SD.";
}

bool lora_params_valid(int spreading_factor, int bandwidth_khz) {
    if (spreading_factor < 7 || spreading_factor > 12) return false;
    return bandwidth_khz == 125 || bandwidth_khz == 250 || bandwidth_khz == 500;
}

// ------------------------------------------------------------ jammer --

const char *jam_mode_name(JamMode m) {
    switch (m) {
        case JamMode::kFull: return "Jammer Full";
        case JamMode::kIntermittent: return "Jammer Intermittent (PWM)";
        case JamMode::kNrf24: return "NRF24 Jammer";
        case JamMode::kProtokill: return "Protokill";
        case JamMode::kContinuousWave: return "CW Carrier [TX:CW]";
        case JamMode::kPoisonCore: return "PoisonCore";
        case JamMode::kCount: break;
    }
    return "?";
}

Adapter jam_mode_adapter(JamMode m) {
    return (m == JamMode::kNrf24 || m == JamMode::kProtokill)
               ? Adapter::kNrf24
               : Adapter::kCc1101;
}

bool jam_config_valid(JamMode m, uint32_t freq_khz, int duty_pct) {
    if (m == JamMode::kIntermittent && (duty_pct < 1 || duty_pct > 99))
        return false;
    if (jam_mode_adapter(m) == Adapter::kNrf24)
        return freq_khz >= 2400000u && freq_khz <= 2525000u;
    return subghz_freq_legal(freq_khz * 1000u);
}

// ---------------------------------------------------------------- FM --

bool fm_freq_valid(int freq_tenths_mhz) {
    return freq_tenths_mhz >= 875 && freq_tenths_mhz <= 1080;
}

bool fm_freq_reserved(int freq_tenths_mhz) {
    return freq_tenths_mhz >= 875 && freq_tenths_mhz <= 879;
}

const char *fm_ta_note() {
    return "CR-7: Hijack Traffic Announcements was adopted with NO "
           "Blue pair. It carries its own extra hold-to-confirm; no "
           "pair is claimed.";
}

// --------------------------------------------------------------- ESB --

EsbPacket esb_parse(const uint8_t *data, std::size_t len) {
    EsbPacket p;
    if (data == nullptr || len < 6) return p;  // 5 B address + >=1 B payload
    std::memcpy(p.address, data, 5);
    p.payload.assign(data + 5, data + len);
    p.valid = true;
    if (p.payload.size() >= 2) {
        uint8_t x = 0;
        for (std::size_t i = 0; i + 1 < p.payload.size(); ++i) x ^= p.payload[i];
        p.is_mousejack = (x == p.payload.back()) && p.payload[0] <= 0x0F;
    }
    return p;
}

bool esb_is_esl(const EsbPacket &p) {
    return p.valid && !p.payload.empty() && p.payload[0] == 0xA5;
}

std::string EsbPacket::describe() const {
    if (!valid) return "invalid ESB frame";
    char buf[128];
    std::snprintf(buf, sizeof(buf),
                  "ESB %02X:%02X:%02X:%02X:%02X %u B payload%s%s",
                  address[0], address[1], address[2], address[3], address[4],
                  static_cast<unsigned>(payload.size()),
                  is_mousejack ? " MouseJack" : "",
                  esb_is_esl(*this) ? " ESL" : "");
    return buf;
}

// ---------------------------------------------------------- Remote-ID --

bool remote_id_valid(const RemoteIdFrame &f) {
    const std::size_t n = std::strlen(f.uas_id);
    if (n < 1 || n > 20) return false;
    if (f.lat < -90.0 || f.lat > 90.0 || f.lon < -180.0 || f.lon > 180.0)
        return false;
    return f.altitude_m >= -1000 && f.altitude_m <= 10000;
}

// --------------------------------------------------------------- M556 --

TierAlert fpv_tier_for_rssi(uint8_t strongest_rssi_pct) {
    if (strongest_rssi_pct >= 75) return {3, "close", 1568, 120, 400};
    if (strongest_rssi_pct >= 50) return {2, "near", 1175, 100, 800};
    if (strongest_rssi_pct >= 25) return {1, "far", 880, 80, 1600};
    return {0, "none", 0, 0, 0};
}

}  // namespace redrf
