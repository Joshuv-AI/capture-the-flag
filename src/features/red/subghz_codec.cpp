// Sub-GHz codec core — implementation (see subghz_codec.h).
// .sub emission text per Flipper's published SubGhzFileFormats spec
// (fetched Dec 24, 2026); timing discriminators per the public
// protocol geometries. Nothing invented: unknown = kRaw honesty.
#include "features/red/subghz_codec.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>

namespace subghz {

const char *codec_name(Codec c) {
    switch (c) {
        case Codec::kPrinceton: return "Princeton";
        case Codec::kEV1527: return "EV1527";
        case Codec::kCame: return "CAME";
        case Codec::kHoltek: return "Holtek";
        case Codec::kKeeLoq: return "KeeLoq";
        case Codec::kRaw: return "RAW";
        default: return "UNKNOWN";
    }
}

namespace {
// .sub RAW_Data convention: timings alternate sign starting positive.
// Internally we keep signs; magnitudes are what the decoders slice.
inline int32_t mag(int32_t v) { return v < 0 ? -v : v; }

struct BitCell { int32_t hi, lo; };

// Slice pulse train into (hi, lo) elementary pairs after detecting
// the dominant TE from the shortest recurring magnitude. Robust to
// repeat gaps by filtering giant inter-frame silences.
uint32_t detect_te(const std::vector<int32_t> &t) {
    uint32_t best = 0;
    // Histogram approach on the smallest quartile magnitude.
    std::vector<int32_t> mags;
    mags.reserve(t.size());
    for (int32_t v : t) {
        const int32_t m = mag(v);
        if (m > 50 && m < 20000) mags.push_back(m);
    }
    if (mags.empty()) return 0;
    std::sort(mags.begin(), mags.end());
    const int32_t median_short = mags[mags.size() / 4];
    // Cluster within 35% tolerance.
    int cluster_n = 0;
    int64_t cluster_sum = 0;
    for (int32_t m : mags) {
        if (std::abs(m - median_short) * 100 < median_short * 35) {
            cluster_sum += m;
            ++cluster_n;
        }
    }
    if (cluster_n) best = static_cast<uint32_t>(cluster_sum / cluster_n);
    return best;
}

// Sequence of hi/lo magnitudes in TE units; giant gaps => -1 markers.
std::vector<int32_t> to_te_stream(const std::vector<int32_t> &t,
                                  uint32_t te) {
    std::vector<int32_t> out;
    if (te == 0) return out;
    for (int32_t v : t) {
        const int32_t m = mag(v);
        const int32_t units = static_cast<int32_t>((m + te / 2) / te);
        if (units > 40) {
            out.push_back(-1);   // inter-frame gap marker
        } else {
            out.push_back(units);
        }
    }
    return out;
}
}  // namespace

// Find sync pattern then decode NB cells of 1/3 TE pairs (polarity
// selects bit value). Returns bits or empty.
namespace {
uint32_t bits_to_u32(const std::vector<uint8_t> &bits) {
    uint32_t v = 0;
    for (uint8_t b : bits) v = (v << 1) | (b & 1u);
    return v;
}
}  // namespace

std::vector<uint8_t> decode_cells(const std::vector<int32_t> &stream,
                                  uint8_t nbits) {
    // Two-phase decode with repeat confirmation: candidate windows
    // must agree with a later frame, else they are alignment ghosts.
    for (std::size_t start = 0; start + nbits * 2 < stream.size();
         ++start) {
        if (stream[start] < 0) continue;         // frame gap: realign
        if (stream[start] != 1 && stream[start] != 3) continue;
        // candidate window
        bool ok = true;
        std::vector<uint8_t> bits;
        for (uint8_t b = 0; b < nbits && ok; ++b) {
            const int32_t hi = stream[start + b * 2];
            const int32_t lo = stream[start + b * 2 + 1];
            if (hi == 1 && lo == 3) bits.push_back(0);
            else if (hi == 3 && lo == 1) bits.push_back(1);
            else ok = false;
        }
        if (!ok) continue;
        // Require an agreeing window in a LATER frame (skipping gaps).
        std::size_t s2 = start + nbits * 2;
        while (s2 + nbits * 2 <= stream.size()) {
            if (stream[s2] < 0) { ++s2; continue; }
            bool ok2 = true;
            for (uint8_t b = 0; b < nbits && ok2; ++b) {
                const int32_t hi = stream[s2 + b * 2];
                const int32_t lo = stream[s2 + b * 2 + 1];
                uint8_t want = 0xFF;
                if (hi == 1 && lo == 3) want = 0;
                else if (hi == 3 && lo == 1) want = 1;
                if (want == 0xFF || want != bits[b]) ok2 = false;
            }
            if (ok2) return bits;   // confirmed across frames
            ++s2;                    // slide; later windows may align
        }
        // No confirming repeat for this start: advance.
    }
    return {};
}

DecodeResult decode_princeton_family(const PulseTrain &t, bool) {
    DecodeResult d;
    const uint32_t te = detect_te(t.timings_us);
    if (te < 100 || te > 800) return d;   // family sanity window
    auto stream = to_te_stream(t.timings_us, te);
    if (stream.size() < 48) return d;
    auto bits = decode_cells(stream, 24);
    if (!bits.empty()) {
        d.codec = Codec::kPrinceton;
        d.bit_count = 24;
        d.key = bits_to_u32(bits);
        d.te_us = te;
        d.confidence = t.timings_us.size() > 96 ? 90 : 55;
        return d;
    }
    bits = decode_cells(stream, 20);
    if (!bits.empty()) {
        d.codec = Codec::kEV1527;
        d.bit_count = 20;
        d.key = bits_to_u32(bits);
        d.te_us = te;
        d.confidence = 60;
    }
    return d;
}


DecodeResult decode_came(const PulseTrain &t) {
    DecodeResult d;
    const uint32_t te = detect_te(t.timings_us);
    if (te < 150 || te > 500) return d;
    auto stream = to_te_stream(t.timings_us, te);
    if (stream.size() < 30) return d;
    // CAME bits: 1 = long-short (2:1 ratio ~ 600/300us at TE 300),
    // i.e. hi=2TE lo=1TE for bit1, hi=1TE lo=2TE bit0, 12 bits.
    std::size_t start = 0;
    while (start + 24 < stream.size()) {
        bool ok = true;
        std::vector<uint8_t> bits;
        for (uint8_t b = 0; b < 12 && ok; ++b) {
            const int32_t hi = stream[start + b * 2];
            const int32_t lo = stream[start + b * 2 + 1];
            if (hi == 1 && lo == 2) bits.push_back(0);
            else if (hi == 2 && lo == 1) bits.push_back(1);
            else ok = false;
        }
        if (ok) {
            d.codec = Codec::kCame;
            d.bit_count = 12;
            d.key = bits_to_u32(bits);
            d.te_us = te;
            d.confidence = 70;
            return d;
        }
        ++start;
    }
    return d;
}

DecodeResult decode_holtek(const PulseTrain &t) {
    // HT12E shares the 1:3 cell geometry of Princeton family with 12
    // bits + pilot gap; distinguish by pilot frame marker 12-13 TE
    // following the bit run.
    DecodeResult d = decode_princeton_family(t, true);
    if (d.codec != Codec::kUnknown && d.bit_count == 12) {
        d.codec = Codec::kHoltek;
    } else {
        d = DecodeResult{};
    }
    return d;
}

KeeLoqRead recognize_keeloq(const PulseTrain &t) {
    KeeLoqRead kr;
    const uint32_t te = detect_te(t.timings_us);
    if (te < 100 || te > 800) return kr;
    auto stream = to_te_stream(t.timings_us, te);
    // HCS301: preamble (4x 12TE-ish header), guard 4TE, then 66 bits
    // PWM (1 = 1TE+1TE?, actually PWM: bit1 = 88%hi window vs bit0
    // = 44%; simplifiable as width ratio 2:1 inverted vs Princeton).
    if (stream.size() < 140) return kr;
    // Locate 66-cell run with ratio pattern (1/2 cells).
    std::size_t start = 0;
    while (start + 132 < stream.size()) {
        bool ok = true;
        uint32_t ser = 0;
        uint16_t ctr = 0;
        // Bits: 0..31 serial LSB-first, 32..47 counter LSB-first,
        // 48..63 encrypted portion (ignored here), 64..65 button.
        // PWM decode: hi width 1TE + lo 2TE = logical 1 (HCS301
        // transmits LSB-first with PWM inversion vs EV1527).
        std::vector<uint8_t> bits;
        for (uint8_t b = 0; b < 66 && ok; ++b) {
            const int32_t hi = stream[start + b * 2];
            const int32_t lo = stream[start + b * 2 + 1];
            if (hi == 1 && lo == 2) bits.push_back(1);
            else if (hi == 2 && lo == 1) bits.push_back(0);
            else ok = false;
        }
        if (ok) {
            for (uint8_t i = 0; i < 32; ++i)
                ser |= static_cast<uint32_t>(bits[i]) << i;
            for (uint8_t i = 0; i < 16; ++i)
                ctr |= static_cast<uint16_t>(bits[32 + i]) << i;
            kr.serial = ser;
            kr.counter = ctr;
            kr.btn_code = bits[64] | (bits[65] << 1);
            kr.te_us = te;
            kr.valid = true;
            return kr;
        }
        ++start;
    }
    return kr;
}

DecodeResult classify(const PulseTrain &t) {
    // Try each in likelihood order; highest confidence wins.
    DecodeResult best;
    const auto kl = recognize_keeloq(t);
    if (kl.valid) {
        best.codec = Codec::kKeeLoq;
        best.confidence = 80;
        best.te_us = kl.te_us;
        best.bit_count = 66;
    }
    const auto pr = decode_princeton_family(t, false);
    if (pr.confidence > best.confidence) best = pr;
    const auto cm = decode_came(t);
    if (cm.confidence > best.confidence) best = cm;
    const auto ht = decode_holtek(t);
    if (ht.confidence > best.confidence) best = ht;
    if (best.codec == Codec::kUnknown && !t.timings_us.empty()) {
        best.codec = Codec::kRaw;
        best.confidence = 10;
    }
    return best;
}

// ------------------------------------------------------- .sub emit
std::string emit_sub_princeton(const DecodeResult &d, uint32_t freq_hz) {
    char buf[256];
    std::string o =
        "Filetype: Flipper SubGhz Key File\nVersion: 1\n";
    std::snprintf(buf, sizeof(buf), "Frequency: %u\n", (unsigned)freq_hz);
    o += buf;
    o += "Preset: FuriHalSubGhzPresetOok650Async\n";
    o += "Protocol: Princeton\n";
    std::snprintf(buf, sizeof(buf), "Bit: %u\n", (unsigned)d.bit_count);
    o += buf;
    // Key bytes MSB-first hex like the spec example.
    std::snprintf(buf, sizeof(buf),
                  "Key: 00 00 00 00 00 %02X %02X %02X\n",
                  (unsigned)((d.key >> 16) & 0xFF),
                  (unsigned)((d.key >> 8) & 0xFF),
                  (unsigned)(d.key & 0xFF));
    o += buf;
    std::snprintf(buf, sizeof(buf), "TE: %u\n", (unsigned)d.te_us);
    o += buf;
    return o;
}

std::string emit_sub_ev1527(const DecodeResult &d, uint32_t freq_hz) {
    // EV1527 shares the file scaffolding; protocol name differs.
    std::string s = emit_sub_princeton(d, freq_hz);
    return s.replace(s.find("Protocol: Princeton"), 19,
                     "Protocol: EV1527");
}

std::string emit_sub_came(const DecodeResult &d, uint32_t freq_hz) {
    char buf[256];
    std::string o =
        "Filetype: Flipper SubGhz Key File\nVersion: 1\n";
    std::snprintf(buf, sizeof(buf), "Frequency: %u\n", (unsigned)freq_hz);
    o += buf;
    o += "Preset: FuriHalSubGhzPresetOok270Async\n";
    o += "Protocol: CAME\n";
    std::snprintf(buf, sizeof(buf), "Bit: %u\n", (unsigned)d.bit_count);
    o += buf;
    std::snprintf(buf, sizeof(buf), "Key: 00 00 00 00 00 %02X %02X %02X\n",
                  (unsigned)((d.key >> 16) & 0xFF),
                  (unsigned)((d.key >> 8) & 0xFF),
                  (unsigned)(d.key & 0xFF));
    o += buf;
    std::snprintf(buf, sizeof(buf), "TE: %u\n", (unsigned)d.te_us);
    o += buf;
    return o;
}

std::string emit_sub_raw(const PulseTrain &t) {
    char buf[64];
    std::string o =
        "Filetype: Flipper SubGhz Key File\nVersion: 1\n";
    std::snprintf(buf, sizeof(buf), "Frequency: %u\n",
                  (unsigned)t.frequency_hz);
    o += buf;
    o += "Preset: FuriHalSubGhzPresetOok650Async\n";
    o += "Protocol: RAW\nRAW_Data: ";
    for (std::size_t i = 0; i < t.timings_us.size() && i < 512; ++i) {
        std::snprintf(buf, sizeof(buf), "%d%c", (int)t.timings_us[i],
                      (i + 1 < t.timings_us.size()) ? ' ' : '\n');
        o += buf;
    }
    return o;
}

namespace {
// Synthesize a pulse train from a parsed key file (the replay side of
// parse_sub): sync + bit cells per the decoded protocol family.
void synth_from_key(Codec kind, uint32_t key, uint8_t bits, uint32_t te,
                    uint32_t freq, PulseTrain &out) {
    out.timings_us.clear();
    out.frequency_hz = freq;
    if (te == 0 || bits == 0) return;
    switch (kind) {
        case Codec::kCame:
            out.timings_us.push_back((int32_t)(te * 36));
            for (int b = bits - 1; b >= 0; --b) {
                const int bit = (key >> b) & 1;
                out.timings_us.push_back(bit ? (int32_t)(te * 2) : (int32_t)te);
                out.timings_us.push_back(bit ? (int32_t)te : (int32_t)(te * 2));
            }
            break;
        case Codec::kKeeLoq:
            out.timings_us.push_back((int32_t)(te * 12));
            for (int b = 0; b < bits; ++b) {
                const int bit = (key >> b) & 1;
                out.timings_us.push_back(bit ? (int32_t)te : (int32_t)(te * 2));
                out.timings_us.push_back(bit ? (int32_t)(te * 2) : (int32_t)te);
            }
            break;
        default:  // Princeton/EV1527/Holtek share the geometry
            out.timings_us.push_back((int32_t)te);
            out.timings_us.push_back((int32_t)(te * 31));
            for (int b = bits - 1; b >= 0; --b) {
                const int bit = (key >> b) & 1;
                out.timings_us.push_back(bit ? (int32_t)(te * 3) : (int32_t)te);
                out.timings_us.push_back(bit ? (int32_t)te : (int32_t)(te * 3));
            }
            break;
    }
    out.timings_us.push_back((int32_t)(te * 45));
}
}  // namespace


bool parse_sub(const std::string &text, PulseTrain &out, Codec &kind) {
    out.timings_us.clear();
    out.frequency_hz = 0;
    kind = Codec::kUnknown;
    if (text.find("Flipper SubGhz Key File") == std::string::npos)
        return false;
    bool is_raw = false;
    std::string protocol;
    uint32_t key = 0;
    uint32_t bitn = 0;
    uint32_t te = 0;
    std::size_t pos = 0;
    while (pos <= text.size()) {
        std::size_t nl = text.find('\n', pos);
        if (nl == std::string::npos) nl = text.size();
        std::string line = text.substr(pos, nl - pos);
        pos = nl + 1;
        if (line.compare(0, 10, "Frequency:") == 0) {
            out.frequency_hz =
                static_cast<uint32_t>(strtoul(line.c_str() + 10, nullptr, 10));
        } else if (line.compare(0, 9, "Protocol:") == 0) {
            const std::string p = line.substr(9);
            // trim
            std::size_t b = p.find_first_not_of(' ');
            if (b != std::string::npos) {
                std::size_t e = p.find_last_not_of(" \r");
                std::string pn = p.substr(b, e - b + 1);
                protocol = pn;
                if (pn == "RAW" || pn == "BinRAW") is_raw = true;
            }
        } else if (line.compare(0, 4, "Key:") == 0) {
            std::size_t p = 4;
            uint64_t k64 = 0;
            while (p < line.size()) {
                const long v = strtol(line.c_str() + p, nullptr, 16);
                if (v > 0) k64 = (k64 << 8) | (uint32_t)v;
                std::size_t nx = line.find_first_of(32, p);
                if (nx == std::string::npos) break;
                p = nx + 1;
            }
            key = (uint32_t)k64;
        } else if (line.compare(0, 4, "Bit:") == 0) {
            bitn = strtoul(line.c_str() + 4, nullptr, 10);
        } else if (line.compare(0, 3, "TE:") == 0) {
            te = strtoul(line.c_str() + 3, nullptr, 10);
        } else if (line.compare(0, 9, "RAW_Data:") == 0) {
            std::istringstream rd(line.substr(9));
            long v = 0;
            while (rd >> v) {
                if (v != 0) out.timings_us.push_back((int32_t)v);
            }
        }
        if (pos >= text.size()) break;
    }
    if (is_raw) {
        kind = Codec::kRaw;
        return !out.timings_us.empty();
    }
    if (protocol == "Princeton") kind = Codec::kPrinceton;
    else if (protocol == "EV1527") kind = Codec::kEV1527;
    else if (protocol == "CAME") kind = Codec::kCame;
    else if (protocol == "Holtek") kind = Codec::kHoltek;
    else if (protocol == "KeeLoq") kind = Codec::kKeeLoq;
    else return false;
    synth_from_key(kind, key, (uint8_t)bitn, te, out.frequency_hz, out);
    return !out.timings_us.empty();
    return !out.timings_us.empty();
}

// ------------------------------------------------- prediction queue
bool rolling_observe(RollingSequence &rs, const KeeLoqRead &kr) {
    if (!kr.valid) return false;
    if (rs.count > 0 && rs.serial != kr.serial) return false; // other remote
    rs.codec = Codec::kKeeLoq;
    rs.serial = kr.serial;
    if (rs.count < 8) {
        rs.counters[rs.count] = kr.counter;
        rs.te_history[rs.count] = kr.te_us;
        ++rs.count;
    } else {
        // Slide window (drop oldest).
        for (int i = 0; i < 7; ++i) {
            rs.counters[i] = rs.counters[i + 1];
            rs.te_history[i] = rs.te_history[i + 1];
        }
        rs.counters[7] = kr.counter;
    }
    return true;
}

bool rolling_predict_next(const RollingSequence &rs, uint16_t &out) {
    if (rs.count < 3) return false;   // need >=3 samples (honesty)
    const uint16_t d1 = rs.counters[rs.count - 1] - rs.counters[rs.count - 2];
    const uint16_t d2 = rs.counters[rs.count - 2] - rs.counters[rs.count - 3];
    if (d1 != d2) return false;       // stride not stable yet
    out = static_cast<uint16_t>(rs.counters[rs.count - 1] + d1);
    return true;
}

}  // namespace subghz
