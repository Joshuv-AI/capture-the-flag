// Sub-GHz codec tests: TE detection, Princeton/EV1527/CAME decode,
// KeeLoq recognition + rolling prediction, .sub round trips.
#include "features/red/subghz_codec.h"

#include <cstdio>
#include <cstring>
#include <string>

static int failures = 0;
static void expect(bool cond, const char *what) {
    if (!cond) { std::printf("FAIL: %s\n", what); ++failures; }
    else std::printf("ok: %s\n", what);
}

using namespace subghz;

namespace {
// Synthesize a Princeton waveform: sync (1TE hi, 31TE lo) then 24
// bit cells (0 = 1hi/3lo, 1 = 3hi/1lo), then inter-frame silence.
PulseTrain synth_princeton(uint32_t key, uint32_t te, int repeats) {
    PulseTrain t;
    t.frequency_hz = 433920000;
    for (int r = 0; r < repeats; ++r) {
        t.timings_us.push_back((int32_t)te);
        t.timings_us.push_back((int32_t)(te * 31));
        for (int b = 23; b >= 0; --b) {
            const int bit = (key >> b) & 1;
            t.timings_us.push_back(bit ? (int32_t)(te * 3) : (int32_t)te);
            t.timings_us.push_back(bit ? (int32_t)te : (int32_t)(te * 3));
        }
        t.timings_us.push_back((int32_t)(te * 45));  // frame gap
    }
    return t;
}
}  // namespace

int main() {
    // ---- Princeton decode round trip
    {
        const uint32_t key = 0x0095D5D4 & 0xFFFFFF;
        auto t = synth_princeton(key, 400, 3);
        auto d = classify(t);
        expect(d.codec == Codec::kPrinceton, "classified Princeton");
        expect(d.bit_count == 24, "24 bits");
        expect(d.key == key, "key extracted exactly");
        expect(d.te_us >= 380 && d.te_us <= 420, "TE measured ~400");
        expect(d.confidence >= 80, "3 repeats = high confidence");

        // .sub emission per Flipper spec + reparse.
        auto sub = emit_sub_princeton(d, 433920000);
        expect(sub.find("Filetype: Flipper SubGhz Key File") ==
                   std::string::npos ? false : true,
               "sub header present");
        expect(sub.find("Protocol: Princeton") != std::string::npos,
               "princeton protocol line");
        expect(sub.find("Preset: FuriHalSubGhzPresetOok650Async") !=
                   std::string::npos,
               "ook650 preset (spec default)");
        PulseTrain back;
        Codec kind;
        expect(parse_sub(sub, back, kind), "sub reparses");
        expect(back.frequency_hz == 433920000, "frequency survives");
    }
    {
        // Distinct key differs.
        auto t1 = synth_princeton(0x0095D5D4 & 0xFFFFFF, 400, 2);
        auto t2 = synth_princeton(0x00123456, 400, 2);
        auto d1 = classify(t1);
        auto d2 = classify(t2);
        expect(d1.key != d2.key, "different remotes decode differently");
    }

    // ---- EV1527 (20-bit variant)
    {
        PulseTrain t;
        t.frequency_hz = 433920000;
        const uint32_t key = 0x000ABCDE & 0xFFFFF;
        const uint32_t te = 350;
        for (int r = 0; r < 3; ++r) {
            t.timings_us.push_back((int32_t)(te * 4));
            t.timings_us.push_back((int32_t)(te * 120));
            for (int b = 19; b >= 0; --b) {
                const int bit = (key >> b) & 1;
                t.timings_us.push_back(bit ? (int32_t)(te * 3) : (int32_t)te);
                t.timings_us.push_back(bit ? (int32_t)te : (int32_t)(te * 3));
            }
            t.timings_us.push_back((int32_t)(te * 45));
        }
        auto d = classify(t);
        expect(d.codec == Codec::kEV1527, "20-bit classed EV1527");
        expect(d.key == key, "ev key exact");
        auto s = emit_sub_ev1527(d, 433920000);
        expect(s.find("Protocol: EV1527") != std::string::npos,
               "ev1527 protocol emitted");
    }

    // ---- CAME 12-bit
    {
        PulseTrain t;
        t.frequency_hz = 433920000;
        const uint32_t key = 0x00000ABC;
        const uint32_t te = 285;
        for (int r = 0; r < 3; ++r) {
            t.timings_us.push_back((int32_t)(te * 36));  // pilot gap
            for (int b = 11; b >= 0; --b) {
                const int bit = (key >> b) & 1;
                t.timings_us.push_back(bit ? (int32_t)(te * 2) : (int32_t)te);
                t.timings_us.push_back(bit ? (int32_t)te : (int32_t)(te * 2));
            }
            t.timings_us.push_back((int32_t)(te * 40));
        }
        auto d = classify(t);
        expect(d.codec == Codec::kCame, "came classified");
        expect(d.bit_count == 12, "12 bits");
        expect((d.key & 0xFFF) == (key & 0xFFF), "came key");
        auto s = emit_sub_came(d, 433920000);
        expect(s.find("Protocol: CAME") != std::string::npos &&
                   s.find("Ook270Async") != std::string::npos,
               "came sub with ook270 preset");
    }

    // ---- KeeLoq recognize + rolling prediction
    {
        // Synthesize an HCS301-ish PWM stream: 66 bits, LSB-first.
        const uint32_t serial = 0x00112233;
        const uint16_t counter = 0x0042;
        PulseTrain t;
        t.frequency_hz = 433920000;
        const uint32_t te = 400;
        for (int r = 0; r < 3; ++r) {
            t.timings_us.push_back((int32_t)(te * 12));  // header
            for (int b = 0; b < 66; ++b) {
                int bit;
                if (b < 32) bit = (serial >> b) & 1;
                else if (b < 48) bit = (counter >> (b - 32)) & 1;
                else bit = (b == 64) ? 1 : 0;
                t.timings_us.push_back(bit ? (int32_t)te : (int32_t)(te * 2));
                t.timings_us.push_back(bit ? (int32_t)(te * 2) : (int32_t)te);
            }
            t.timings_us.push_back((int32_t)(te * 45));
        }
        auto kr = recognize_keeloq(t);
        expect(kr.valid, "keeloq recognized");
        expect(kr.serial == serial, "serial LSB-first exact");
        expect(kr.counter == counter, "counter exact");
        expect(kr.btn_code == 1, "button bits");

        // Rolling sequence: three presses, stride +1 -> predictable.
        RollingSequence rs{};
        for (uint16_t c = 0x0042; c <= 0x0044; ++c) {
            PulseTrain tt = t;
            // regenerate with new counter
            tt.timings_us.clear();
            for (int rep = 0; rep < 3; ++rep) {
                tt.timings_us.push_back((int32_t)(te * 12));
                for (int b = 0; b < 66; ++b) {
                    int bit;
                    if (b < 32) bit = (serial >> b) & 1;
                    else if (b < 48) bit = (c >> (b - 32)) & 1;
                    else bit = (b == 64) ? 1 : 0;
                    tt.timings_us.push_back(bit ? (int32_t)te : (int32_t)(te * 2));
                    tt.timings_us.push_back(bit ? (int32_t)(te * 2) : (int32_t)te);
                }
                tt.timings_us.push_back((int32_t)(te * 45));
            }
            auto k2 = recognize_keeloq(tt);
            rolling_observe(rs, k2);
        }
        expect(rs.count == 3, "three observations");
        uint16_t next = 0;
        expect(rolling_predict_next(rs, next), "stride stabilized");
        expect(next == 0x0045, "predicted next counter 0x0045");
        // Under-sampled honesty: fresh sequence with 1 press.
        RollingSequence rs2{};
        rolling_observe(rs2, kr);
        uint16_t junk;
        expect(!rolling_predict_next(rs2, junk),
               "prediction refuses below 3 samples");
    }

    // ---- RAW emission + honesty on noise
    {
        PulseTrain noise;
        noise.frequency_hz = 315000000;
        noise.timings_us = {300, -300, 9000, -300, 400, -12000, 350, -350};
        auto d = classify(noise);
        expect(d.codec == Codec::kRaw, "noise stays raw (no invention)");
        auto s = emit_sub_raw(noise);
        expect(s.find("Protocol: RAW") != std::string::npos &&
                   s.find("315000000") != std::string::npos,
               "raw sub emitted verbatim");
        PulseTrain back;
        Codec kind;
        expect(parse_sub(s, back, kind) && kind == Codec::kRaw,
               "raw reparses as raw");
        expect(back.timings_us.size() == noise.timings_us.size(),
               "timings preserved count");
    }

    // ---- foreign .sub refusal
    {
        PulseTrain pt;
        Codec kk;
        expect(!parse_sub("Random text file", pt, kk), "garbage refused");
    }

    if (failures == 0) std::printf("SUBGHZ_CODEC: ALL OK\n");
    else std::printf("SUBGHZ_CODEC: %d CHECK(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
