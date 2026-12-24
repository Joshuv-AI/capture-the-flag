// Host tests: IR & Remotes integration (.ir parser, encoder dispatch)
// + Part M keys/bench additions (M655 random mode, M656 DS18S20 family
// decode, M657 TikTok like, M655/M656 adapter gate).
// Run via tests/host/run_ir_keys_tests.sh. Exit code = failures.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

#include "features/partm/keys_misc.h"
#include "features/partm/partm_common.h"
#include "features/red/ir_file.h"
#include "features/red/ir_tools.h"

using namespace ctf;
using namespace redir;

static int g_fail = 0, g_pass = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (cond) { ++g_pass; }                                         \
        else {                                                          \
            ++g_fail;                                                   \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        }                                                               \
    } while (0)

// The example file from the Flipper spec document, verbatim fields.
static const char *kSpecExample =
    "Filetype: IR signals file\n"
    "Version: 1\n"
    "#\n"
    "name: Button_1\n"
    "type: parsed\n"
    "protocol: NECext\n"
    "address: EE 87 00 00\n"
    "command: 5D A0 00 00\n"
    "#\n"
    "name: Button_2\n"
    "type: raw\n"
    "frequency: 38000\n"
    "duty_cycle: 0.330000\n"
    "data: 504 3432 502 483 500 484 510 502 502 482 501 485 509 1452 504 "
    "1458 509 1452 504 481 501 474 509 3420 503\n"
    "#\n"
    "name: Button_3\n"
    "type: parsed\n"
    "protocol: SIRC\n"
    "address: 01 00 00 00\n"
    "command: 15 00 00 00\n";

int main() {
    std::string err;
    // ------------------------------------------------------------ parse
    {
        IrFile f;
        CHECK(ir_file_parse(kSpecExample, f, err));
        CHECK(!f.library && f.signals.size() == 3);
        CHECK(f.signals[0].name == "Button_1" && !f.signals[0].raw);
        CHECK(f.signals[0].protocol == "NECext");
        CHECK(f.signals[0].address == 0x87EEu);   // EE 87 = LSB first
        CHECK(f.signals[0].command == 0xA05Du);
        CHECK(f.signals[1].raw && f.signals[1].frequency == 38000);
        CHECK(std::fabs(f.signals[1].duty_cycle - 0.33f) < 0.001f);
        CHECK(f.signals[1].data.size() == 25 && f.signals[1].data[0] == 504);
        CHECK(f.signals[2].protocol == "SIRC" && f.signals[2].command == 0x15);
        // writer round-trip
        IrFile f2;
        CHECK(ir_file_parse(ir_file_write(f), f2, err));
        CHECK(f2.signals.size() == 3 && f2.signals[0].address == 0x87EEu);
        CHECK(f2.signals[1].data == f.signals[1].data);
    }
    // library form (tv.ir head, clone-verified sample fields)
    {
        IrFile f;
        const char *lib =
            "Filetype: IR library file\nVersion: 1\n#\nname: Power\n"
            "type: parsed\nprotocol: SIRC\naddress: 01 00 00 00\n"
            "command: 15 00 00 00\n#\nname: Power\ntype: parsed\n"
            "protocol: NEC\naddress: 08 00 00 00\ncommand: 05 00 00 00\n";
        CHECK(ir_file_parse(lib, f, err));
        CHECK(f.library && f.signals.size() == 2);
    }
    // ------------------------------------------------------ rejections
    {
        IrFile f;
        CHECK(!ir_file_parse("Filetype: IR signals file\nVersion: 2\n#\n"
                             "name: X\ntype: raw\nfrequency: 38000\n"
                             "duty_cycle: 0.330000\ndata: 100 100\n",
                             f, err));  // version 2
        CHECK(!ir_file_parse("Filetype: Something else\nVersion: 1\n", f, err));
        CHECK(!ir_file_parse("Filetype: IR signals file\nVersion: 1\n#\n"
                             "name: X\ntype: parsed\nprotocol: BOGUS\n"
                             "address: 01 00 00 00\ncommand: 02 00 00 00\n",
                             f, err));  // unknown protocol
        CHECK(!ir_file_parse("Filetype: IR signals file\nVersion: 1\n#\n"
                             "name: X\ntype: parsed\nprotocol: NEC\n"
                             "address: 01 00 00\ncommand: 02 00 00 00\n",
                             f, err));  // 3-byte address
        CHECK(!ir_file_parse("Filetype: IR signals file\nVersion: 1\n#\n"
                             "name: X\ntype: raw\nfrequency: 38000\n"
                             "duty_cycle: 0.330000\ndata:\n",
                             f, err));  // empty raw data
        std::string big = "Filetype: IR signals file\nVersion: 1\n#\n";
        big += std::string(kIrFileMaxBytes, ' ');
        CHECK(!ir_file_parse(big, f, err));  // over 512 KiB cap
        std::string raw = "Filetype: IR signals file\nVersion: 1\n#\n"
                          "name: X\ntype: raw\nfrequency: 38000\n"
                          "duty_cycle: 0.330000\ndata:";
        for (int i = 0; i < 1025; ++i) raw += " 100";
        raw += "\n";
        CHECK(!ir_file_parse(raw, f, err));  // >1024 timings
    }
    // ------------------------------------------------------------ encode
    {
        IrFile f;
        CHECK(ir_file_parse(kSpecExample, f, err));
        Timings t;
        // NECext: 16-bit address must survive (not the 8-bit NEC path)
        CHECK(ir_signal_encodable(f.signals[0]));
        CHECK(ir_signal_encode(f.signals[0], t));
        CHECK(t == ir_encode_nec_ext(0x87EE, 0x5D));
        CHECK(t != ir_encode_nec(0xEE, 0x5D));
        // raw copies through
        CHECK(ir_signal_encode(f.signals[1], t));
        CHECK(t == f.signals[1].data);
        // SIRC
        CHECK(ir_signal_encode(f.signals[2], t));
        CHECK(t == ir_encode_sirc(0x01, 0x15, 12));
        // NEC from a parsed signal round-trips through ir_identify
        IrSignal nec;
        nec.name = "P"; nec.protocol = "NEC"; nec.address = 0x04; nec.command = 0x08;
        CHECK(ir_signal_encode(nec, t));
        IrDecode d = ir_identify(t);
        CHECK(d.valid && d.protocol == "NEC" && d.address == 0x04 && d.command == 0x08);
        // parse-only protocols: stored, honestly not encodable
        IrSignal kasei;
        kasei.name = "K"; kasei.protocol = "Kaseikyo";
        kasei.address = 0x1234; kasei.command = 0x56;
        CHECK(ir_protocol_known("Kaseikyo"));
        CHECK(!ir_signal_encodable(kasei));
        CHECK(!ir_signal_encode(kasei, t) && t.empty());
    }
    // ------------------------------------------------------------ RC6/RC5X
    {
        Timings t = ir_encode_rc6(0x04, 0x0C);
        CHECK(t.size() > 10 && t[0] == 2666 && t[1] == 889);
        uint32_t total = 0;
        for (uint32_t v : t) total += v;
        // leader 3555 + 21 bits * 888 (toggle counts double: 22 bit-times)
        CHECK(total == 2666 + 889 + 22 * 888);
        Timings tg = ir_encode_rc6(0x04, 0x0C, true);
        CHECK(tg != t);  // toggle changes the train
        CHECK(ir_encode_rc5x(0x00, 0x40) != ir_encode_rc5(0x00, 0x00));
        IrSignal rc6;
        rc6.name = "R"; rc6.protocol = "RC6"; rc6.address = 4; rc6.command = 0x0C;
        Timings enc;
        CHECK(ir_signal_encode(rc6, enc) && enc == t);
    }
    // ------------------------------------------------------ M655 random
    {
        IbuttonFuzzer a, b;
        a.seed = 42; b.seed = 42;
        IbuttonKey ka, kb;
        for (int i = 0; i < 4; ++i) {
            CHECK(a.next_random(ka));
            CHECK(b.next_random(kb));
            CHECK(ka.valid() && ka.to_string() == kb.to_string());
        }
        IbuttonFuzzer c;
        c.seed = 7;
        IbuttonKey kc;
        CHECK(c.next_random(kc) && kc.to_string() != ka.to_string());
    }
    // ------------------------------------------------- M656 DS18S20 fam
    {
        // DS18S20: raw 0x32 (25.0 C in 0.5 steps), remain 0, per-C 16
        uint8_t scratch[9] = {0x32, 0x00, 0x4B, 0x46, 0xFF, 0xFF, 0, 16, 0};
        scratch[8] = crc8_maxim(scratch, 8);
        TempReading tr;
        CHECK(ds18x20_decode_family(scratch, 0x10, tr));
        CHECK(std::fabs(tr.temp_c - 25.75) < 0.01);  // 25 - .25 + 16/16
        // non-S20 family falls through to the /16 form
        uint8_t s2[9] = {0x91, 0x01, 0x4B, 0x46, 0x7F, 0xFF, 0x00, 0x10, 0};
        s2[8] = crc8_maxim(s2, 8);
        CHECK(ds18x20_decode_family(s2, 0x28, tr));
        CHECK(std::fabs(tr.temp_c - 25.0625) < 0.01);
        s2[0] ^= 1;
        CHECK(!ds18x20_decode_family(s2, 0x28, tr));  // CRC still enforced
    }
    // ------------------------------------------------------- M657 like
    {
        CHECK(hid_tiktok_like(true).buttons == 1);
        CHECK(hid_tiktok_like(false).buttons == 0);
    }
    // ------------------------------------------- adapter gate (M655/656)
    {
        partm_adapters_set(AdapterState{});
        GateView g = partm_gate(AdapterKind::kOneWire);
        CHECK(g.visible && !g.live);
        CHECK(std::strcmp(g.label, "needs a 1-Wire sensor") == 0 ||
              std::strstr(g.label, "1-Wire") != nullptr);
        AdapterState s;
        s.present[(int)AdapterKind::kOneWire] = true;
        partm_adapters_set(s);
        GateView g2 = partm_gate(AdapterKind::kOneWire);
        CHECK(g2.live && g2.label == nullptr);
        partm_adapters_set(AdapterState{});
    }
    std::printf("ir_keys_tests: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail;
}
