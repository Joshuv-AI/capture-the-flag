// Host tests for the Red RF/NFC/IR pure logic (Lane: Red RF/NFC/IR):
// .sub format parse/write roundtrip, SubGHz decoder table + De
// Bruijn, jammer/FM validation (incl. the CR-7 TA note), ESB /
// MouseJack parsing, NDEF parse/build, MIFARE access bits + EM4100
// parity, IR protocol encode tables + learn-mode identify, FPV tier
// alerts (M556), and the adapter-gating outcome every transmit
// action funnels through.
// Build & run:
//   g++ -std=c++17 -g -O1 -fsanitize=address,undefined \
//       -Isrc tests/host/redrf_logic.cpp \
//       src/features/red/rf_toolkit.cpp src/features/red/nfc_tools.cpp \
//       src/features/red/ir_tools.cpp -o /tmp/redrf_logic && /tmp/redrf_logic
#include "features/red/rf_toolkit.h"
#include "features/red/nfc_tools.h"
#include "features/red/ir_tools.h"

#include <cstdio>
#include <cstring>
#include <set>

static int failures = 0;
static void expect(bool cond, const char *what) {
    if (!cond) { std::printf("FAIL: %s\n", what); ++failures; }
    else std::printf("ok: %s\n", what);
}

int main() {
    using namespace redrf;

    // ---- adapter gating outcome
    expect(action_outcome(false) == ActionOutcome::kExplainer,
           "adapter absent -> explainer, nothing transmitted");
    expect(action_outcome(true) == ActionOutcome::kQueued,
           "adapter present -> request queued for radio task");
    expect(std::strstr(adapter_requirement(Adapter::kCc1101), "GPIO22/27") != nullptr,
           "CC1101 requirement names CN1 pins");
    expect(std::strstr(adapter_requirement(Adapter::kPn532), "22=SCL") != nullptr,
           "PN532 requirement names I2C wiring");

    // ---- TxQueue ring
    {
        TxQueue q;
        TxRequest r; std::strncpy(r.kind, "subghz_replay", sizeof(r.kind) - 1);
        for (int i = 0; i < 8; ++i) expect(q.push(r), "tx queue accepts up to capacity");
        expect(!q.push(r) && q.dropped() == 1, "tx queue drops + counts overflow");
        TxRequest out;
        expect(q.pop(out) && std::strcmp(out.kind, "subghz_replay") == 0,
               "tx queue pops FIFO");
    }

    // ---- .sub parse / write roundtrip (M105)
    {
        const char *text =
            "Filetype: Flipper SubGhz Key File\n"
            "Version: 1\n"
            "Frequency: 433920000\n"
            "Preset: FuriHalSubGhzPresetOok650Async\n"
            "Protocol: Princeton\n"
            "Bit: 24\n"
            "Key: 00 00 00 00 00 A1 B2 C3\n"
            "TE: 400\n";
        SubFile f = parse_sub(text);
        expect(f.valid, ".sub key file parses");
        expect(f.frequency == 433920000u && f.protocol == "Princeton",
               ".sub fields land");
        expect(f.has_key && f.key == 0xA1B2C3, ".sub key bytes assemble MSB-first");
        expect(f.te == 400 && f.bits == 24, ".sub TE/Bit land");
        std::string out = write_sub(f);
        SubFile g = parse_sub(out);
        expect(g.valid && g.key == f.key && g.frequency == f.frequency &&
                   g.protocol == f.protocol,
               ".sub write->parse roundtrip is stable");
        expect(out.find("Key: A1 B2 C3") != std::string::npos,
               ".sub writer emits canonical key bytes");
        expect(sub_decode_summary(f).find("Princeton: 24-bit OOK") == 0,
               "decoder summary names protocol + modulation");
    }
    {
        const char *raw =
            "Filetype: Flipper SubGhz RAW File\n"
            "Version: 1\n"
            "Frequency: 315000000\n"
            "Preset: FuriHalSubGhzPresetOok650Async\n"
            "Protocol: RAW\n"
            "RAW_Data: 100 -200 300 -400\n"
            "RAW_Data: 500 -600\n";
        SubFile f = parse_sub(raw);
        expect(f.valid && f.raw_data.size() == 6 && f.raw_data[3] == -400,
               ".sub RAW timings accumulate across lines");
        SubFile bad = parse_sub("Protocol: RAW\n");
        expect(!bad.valid, ".sub without Filetype rejected");
        SubFile bad2 = parse_sub(
            "Filetype: Flipper SubGhz RAW File\nProtocol: RAW\n");
        expect(!bad2.valid, "RAW without RAW_Data rejected");
    }
    expect(subghz_freq_legal(433920000u), "433.92 MHz is a legal CC1101 freq");
    expect(!subghz_freq_legal(500000000u), "500 MHz is outside CC1101 bands");
    {
        uint32_t plan[64];
        expect(subghz_scan_plan(plan, 64) == 64, "M328 scan plan has 64 channels");
        bool all_legal = true;
        for (uint32_t f : plan) all_legal = all_legal && subghz_freq_legal(f);
        expect(all_legal, "M328 every planned channel is in a CC1101 band");
    }
    expect(kSubProtocolCount >= 20, "M329 decoder table has 20+ protocols");
    expect(sub_protocol_by_name("Princeton") != nullptr &&
               sub_protocol_by_name("Keeloq")->typical_bits == 66,
           "M329 decoder lookup by name");

    // ---- De Bruijn (M505)
    {
        auto seq = de_bruijn_sequence(4);
        expect(seq.size() == 16 + 3, "De Bruijn(4) length = 2^4 + 3");
        std::set<int> windows;
        for (std::size_t i = 0; i + 4 <= seq.size(); ++i) {
            int w = 0;
            for (int j = 0; j < 4; ++j) w = (w << 1) | seq[i + j];
            windows.insert(w);
        }
        expect(windows.size() == 16, "De Bruijn(4) covers every 4-bit word once");
    }

    // ---- Jammer family (M222/M244/M499/M532)
    expect(jam_config_valid(JamMode::kFull, 433920, 0), "jammer full on 433 MHz ok");
    expect(!jam_config_valid(JamMode::kFull, 500000, 0), "jammer rejects out-of-band");
    expect(jam_config_valid(JamMode::kIntermittent, 868000, 50),
           "intermittent jammer with 50% duty ok");
    expect(!jam_config_valid(JamMode::kIntermittent, 868000, 0),
           "intermittent jammer requires duty 1..99");
    expect(jam_config_valid(JamMode::kNrf24, 2440000, 0), "NRF24 jammer in 2.4 GHz ok");
    expect(!jam_config_valid(JamMode::kNrf24, 433920, 0), "NRF24 jammer rejects sub-GHz");
    expect(jam_mode_adapter(JamMode::kProtokill) == Adapter::kNrf24,
           "Protokill rides the NRF24 adapter");

    // ---- FM (M239/M240/M243 + CR-7)
    expect(fm_freq_valid(983) && !fm_freq_valid(870), "FM band edges 87.5-108.0");
    expect(fm_freq_reserved(877) && !fm_freq_reserved(881),
           "M240 reserved segment is 87.5-87.9");
    expect(std::strstr(fm_ta_note(), "CR-7") != nullptr &&
               std::strstr(fm_ta_note(), "NO Blue pair") != nullptr,
           "M243 CR-7 note: adopted with no Blue pair, stated verbatim");

    // ---- ESB / MouseJack (M500/M501/M502/M89/M446)
    {
        // payload: framing 0x03, data 0x10 0x20, checksum = 0x03^0x10^0x20
        const uint8_t frame[] = {0x11, 0x22, 0x33, 0x44, 0x55,
                                 0x03, 0x10, 0x20, 0x33};
        EsbPacket p = esb_parse(frame, sizeof(frame));
        expect(p.valid && p.is_mousejack, "MouseJack frame shape + checksum detected");
        expect(p.describe().find("MouseJack") != std::string::npos,
               "ESB describe names MouseJack");
        const uint8_t plain[] = {0x11, 0x22, 0x33, 0x44, 0x55, 0x77, 0x01};
        EsbPacket q = esb_parse(plain, sizeof(plain));
        expect(q.valid && !q.is_mousejack, "non-MouseJack ESB frame not mislabeled");
        const uint8_t esl[] = {0x01, 0x02, 0x03, 0x04, 0x05, 0xA5, 0x00};
        expect(esb_is_esl(esb_parse(esl, sizeof(esl))), "M446 ESL sync byte detected");
        expect(!esb_parse(frame, 4).valid, "short ESB frame rejected");
        expect(kEsbChannelCount == 128, "M89 spectrum is 128 channels");
    }

    // ---- Remote-ID (M72) + LoRa params (M600)
    {
        RemoteIdFrame f;
        std::strncpy(f.uas_id, "1581F45T0000TEST", sizeof(f.uas_id) - 1);
        f.lat = 28.5; f.lon = -81.4; f.altitude_m = 120;
        expect(remote_id_valid(f), "Remote-ID frame validates");
        f.lat = 200.0;
        expect(!remote_id_valid(f), "Remote-ID rejects impossible latitude");
    }
    expect(lora_params_valid(7, 125) && !lora_params_valid(6, 125) &&
               !lora_params_valid(9, 100),
           "M600 LoRa SF/BW validation");

    // ---- M556 FPV tiers
    {
        expect(fpv_tier_for_rssi(10).tier == 0, "M556 no tier below 25% RSSI");
        TierAlert far = fpv_tier_for_rssi(30), near_ = fpv_tier_for_rssi(60),
                    close = fpv_tier_for_rssi(90);
        expect(far.tier == 1 && near_.tier == 2 && close.tier == 3,
               "M556 tiers ascend with strongest RSSI");
        expect(far.beep_hz != near_.beep_hz && near_.beep_hz != close.beep_hz &&
                   far.beep_hz != close.beep_hz,
               "M556 each tier has a distinct audio tone");
        expect(far.heartbeat_ms > near_.heartbeat_ms &&
                   near_.heartbeat_ms > close.heartbeat_ms,
               "M556 heartbeat quickens per tier");
    }

    // ================= NFC =================
    using namespace rednfc;
    {
        auto msg = ndef_build_text("hello flag", "en");
        std::vector<NdefRecord> recs; std::string err;
        expect(ndef_parse(msg.data(), msg.size(), recs, err),
               "NDEF text message parses");
        expect(recs.size() == 1 && recs[0].type == "T" &&
                   recs[0].decoded == "hello flag",
               "NDEF text record decodes body past the language code");
        auto uri = ndef_build_uri("https://www.example.com/x");
        expect(ndef_parse(uri.data(), uri.size(), recs, err) &&
                   recs[0].decoded == "https://www.example.com/x",
               "NDEF URI roundtrip uses prefix compression");
        std::vector<uint8_t> junk = {0xD1, 0x01, 0xFF, 'T'};
        expect(!ndef_parse(junk.data(), junk.size(), recs, err),
               "NDEF overrun message rejected");
        std::vector<uint8_t> chunked = {0xF1, 0x01, 0x00, 'T'};
        expect(!ndef_parse(chunked.data(), chunked.size(), recs, err),
               "NDEF chunked record rejected, not half-parsed");
    }
    expect(std::strcmp(tag_type_name(0x0400, 0x08), "MIFARE Classic 1K") == 0,
           "SAK 0x08 classifies as MIFARE Classic 1K");
    expect(std::strcmp(tag_type_name(0x4400, 0x20), "MIFARE DESFire / ISO14443-4") == 0,
           "SAK 0x20 classifies as DESFire class");
    expect(kNfcParserCount >= 25, "M324 parser set advertises 25+ formats");
    expect(kMifareDictKeyCount >= 10, "M321 dictionary carries the published key set");
    expect(kMifareDictKeys[0][0] == 0xFF && kMifareDictKeys[0][5] == 0xFF,
           "dictionary first key is the transport default");
    expect(hardnested_applicable(true) && !hardnested_applicable(false),
           "M323 hardnested requires a dictionary hit first");
    // Access bits: factory trailer FF0780 -> b6=0xFF? Factory bytes are
    // FF 07 80: b6=0xFF, b7=0x07, b8=0x80 is the standard valid combo.
    expect(mifare_access_bits_valid(0xFF, 0x07, 0x80),
           "factory access bits FF0780 validate");
    expect(!mifare_access_bits_valid(0xFF, 0x07, 0x81),
           "corrupted access bits rejected");
    {
        // Build an EM4100 frame for ID 0x123456789A and verify parity.
        uint64_t id = 0x123456789AULL;
        int bits[64]; int n = 0;
        for (int i = 0; i < 9; ++i) bits[n++] = 1;
        int colpar[4] = {0, 0, 0, 0};
        for (int row = 0; row < 10; ++row) {
            int rp = 0;
            for (int col = 0; col < 4; ++col) {
                const int b = static_cast<int>((id >> (39 - (row * 4 + col))) & 1);
                bits[n++] = b; rp ^= b; colpar[col] ^= b;
            }
            bits[n++] = rp;
        }
        for (int col = 0; col < 4; ++col) bits[n++] = colpar[col];
        bits[n++] = 0;
        uint64_t frame = 0;
        for (int i = 0; i < 64; ++i) frame = (frame << 1) | bits[i];
        expect(em4100_parity_ok(frame), "EM4100 constructed frame passes parity");
        expect(em4100_id(frame) == id, "EM4100 ID extraction roundtrips");
        expect(!em4100_parity_ok(frame ^ (1ULL << 20)),
               "EM4100 single-bit corruption fails parity");
        expect(em4100_id(frame ^ (1ULL << 20)) == 0,
               "EM4100 invalid frame yields no ID");
    }
    expect(pn532_mode_fits_board1(Pn532Mode::kI2c) &&
               !pn532_mode_fits_board1(Pn532Mode::kUart),
           "board #1 fits only the PN532 I2C mode");
    expect(kChameleonOpCount >= 8, "M326/M327 Chameleon op surface listed");

    // ================= IR =================
    using namespace redir;
    {
        Timings nec = ir_encode_nec(0x04, 0x08);
        expect(nec.size() == 67 && nec[0] == 9000 && nec[1] == 4500,
               "NEC frame shape: leader + 32 bits + stop");
        IrDecode d = ir_identify(nec);
        expect(d.valid && d.protocol == "NEC" && d.address == 0x04 &&
                   d.command == 0x08,
               "learn mode identifies NEC and recovers addr/cmd");
        Timings sam = ir_encode_samsung32(0x07, 0x02);
        IrDecode s = ir_identify(sam);
        expect(s.valid && s.protocol == "Samsung32" && s.address == 0x07 &&
                   s.command == 0x02,
               "learn mode identifies Samsung32 and recovers addr/cmd");
        Timings sirc = ir_encode_sirc(0x01, 0x15, 12);
        expect(sirc.size() == 2 + 24 && sirc[0] == 2400,
               "SIRC12 frame shape: leader + 12 bits");
        expect(ir_identify(sirc).protocol == "SIRC",
               "learn mode identifies SIRC leader");
        Timings rc5 = ir_encode_rc5(0x00, 0x0C);
        expect(!rc5.empty() && rc5[0] >= 889 && rc5[0] <= 1778,
               "RC5 Manchester train starts with 1-2 half-bits");
        Timings junk = {100, 100, 100, 100};
        expect(!ir_identify(junk).valid, "learn mode rejects a non-protocol train");
    }
    expect(kTvPowerCodeCount >= 10, "TV-B-Gone table covers 10+ brands");
    {
        bool all_encode = true;
        for (std::size_t i = 0; i < kTvPowerCodeCount; ++i)
            all_encode = all_encode && !tv_power_encode(kTvPowerCodes[i]).empty();
        expect(all_encode, "every TV-B-Gone entry encodes to a train");
        const TvPowerCode *samsung = &kTvPowerCodes[0];
        expect(ir_identify(tv_power_encode(*samsung)).protocol == "Samsung32",
               "Samsung power code encodes as Samsung32");
    }
    expect(kIrCategoryCount >= 6, "M315 universal remote categories listed");
    expect(dazzler_params().carrier_hz == 38000, "M317 dazzler is a 38 kHz carrier");

    std::printf("redrf_logic: %s (%d failures)\n",
                failures == 0 ? "ALL PASS" : "FAILURES", failures);
    return failures == 0 ? 0 : 1;
}
