// Host tests for Lane 5 (Part M, Flipper parity M635-M671) pure logic.
// Exit code = number of failures. Run via tests/host/run_partm_tests.sh.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "features/partm/apps_parity.h"
#include "features/partm/keys_misc.h"
#include "features/partm/lfrfid.h"
#include "features/partm/nfc_parity.h"
#include "features/partm/partm_common.h"
#include "features/partm/subghz_parity.h"

using namespace ctf;

static int g_fail = 0;
static int g_pass = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (cond) { ++g_pass; }                                         \
        else {                                                          \
            ++g_fail;                                                   \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        }                                                               \
    } while (0)

static bool approx(double a, double b, double eps = 0.051) {
    return std::fabs(a - b) < eps;
}

int main() {
    // ------------------------------------------------------------ common
    {
        AdapterState s;
        s.present[(int)AdapterKind::kSubGhz] = true;
        partm_adapters_set(s);
        CHECK(partm_adapter_present(AdapterKind::kSubGhz));
        GateView g = partm_gate(AdapterKind::kLfRfid);
        CHECK(g.visible && !g.live);
        CHECK(std::strcmp(g.label, "needs an LF RFID sensor") == 0);
        GateView g2 = partm_gate(AdapterKind::kSubGhz);
        CHECK(g2.live && g2.label == nullptr);
        // M638-M642 gate kind + M652 dual-gate kinds (Sub-GHz + GPS):
        // each kind gates independently with a general-words label.
        GateView gn = partm_gate(AdapterKind::kNfc);
        CHECK(gn.visible && !gn.live);
        CHECK(std::strcmp(gn.label, "needs an NFC sensor") == 0);
        GateView gg = partm_gate(AdapterKind::kGps);
        CHECK(gg.visible && !gg.live);
        CHECK(std::strcmp(gg.label, "needs a GPS sensor") == 0);
        AdapterState both;
        both.present[(int)AdapterKind::kSubGhz] = true;
        both.present[(int)AdapterKind::kGps] = true;
        partm_adapters_set(both);
        CHECK(partm_gate(AdapterKind::kSubGhz).live &&
              partm_gate(AdapterKind::kGps).live);
        partm_adapters_set(AdapterState{});
    }
    // ------------------------------------------------------------ M671 LF
    {
        CHECK(lf_protocol_count() == 24);
        CHECK(lf_protocol_find("EM4100") >= 0);
        CHECK(lf_protocol_find("FDX-B") >= 0);
        std::string err;
        LfTag t;
        t.proto = lf_protocol_find("EM4100");
        t.card = 0x0102030405ULL & 0xFFFFFFFFFFULL;
        std::vector<uint8_t> bits;
        CHECK(lf_encode(t, bits, err));
        CHECK(bits.size() == 64);
        LfTag d;
        CHECK(lf_decode(bits, d));
        CHECK(d.proto == t.proto && d.card == t.card);
        // corrupt a parity bit -> decode must fail for EM4100 path
        bits[20] ^= 1;
        LfTag d2;
        bool ok2 = lf_decode(bits, d2);
        CHECK(!ok2 || d2.proto != t.proto || d2.card != t.card);
        // Wiegand family
        LfTag w;
        w.proto = lf_protocol_find("H10301");
        w.facility = 123;
        w.card = 4567;
        CHECK(lf_encode(w, bits, err));
        CHECK(bits.size() == 26);
        LfTag wd;
        CHECK(lf_decode(bits, wd));
        CHECK(wd.facility == 123 && wd.card == 4567);
        // FDX-B round trip + CRC rejection
        LfTag f;
        f.proto = lf_protocol_find("FDX-B");
        f.facility = 276; // country code
        f.card = 123456789;
        CHECK(lf_encode(f, bits, err));
        CHECK(bits.size() == 128);
        LfTag fd;
        CHECK(lf_decode(bits, fd));
        CHECK(fd.card == 123456789 && fd.facility == 276);
        bits[30] ^= 1;
        LfTag fd2;
        CHECK(!lf_decode(bits, fd2) || fd2.proto != f.proto);
        // Raw-only protocol round trip via hex
        LfTag r;
        r.proto = lf_protocol_find("Viking");
        r.raw_hex = "0123456789ABCDEF";
        CHECK(lf_encode(r, bits, err));
        CHECK(bits.size() == 64);
        CHECK(lf_describe(r).find("Viking") == 0);
    }
    // ------------------------------------------------------------ M643 raw
    {
        LfTag t;
        t.proto = lf_protocol_find("EM4100");
        t.card = 0xABCDE1234ULL & 0xFFFFFFFFFFULL;
        std::string err;
        std::vector<uint8_t> bits;
        CHECK(lf_encode(t, bits, err));
        LfRaw raw = lfraw_from_manchester(bits, 32);
        CHECK(raw.total_us() == 64 * 64);
        std::vector<uint8_t> back;
        CHECK(lfraw_manchester_decode(raw, 32, back));
        CHECK(back == bits);
        std::string text = lfraw_write(raw);
        LfRaw parsed;
        CHECK(lfraw_parse(text, parsed, err));
        CHECK(parsed.dur_us.size() == raw.dur_us.size());
    }
    // ------------------------------------------------------------ M644 T5577
    {
        T5577Config c;
        c.master_key = 0;
        c.modulation = 1;
        c.bitrate = 2;
        c.max_block = 7;
        c.pwd_enabled = true;
        uint32_t enc = t5577_config_encode(c);
        T5577Config dec = t5577_config_decode(enc);
        CHECK(dec.modulation == 1 && dec.bitrate == 2 && dec.max_block == 7);
        CHECK(dec.pwd_enabled);
        T5577 t;
        std::string err;
        CHECK(t5577_write_block(t, 0, 3, 0xDEADBEEF, err));
        CHECK(t.page[0][3] == 0xDEADBEEF);
        CHECK(!t5577_write_block(t, 1, 6, 1, err)); // page1 has 4 blocks
        t5577_set_password(t, 0x11223344);
        CHECK(t.page[0][7] == 0x11223344);
        CHECK(t5577_config_decode(t.page[0][0]).pwd_enabled);
        t5577_wipe(t);
        CHECK(t.page[0][3] == 0 && t.page[0][7] == 0);
        // sniff: build a write frame: opcode 10 + pwd + lock + addr
        std::vector<uint8_t> frame;
        frame.push_back(1); frame.push_back(0);
        for (int i = 31; i >= 0; --i) frame.push_back((0xCAFEBABE >> i) & 1);
        frame.push_back(0);
        for (int i = 2; i >= 0; --i) frame.push_back((5 >> i) & 1);
        uint32_t pwd;
        int blk;
        CHECK(t5577_sniff_password(frame, pwd, blk));
        CHECK(pwd == 0xCAFEBABE && blk == 5);
        CHECK(t5577_config_decode(t5577_test_mode_config()).master_key == 6);
    }
    // ------------------------------------------------------------ M645 fuzz
    {
        LfFuzzer fz;
        fz.mode = LfFuzzMode::kDictionary;
        fz.proto = lf_protocol_find("EM4100");
        int n = 0;
        LfTag t;
        while (fz.next(t)) ++n;
        CHECK(n == lf_fuzz_dictionary_count(fz.proto));
        CHECK(n == 3);
        LfFuzzer seq;
        seq.mode = LfFuzzMode::kSequential;
        seq.proto = lf_protocol_find("H10301");
        seq.range_lo = 10;
        seq.range_hi = 12;
        CHECK(seq.remaining() == 3);
        CHECK(seq.next(t) && t.card == 10);
        CHECK(seq.next(t) && t.card == 11);
        CHECK(seq.next(t) && t.card == 12);
        CHECK(!seq.next(t));
    }
    // ------------------------------------------------------------ M638/M639
    {
        DetectReaderSession s;
        s.on_auth(3, false, 0x11111111, 0x22222222, 0x33333333);
        s.on_auth(4, true, 0x44444444, 0x55555555, 0x66666666);
        s.on_ntag_pwd(0xA1B2C3D4);
        CHECK(s.mfkey_ready_count() == 2);
        CHECK(s.ntag_pwd_captured && s.ntag_password == 0xA1B2C3D4);
        // Partial reveal (reader aborted before nr/ar) is recorded
        // but is NOT mfkey-ready and yields no solver job.
        DetectReaderSession partial;
        partial.on_auth(1, false, 0x11111111, 0, 0);
        CHECK(partial.attempts.size() == 1 && partial.mfkey_ready_count() == 0);
        std::vector<MfkeyJob> nojobs;
        CHECK(!mfkey_job_prepare(partial, 0xDEADBEEF, nojobs));
        std::string log = detect_reader_log_write(s, 0xDEADBEEF);
        DetectReaderSession s2;
        uint32_t uid = 0;
        CHECK(detect_reader_log_parse(log, uid, s2));
        CHECK(uid == 0xDEADBEEF && s2.attempts.size() == 2);
        CHECK(s2.ntag_pwd_captured);
        std::vector<MfkeyJob> jobs;
        CHECK(mfkey_job_prepare(s2, uid, jobs));
        CHECK(jobs.size() == 2 && jobs[0].parity_extracted);
        MfkeyResult r = mfkey_run_dictionary(jobs[0], {0xFFFFFFFFFFFFULL});
        CHECK(r.state == MfkeyState::kNeedsSolverCore); // honest, not faked
        std::vector<uint64_t> keys;
        CHECK(mfkey_dict_parse("# comment\nFFFFFFFFFFFF\nA0A1A2A3A4A5\n", keys));
        CHECK(keys.size() == 2 && keys[1] == 0xA0A1A2A3A4A5ULL);
        std::string kw = mfkey_dict_write(keys);
        std::vector<uint64_t> keys2;
        CHECK(mfkey_dict_parse(kw, keys2) && keys2 == keys);
    }
    // ------------------------------------------------------------ M640 magic
    {
        auto seq = magic_gen1a_unlock_sequence();
        CHECK(seq.size() == 2 && seq[0] == 0x40 && seq[1] == 0x43);
        uint8_t uid[4] = {0xDE, 0xAD, 0xBE, 0xEF};
        uint8_t b0[16];
        std::string err;
        CHECK(magic_block0_build(uid, 0x08, 0x4400, b0, err));
        CHECK(b0[4] == (0xDE ^ 0xAD ^ 0xBE ^ 0xEF));
        CHECK(magic_block0_bcc_ok(b0));
        b0[4] ^= 1;
        CHECK(!magic_block0_bcc_ok(b0));
        Gen4Config gc;
        gc.password = 0x12345678;
        gc.total_blocks = 128;
        auto blk = magic_gen4_config_block(gc);
        Gen4Config back;
        CHECK(magic_gen4_config_parse(blk, back));
        CHECK(back.password == 0x12345678 && back.total_blocks == 128);
    }
    // ------------------------------------------------------------ M641/M642
    {
        IclassCredential c;
        c.facility = 99;
        c.card = 12345;
        uint8_t app[8];
        CHECK(iclass_encode_wiegand(c, app));
        IclassCredential d;
        CHECK(iclass_decode_wiegand(app, 8, d));
        CHECK(d.facility == 99 && d.card == 12345);
        auto plan = iclass_read_plan(true);
        CHECK(!plan.blocks.empty() && !plan.includes_key_area);
        LoclassState ls;
        CHECK(ls.status().find("not in this build") != std::string::npos);
        SeaderSession ss;
        std::string err;
        auto cmd = ss.next_command();
        CHECK(!cmd.empty());
        CHECK(ss.on_response({0x00}, err));
        CHECK(ss.on_response(std::vector<uint8_t>(8, 0), err));
        auto cmd3 = ss.next_command();
        CHECK(!cmd3.empty());
        CHECK(ss.on_response(std::vector<uint8_t>(app, app + 8), err));
        CHECK(ss.done() && ss.have_credential);
        CHECK(ss.credential.facility == 99);
        // A completed session rejects further responses.
        CHECK(!ss.on_response(std::vector<uint8_t>(app, app + 8), err));
        // Corrupted Wiegand parity must not decode as a credential.
        uint8_t bad[8];
        std::memcpy(bad, app, 8);
        bad[7] ^= 0x04; // flip a card bit, parity now stale
        IclassCredential bd;
        CHECK(!iclass_decode_wiegand(bad, 8, bd));
        // Encode refuses credentials that do not fit the 26-bit layout.
        IclassCredential wide;
        wide.wiegand_bits = 35;
        uint8_t tmp[8];
        CHECK(!iclass_encode_wiegand(wide, tmp));
        IclassCredential big;
        big.card = 0x1FFFF;
        CHECK(!iclass_encode_wiegand(big, tmp));
    }
    // ------------------------------------------------------------ M646
    {
        std::vector<FreqSample> samples = {{433900000, -80}, {433920000, -41}, {434000000, -77}};
        FreqPeak p = freq_analyzer_peak(samples, -90, 10);
        CHECK(p.present && p.freq_hz == 433920000);
        FreqPeak none = freq_analyzer_peak({{433920000, -95}}, -90, 10);
        CHECK(!none.present);
    }
    // ------------------------------------------------------------ Keeloq/M647
    {
        uint64_t key = 0x0123456789ABCDEFULL;
        for (uint32_t v : {0u, 1u, 0xDEADBEEFu, 0xFFFFFFFFu, 0x12345678u}) {
            uint32_t enc = keeloq_encrypt(v, key);
            CHECK(enc != v || v == 0);
            CHECK(keeloq_decrypt(enc, key) == v);
        }
        uint64_t frame;
        CHECK(keeloq_frame_build(key, 0x1234567, 42, 2, frame));
        uint32_t serial;
        uint16_t counter;
        uint8_t button;
        CHECK(keeloq_frame_parse(frame, key, serial, counter, button));
        CHECK(serial == 0x1234567 && counter == 42 && button == 2);
        SubghzKeySpec spec;
        spec.protocol = "CAME";
        spec.key = 0xABC;
        SubFile out;
        std::string err;
        CHECK(subghz_key_build(spec, out, err));
        CHECK(out.protocol == "CAME" && out.bit == 12 && out.key_hex == "ABC");
        spec.protocol = "Bogus";
        CHECK(!subghz_key_build(spec, out, err));
        CHECK(subghz_manual_protocol_count() == 7);
    }
    // ------------------------------------------------------------ M648 weather
    {
        // Nexus-TH: id 0xA5, battery ok(1), tx 0, ch 0, temp 21.5, sep, hum 45
        std::vector<uint8_t> bits;
        auto put = [&](uint64_t v, int n) {
            for (int i = n - 1; i >= 0; --i) bits.push_back((uint8_t)((v >> i) & 1));
        };
        put(0xA5, 8); put(1, 1); put(0, 1); put(0, 2); put(215, 12); put(0xF, 4); put(45, 8);
        WeatherReading r = weather_decode("Nexus-TH", bits);
        CHECK(r.valid);
        CHECK(r.sensor_id == 0xA5 && approx(r.temp_c, 21.5) && r.humidity_pct == 45);
        WeatherReading bad = weather_decode("Acurite", std::vector<uint8_t>(56, 0));
        CHECK(!bad.valid);
        CHECK(weather_protocol_count() == 10);
        // Honest limit (M648): only Nexus-TH / Oregon / Acurite have
        // real decoders; the other 7 registry protocols must report
        // invalid on any frame, never invented readings.
        for (int i = 0; i < weather_protocol_count(); ++i) {
            std::string name = weather_protocol_at(i);
            if (name == "Nexus-TH" || name == "Oregon" || name == "Acurite") continue;
            WeatherReading w = weather_decode(name, std::vector<uint8_t>(96, 1));
            CHECK(!w.valid);
        }
    }
    // ------------------------------------------------------------ M649/M650
    {
        SubRemote sr;
        std::string err;
        CHECK(sr.set_slot(0, "/ext/subghz/gate.sub", err));
        CHECK(!sr.set_slot(1, "/ext/readme.txt", err));
        CHECK(!sr.set_slot(7, "/ext/a.sub", err));
        std::string saved = sr.save();
        SubRemote sr2;
        CHECK(sr2.load(saved, err));
        CHECK(sr2.slot_path[0] == "/ext/subghz/gate.sub");
        CHECK(sr2.bound_count() == 1);
        std::vector<PlaylistItem> items;
        CHECK(playlist_parse("# comment\n/a.sub:100\n/b.sub\n", items, err));
        CHECK(items.size() == 2 && items[0].delay_ms == 100 && items[1].delay_ms == 250);
        CHECK(playlist_total_delay_ms(items) == 350);
        std::string w = playlist_write(items);
        std::vector<PlaylistItem> items2;
        CHECK(playlist_parse(w, items2, err) && items2.size() == 2);
    }
    // ------------------------------------------------------------ M651 chat
    {
        ChatPacket p;
        p.seq = 3;
        p.more = true;
        p.text = "hello ";
        auto f = chat_frame_encode(p);
        ChatPacket d;
        CHECK(chat_frame_decode(f, d));
        CHECK(d.seq == 3 && d.more && d.text == "hello ");
        f[5] ^= 0xFF;
        CHECK(!chat_frame_decode(f, d));
        ChatAssembler a;
        std::string complete;
        ChatPacket p2;
        p2.seq = 4; // next fragment after p.seq == 3
        p2.text = "world";
        p2.more = false;
        CHECK(!a.feed(p, complete));
        CHECK(a.feed(p2, complete));
        CHECK(complete == "hello world");
        // A sequence gap drops the partial instead of delivering
        // silently corrupted text; the next fragment starts fresh.
        ChatAssembler a2;
        ChatPacket g1;
        g1.seq = 10;
        g1.more = true;
        g1.text = "abc ";
        ChatPacket g2;
        g2.seq = 12; // 11 was lost
        g2.more = false;
        g2.text = "def";
        CHECK(!a2.feed(g1, complete));
        CHECK(!a2.feed(g2, complete));
        ChatPacket g3;
        g3.seq = 12;
        g3.more = false;
        g3.text = "def";
        CHECK(a2.feed(g3, complete));
        CHECK(complete == "def");
    }
    // ------------------------------------------------------------ M652
    {
        SubdriveRecord r;
        r.freq_hz = 433920000;
        r.protocol = "CAME";
        r.key = 0xABC;
        r.lat = 28.5;
        r.lon = -81.3;
        r.has_fix = true;
        CHECK(subdrive_record_accept(r));
        CHECK(subdrive_csv_line(r).find("433920000") != std::string::npos);
        r.lat = 200;
        CHECK(!subdrive_record_accept(r));
    }
    // ------------------------------------------------------------ M653/M654
    {
        SubFile sub;
        sub.protocol = "FAAC SLH";
        sub.bit = 64;
        sub.key_hex = "0000000000001005";
        CounterEdit rep;
        std::string err;
        CHECK(counter_edit_apply(sub, 0x1006, rep, err));
        CHECK(rep.old_counter == 0x1005 && !rep.would_desync);
        CHECK(sub.key_hex == "0000000000001006");
        CHECK(counter_edit_apply(sub, 0x1000, rep, err));
        CHECK(rep.would_desync);
        // Non-counter protocols are refused, not silently rewritten.
        SubFile came;
        came.protocol = "CAME";
        came.bit = 12;
        came.key_hex = "ABC";
        CHECK(!counter_edit_apply(came, 5, rep, err));
        CHECK(came.key_hex == "ABC");
        SecurityPinFinder pin;
        uint32_t v;
        CHECK(pin.next(v) && v == 0);
        CHECK(pin.next(v) && v == 1);
        SeedCapture sc;
        CHECK(!sc.have_seed);
        CHECK(sc.capture(0x12345678, 7));
        CHECK(sc.next_block() == keeloq_encrypt(8, 0x12345678));
        NiceOcodeResult nr;
        nice_ocode_feed(0x11223344ULL, 1, nr);
        CHECK(!nr.found);
        nice_ocode_feed(0x11223344ULL, 2, nr);
        CHECK(nr.found);
        // Replay of the same counter does not confirm, and a fresh
        // session object inherits nothing from another session.
        NiceOcodeResult replay;
        nice_ocode_feed(0x11223344ULL, 7, replay);
        CHECK(!replay.found);
        nice_ocode_feed(0x11223344ULL, 7, replay);
        CHECK(!replay.found);
        NiceOcodeResult other;
        nice_ocode_feed(0x11223344ULL, 8, other);
        CHECK(!other.found);
    }
    // ------------------------------------------------------------ M655/M656
    {
        const char *check = "123456789";
        CHECK(crc8_maxim((const uint8_t *)check, 9) == 0xA1); // CRC-8/MAXIM check value
        IbuttonKey k;
        k.serial[5] = 1;
        k.finalize();
        CHECK(k.valid());
        std::string s = k.to_string();
        IbuttonKey k2;
        CHECK(k2.parse(s));
        CHECK(k2.valid());
        IbuttonFuzzer fz;
        IbuttonKey out;
        int n = 0;
        while (fz.next_dictionary(out)) { CHECK(out.valid()); ++n; }
        CHECK(n == ibutton_dictionary_count());
        CHECK(onewire_sensor_count() == 11);
        // DS18B20 scratchpad: 25.0625 C = raw 0x0191, config 0x7F
        uint8_t scratch[9] = {0x91, 0x01, 0x4B, 0x46, 0x7F, 0xFF, 0x00, 0x10, 0};
        scratch[8] = crc8_maxim(scratch, 8);
        TempReading tr;
        CHECK(ds18x20_decode(scratch, tr));
        CHECK(approx(tr.temp_c, 25.0625, 0.01));
        scratch[0] ^= 1;
        CHECK(!ds18x20_decode(scratch, tr));
        // DHT22: 45.2% / 23.4 C
        uint8_t fr[5] = {0x01, 0xC4, 0x00, 0xEA, 0};
        fr[4] = (uint8_t)(fr[0] + fr[1] + fr[2] + fr[3]);
        CHECK(dht_decode(fr, true, tr));
        CHECK(approx(tr.humidity, 45.2, 0.01) && approx(tr.temp_c, 23.4, 0.01));
    }
    // ------------------------------------------------------------ M657/M662
    {
        auto rep = hid_keynote_report("next");
        CHECK(rep.keys[0] == 0x4E);
        auto vol = hid_tiktok_volume(true);
        CHECK(vol.usage == 0xE9);
        MouseClicker mc;
        mc.interval_ms = 500;
        CHECK(!mc.due(400, 0));
        CHECK(mc.due(500, 0));
        std::vector<DialStep> steps;
        std::string err;
        CHECK(sentry_plan(10, 20, 30, steps, err));
        CHECK(steps.size() == 4 && steps[0].direction == 1 && steps[1].direction == -1);
        CHECK(!sentry_plan(100, 0, 0, steps, err));
        SentryBrute brute;
        int a, b, c;
        CHECK(brute.next(a, b, c) && a == 0 && b == 0 && c == 0);
        CHECK(brute.next(a, b, c) && c == 1);
    }
    // ------------------------------------------------------------ crypto/M637
    {
        uint8_t digest[20];
        sha1((const uint8_t *)"abc", 3, digest);
        const uint8_t want[20] = {0xa9, 0x99, 0x3e, 0x36, 0x47, 0x06, 0x81, 0x6a,
                                  0xba, 0x3e, 0x25, 0x71, 0x78, 0x50, 0xc2, 0x6c,
                                  0x9c, 0xd0, 0xd8, 0x9d};
        CHECK(std::memcmp(digest, want, 20) == 0);
        // RFC 6238 SHA-1 test vector, T=59, 8 digits
        const char *secret = "12345678901234567890";
        CHECK(totp_at((const uint8_t *)secret, 20, 59, 30, 8) == 94287082u);
        CHECK(totp_at((const uint8_t *)secret, 20, 1111111109ULL, 30, 8) == 7081804u);
        TotpEntry e;
        std::string err;
        CHECK(totp_parse_uri("otpauth://totp/Issuer:me?secret=JBSWY3DPEHPK3PXP&digits=6", e, err));
        CHECK(e.secret.size() == 10);
        CHECK(!totp_parse_uri("https://example.com", e, err));
    }
    // ------------------------------------------------------------ M635/M636
    {
        std::vector<uint8_t> apdu = {0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x05, 1, 2, 3, 4, 5};
        U2fRequest rq;
        CHECK(u2f_parse(apdu, rq));
        CHECK(rq.ins == 0x01 && rq.data.size() == 5);
        uint8_t appid[32] = {};
        U2fKeyHandle kh;
        CHECK(u2f_register_handle(appid, kh) == U2fStatus::kSignerUnavailable);
        u2f_set_signer([](const std::vector<uint8_t> &) { return std::vector<uint8_t>(71, 0x30); });
        CHECK(u2f_register_handle(appid, kh) == U2fStatus::kOk);
        CHECK(u2f_verify_handle(appid, kh) == U2fStatus::kOk);
        kh.bytes[40] ^= 1;
        CHECK(u2f_verify_handle(appid, kh) == U2fStatus::kBadKeyHandle);
        u2f_set_signer(nullptr);
        // CBOR round trip
        CborValue m;
        m.type = CborValue::kMap;
        CborValue k1; k1.type = CborValue::kText; k1.text = "name";
        CborValue v1; v1.type = CborValue::kText; v1.text = "ctf";
        CborValue k2; k2.type = CborValue::kUint; k2.u = 7;
        CborValue v2; v2.type = CborValue::kInt; v2.i = -42;
        m.pairs.push_back({k1, v1});
        m.pairs.push_back({k2, v2});
        auto enc = cbor_encode(m);
        CborValue dec;
        size_t used = 0;
        CHECK(cbor_decode(enc.data(), enc.size(), dec, used));
        CHECK(used == enc.size());
        CHECK(dec.pairs.size() == 2 && dec.pairs[0].second.text == "ctf");
        CHECK(dec.pairs[1].second.i == -42);
        Fido2Info info;
        auto info_enc = cbor_encode(fido2_get_info(info));
        CborValue info_dec;
        CHECK(cbor_decode(info_enc.data(), info_enc.size(), info_dec, used));
        ResidentKeyStore store;
        std::string err;
        ResidentKey rk;
        rk.rp_id = "example.com";
        rk.user_id = {1, 2, 3};
        CHECK(store.add(rk, err));
        std::string saved = store.save();
        ResidentKeyStore store2;
        CHECK(store2.load(saved));
        CHECK(store2.find("example.com") != nullptr);
    }
    // ------------------------------------------------------------ M658 FAT
    {
        std::vector<uint8_t> img(8192, 0);
        img[0] = 0xEB; img[1] = 0x3C; img[2] = 0x90;
        img[11] = 0x00; img[12] = 0x02; // 512 bps
        img[13] = 1;                    // spc
        img[14] = 1; img[15] = 0;       // reserved 1
        img[16] = 1;                    // 1 FAT
        img[17] = 16; img[18] = 0;      // 16 root entries
        img[19] = 16; img[20] = 0;      // total 16 sectors
        img[22] = 1; img[23] = 0;       // spf 1
        img[510] = 0x55; img[511] = 0xAA;
        size_t root = (1 + 1) * 512;
        std::memcpy(img.data() + root, "TEST    TXT", 11);
        img[root + 11] = 0x20;
        img[root + 28] = 42;
        FatImage fs;
        CHECK(fat_parse_boot(img.data(), img.size(), fs));
        std::vector<FatDirEntry> entries;
        CHECK(fat_list_root(img.data(), img.size(), fs, entries));
        CHECK(entries.size() == 1 && entries[0].name == "TEST.TXT" && entries[0].size == 42);
    }
    // ------------------------------------------------------------ M659-M670
    {
        FapManifest m;
        std::string err;
        CHECK(fap_manifest_parse("appid=test_app\nname=Test\nfap_version=1.2\napi_version=87.1\n", m, err));
        CHECK(fap_check(m, 87, 1) == FapCompat::kCompatible);
        CHECK(fap_check(m, 86, 0) == FapCompat::kApiTooNew);
        FapCatalog cat;
        cat.available.push_back(m);
        CHECK(cat.install("test_app", err));
        CHECK(!cat.install("test_app", err));
        CHECK(cat.remove("test_app"));
        auto hits = sd_search({"/sub/Gate.sub", "/nfc/card.nfc", "/sub/door.sub"}, "gate");
        CHECK(hits.size() == 1);
        hits = sd_search({"/sub/Gate.sub", "/sub/door.sub"}, "*.sub");
        CHECK(hits.size() == 2);
        Sim800State st;
        CHECK(sim800_parse_csq("+CSQ: 17,0\r\nOK\r\n", st) && st.rssi == 17);
        CHECK(sim800_parse_creg("+CREG: 0,1\r\n", st) && st.registered);
        CHECK(sim800_parse_cmgr("+CMGR: \"REC READ\",\"+15551234\",,\"24/01/01,10:00:00+00\"\r\nHello there\r\nOK\r\n", st));
        CHECK(st.last_sms_sender == "+15551234" && st.last_sms_body == "Hello there");
        CHECK(sim800_cmd_call("+15551234") == "ATD+15551234;\r");
        ExpansionModule em;
        CHECK(expansion_identify({'E', 'X', 1, 0x07}, em));
        CHECK(em.hdmi_out && em.imu && em.module_apps);
        CHECK(!expansion_identify({0, 0, 0, 0}, em));
        PwmPlan pp = pwm_plan(1000, 50);
        CHECK(pp.feasible && pp.resolution_bits >= 10);
        CHECK(!pwm_plan(0, 50).feasible);
        CHECK(clockout_divider(1000000) == 80);
        // Barcodes
        std::string berr;
        CHECK(ean13_check_digit("590123412345") == 7);
        std::string ean = barcode_ean13("590123412345", berr);
        CHECK(ean.size() == 95);
        CHECK(ean.rfind("101", 0) == 0);
        std::string upc = barcode_upca("03600024145", berr);
        CHECK(upc.size() == 95);
        std::string c39 = barcode_code39("CTF-1", berr);
        CHECK(!c39.empty());
        CHECK(barcode_code39("bad\x01", berr).empty());
        double out;
        CHECK(convert_units("length", 1, "mi", "km", out) && approx(out, 1.609344, 0.001));
        CHECK(convert_units("temp", 100, "C", "F", out) && approx(out, 212, 0.001));
        CHECK(!convert_units("length", 1, "furlong", "m", out));
        double ohms;
        int tol;
        CHECK(resistor_value({"yellow", "violet", "red", "gold"}, ohms, tol));
        CHECK(approx(ohms, 4700, 1) && tol == 5);
        CHECK(resistor_colors(4700, 5) == "yellow violet red gold");
        std::vector<RtttlNote> notes;
        CHECK(rtttl_parse("Test:d=4,o=5,b=120:c,8e,g", notes, err));
        CHECK(notes.size() == 3);
        CHECK(notes[0].freq_hz == 523); // C5
        CHECK(notes[0].dur_ms == 500);
        CHECK(notes[1].dur_ms == 250);
        // WAV header
        std::vector<uint8_t> wav(44, 0);
        std::memcpy(wav.data(), "RIFF", 4);
        std::memcpy(wav.data() + 8, "WAVE", 4);
        std::memcpy(wav.data() + 12, "fmt ", 4);
        wav[16] = 16;
        wav[20] = 1; wav[22] = 2;
        wav[24] = 0x44; wav[25] = 0xAC; // 44100
        wav[34] = 16;
        std::memcpy(wav.data() + 36, "data", 4);
        wav[40] = 100;
        WavInfo wi = wav_parse_header(wav.data(), wav.size());
        CHECK(wi.valid && wi.channels == 2 && wi.sample_rate == 44100 && wi.data_bytes == 100);
        TextPager tp;
        tp.text = "a\nb\nc";
        tp.page_lines = 2;
        CHECK(tp.page_count() == 2);
        CHECK(tp.page(1) == "c\n");
        std::string dump = hex_dump((const uint8_t *)"Hi", 2, 0);
        CHECK(dump.find("48 69") != std::string::npos);
        HexEditor he;
        he.data = {1, 2, 3};
        CHECK(he.set_byte(1, 9) && he.data[1] == 9 && he.dirty);
        CHECK(!he.set_byte(9, 1));
        VibroChannel vc;
        CHECK(!vc.enqueue("alert")); // no motor: grayed, not live
        vc.motor_present = true;
        CHECK(vc.enqueue("alert") && vc.queued == 1);
        CHECK(vibro_pattern_for("alert").pulses_ms.size() == 3);
        Tally ty;
        ty.target = 3;
        ty.inc(); ty.inc(); ty.inc();
        CHECK(ty.at_target());
        std::string ts = ty.save();
        Tally ty2;
        CHECK(ty2.load(ts) && ty2.count == 3);
    }

    std::printf("partm_tests: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail;
}
