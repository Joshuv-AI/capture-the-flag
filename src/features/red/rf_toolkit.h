#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Red RF Toolkit pure logic — Lane: Red RF/NFC/IR (Dec 23, 2026).
// LVGL-free, host-tested in tests/host/redrf_logic.cpp.
//
// Port-first provenance (docs/PARITY-MATRIX.md winners; full rows in
// docs/PROVENANCE.md, same commits):
// - M105 Sub-GHz capture & replay + `.sub` interop: Evil Crow RF
//   (REFERENCE, hardware-specific) + Flipper `.sub` format (public
//   format spec). The `.sub` parser/writer here implements the public
//   Flipper file format; no Evil Crow code is copied.
// - M328/M329: GhostESP Revival (GPL-3.0) winners — 64-channel scan
//   plan + 20+ protocol decoder table (decoder *identification* data:
//   protocol names / typical bit lengths / modulations).
// - M222/M244: Bruce (AGPL-3.0) jammer winners; M499 Protokill and
//   M532 CW: ESP32-DIV (MIT) / Minino (AGPL-3.0). Mode logic only —
//   transmission itself is adapter-present, bench-owed radio work.
// - M239/M240/M242/M243: Bruce (AGPL-3.0) FM broadcast winners.
//   M243 CR-7 FLAG: adopted with NO Blue pair — see fm_ta_note().
// - M500/M501/M502/M89/M505: ESP32-DIV (MIT) ESB/MouseJack/De Bruijn
//   winners; M446 TagTinker ESL: Evil-M5Project (MIT); M456
//   PoisonCore: Evil-M5Project (MIT); M531: Minino (AGPL-3.0).
// - M72 Remote-ID spoofing: HaleHound-CYD is PROPRIETARY —
//   inspiration only, our own design (matrix row M72).
// - M594 Signal Broadcast Library / M600 LoRa: POSEIDON license
//   unperfected — inspiration only; behavior reimplemented, no
//   upstream library data is shipped (see signal_library_note()).
// - M556 FPV per-tier audio/heartbeat: Flock-You (MIT) winner for the
//   tier concept; the tier thresholds/tones here are this repo's.
//
// Hardware truth (docs/ADAPTERS.md): board #1 fits ONE bus adapter at
// a time on CN1 (GPIO22/27) + P3 companion (GPIO35 input-only).
// CC1101: CN1 22=SCLK, 27=SI, 35=SO, CSn tied GND, RSSI polled.
// GPIO17 is RESERVED for the RGB LED — never assigned here.

namespace redrf {

// ------------------------------------------------------------------
// Adapter gating (NAVIGATION-MODEL shown-with-requirement policy:
// adapter-gated tiles stay visible with a requirement note; opening
// one with the adapter absent shows the explainer, never a fake
// result, never a hidden tile).
// ------------------------------------------------------------------
enum class Adapter : uint8_t {
    kCc1101 = 0,   // CN1 SPI, CSn tied low, polled (sub-GHz / jammer)
    kNrf24,        // CN1 SPI (ESB / MouseJack / NRF24 jammer+spectrum)
    kPn532,        // CN1 I2C 22=SCL 27=SDA, IRQ=35 (NFC toolkit)
    kChameleon,    // external Chameleon Ultra companion (BLE/UART)
    kFmTx,         // FM transmitter module on CN1 (FM Broadcast)
    kIr,           // IR TX on GPIO27, IR RX on GPIO35 (P3 companion)
    kCount
};

const char *adapter_name(Adapter a);
// One-line requirement text shown on tiles/explainers, e.g.
// "Needs: CC1101 on CN1 (GPIO22/27, CSn tied low)".
const char *adapter_requirement(Adapter a);

enum class ActionOutcome : uint8_t {
    kExplainer,  // adapter absent: explainer shown, nothing transmitted
    kQueued,     // adapter present: request queued for the radio task
};
// Pure decision every transmit action funnels through.
ActionOutcome action_outcome(bool adapter_present);

// ------------------------------------------------------------------
// Transmit queue — radio work never runs on the UI core. Transmit
// actions push a request here; the (bench-owed) radio producer task
// drains it. Fixed ring, no allocation after construction.
// ------------------------------------------------------------------
struct TxRequest {
    char kind[20] = {};      // "subghz_replay", "jam", "fm_tx", ...
    uint32_t freq_khz = 0;
    uint32_t arg = 0;        // mode / channel / code index, per kind
};

class TxQueue {
public:
    static constexpr std::size_t kCapacity = 8;
    bool push(const TxRequest &req);   // false when full (drop, counted)
    bool pop(TxRequest &out);
    std::size_t size() const { return count_; }
    unsigned dropped() const { return dropped_; }
private:
    TxRequest buf_[kCapacity];
    std::size_t head_ = 0, count_ = 0;
    unsigned dropped_ = 0;
};

// ------------------------------------------------------------------
// M105 — Flipper `.sub` file format (public format spec): parse +
// canonical write. Fields: Filetype / Version / Frequency / Preset /
// Protocol / Bit / Key / TE, plus RAW_Data timing lines for RAW
// protocol captures.
// ------------------------------------------------------------------
struct SubFile {
    bool valid = false;
    std::string filetype;    // "Flipper SubGhz RAW File" / "... Key File"
    uint32_t version = 1;
    uint32_t frequency = 0;  // Hz
    std::string preset;      // e.g. "FuriHalSubGhzPresetOok650Async"
    std::string protocol;    // e.g. "Princeton", "RAW"
    int bits = 0;
    uint64_t key = 0;
    bool has_key = false;
    int32_t te = 0;          // base time unit, us (0 = unset)
    std::vector<int32_t> raw_data;  // signed mark/space durations, us
    std::string error;       // set when valid == false
};

SubFile parse_sub(const std::string &text);
std::string write_sub(const SubFile &f);
// CC1101 legal range check for a capture/replay frequency (Hz):
// the 300-348 / 387-464 / 779-928 MHz CC1101 bands.
bool subghz_freq_legal(uint32_t freq_hz);

// M328 — 64-channel sub-GHz scan plan: evenly spaced channels across
// the three CC1101 bands. Fills out_freqs_hz (up to cap), returns the
// full channel count (64).
std::size_t subghz_scan_plan(uint32_t *out_freqs_hz, std::size_t cap);

// M329 — 20+ protocol decoder identification table.
struct SubProtocol {
    const char *name;
    int typical_bits;
    const char *modulation;  // "OOK", "FSK", "OOK/Keeloq", ...
};
extern const SubProtocol kSubProtocols[];
extern const std::size_t kSubProtocolCount;
const SubProtocol *sub_protocol_by_name(const char *name);
// Human decoder line for a parsed capture, e.g.
// "Princeton: 24-bit OOK key file, TE 400 us".
std::string sub_decode_summary(const SubFile &f);

// M505 — De Bruijn sequence for sub-GHz brute force: every n-bit word
// appears exactly once as a window. Returns the linearised sequence
// (2^n + n - 1 symbols, each 0/1). n is clamped to 1..12.
std::vector<uint8_t> de_bruijn_sequence(unsigned bits);

// M594 — signal broadcast library: the upstream pack is 3,190+ `.sub`
// files of murky provenance (matrix flag) — NOT shipped. The library
// surface browses `.sub` files the user puts on SD; this note is the
// exact text the screen shows so nothing is faked.
const char *signal_library_note();

// M600 — LoRa scan / beacon / analyzer parameters. NOTE: LoRa does
// NOT fit board #1 (docs/ADAPTERS.md: no legal CS line after the
// GPIO17 reservation) — this validates parameters for board-variant
// adapters only, and the screen says so.
bool lora_params_valid(int spreading_factor, int bandwidth_khz);

// ------------------------------------------------------------------
// M222 Jammer family (+ M244 NRF24 Jammer, M499 Protokill,
// M532 continuous-wave carrier, M456 PoisonCore descriptor).
// Every jam mode is hold-to-confirm at the UI layer; this logic only
// validates configurations.
// ------------------------------------------------------------------
enum class JamMode : uint8_t {
    kFull = 0,         // M222 continuous carrier/noise on band
    kIntermittent,     // M223 deduped into M222: PWM/intermittent mode
    kNrf24,            // M244 2.4 GHz via NRF24
    kProtokill,        // M499 all-protocol kill (ESP32-DIV)
    kContinuousWave,   // M532 SDR PHY CW carrier (Minino)
    kPoisonCore,       // M456 PoisonCore (Evil-M5Project)
    kCount
};
const char *jam_mode_name(JamMode m);
Adapter jam_mode_adapter(JamMode m);  // CC1101 vs NRF24 per mode
// duty_pct applies to intermittent mode (1..99); other modes ignore
// it. Frequency must be inside the mode adapter's range.
bool jam_config_valid(JamMode m, uint32_t freq_khz, int duty_pct);

// ------------------------------------------------------------------
// M239 FM Broadcast (+ M240 reserved band, M242 spectrum,
// M243 Hijack Traffic Announcements).
// Frequencies in tenths of MHz: broadcast 875..1080, the reserved
// segment is 875..879 (M240).
// ------------------------------------------------------------------
bool fm_freq_valid(int freq_tenths_mhz);
bool fm_freq_reserved(int freq_tenths_mhz);
// CR-7 FLAG (tasking, Dec 23, 2026): M243 was adopted with NO Blue
// pair. The UI must note this and gate TA hijack behind its own
// extra hold-to-confirm; no pair is invented. This returns the exact
// note text the FM screen renders.
const char *fm_ta_note();

// ------------------------------------------------------------------
// M500 ESB & MouseJack flow (+ M89 NRF24 128-channel spectrum,
// M245 MouseJack deduped into M502's family per matrix, M446
// TagTinker ESL, M501 ESB Replay, M502 MouseJack Scan).
// ------------------------------------------------------------------
constexpr int kEsbChannelCount = 128;  // M89/M500 spectrum width
// A scanned ESB/MouseJack packet: 5-byte ESB address + payload.
struct EsbPacket {
    uint8_t address[5] = {};
    std::vector<uint8_t> payload;
    bool valid = false;
    bool is_mousejack = false;  // payload matches the MouseJack shape
    std::string describe() const;
};
// Parse a raw ESB frame (address 5 B + payload >= 1 B). MouseJack
// shape: payload[0] in {0x00..0x0F} framing with a trailing checksum
// byte equal to the XOR of the preceding payload bytes — the check
// the ESP32-DIV scanner applies before calling a frame MouseJack.
EsbPacket esb_parse(const uint8_t *data, std::size_t len);
// M446 TagTinker ESL: electronic shelf labels speak ESB on the same
// NRF24 plan; an ESL frame is an ESB packet whose payload starts
// with the ESL sync byte 0xA5.
bool esb_is_esl(const EsbPacket &p);

// ------------------------------------------------------------------
// M72 Remote-ID spoofing / transmission (flow-step beside M37 FPV
// Watch; Blue pair = M109 Drone Remote ID detection). PROPRIETARY
// upstream (HaleHound) — inspiration only; this descriptor + the
// validation below are our own design.
// ------------------------------------------------------------------
struct RemoteIdFrame {
    char uas_id[20] = {};   // serial-style UAS ID, 1..20 chars
    double lat = 0, lon = 0;
    int32_t altitude_m = 0;
};
bool remote_id_valid(const RemoteIdFrame &f);

// ------------------------------------------------------------------
// M556 — FPV per-tier alert detail (detail element of M37 FPV
// Watch): distinct audio tone + heartbeat interval per tier, chosen
// by the STRONGEST lock's RSSI. Tier table is this repo's (Flock-You
// MIT winner contributed the tier concept).
// ------------------------------------------------------------------
struct TierAlert {
    int tier = 0;              // 0 = no lock, 1..3 ascending strength
    const char *name = "none";
    uint16_t beep_hz = 0;      // 0 = silent
    uint16_t beep_ms = 0;
    uint16_t heartbeat_ms = 0; // LED/buzzer heartbeat period, 0 = off
};
TierAlert fpv_tier_for_rssi(uint8_t strongest_rssi_pct);

}  // namespace redrf
