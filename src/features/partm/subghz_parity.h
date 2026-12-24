#pragma once
// Lane 5 Part M - Sub-GHz parity family: M646-M654. All flow-steps of
// the M105 Sub-GHz capture/replay anchor (or tiles named on their
// rows), gated on a sub-GHz radio adapter (AdapterKind::kSubGhz);
// M652 additionally gates its position fields on GPS. The logic here
// is protocol/data layer: encoders, decoders, file formats, state
// machines. Actual CC1101 register driving is the existing Red RF
// lane's adapter surface - bench-owed there, not duplicated here.
//
// Sources (docs/PROVENANCE.md): Flipper Zero official firmware
// subghz (GPL-3.0, in pool), Unleashed firmware (GPL-3.0), Momentum
// firmware (GPL-3.0), darmiel playlist catalog app (license check at
// build - behavior modeled only). Keeloq cipher is the published
// Microchip algorithm (public spec, HCS300 family datasheets).
#include <cstdint>
#include <string>
#include <vector>

#include "features/tools/tools_residual.h" // SubFile .sub parse/write (M112)

namespace ctf {

// ---------------------------------------------------------------- M646
struct FreqSample { uint32_t freq_hz; int rssi_dbm; };
struct FreqPeak { uint32_t freq_hz; int rssi_dbm; bool present; };
// Strongest-signal peak across the scanned sub-GHz bands; a peak must
// clear the noise floor by min_rise_db to count (no phantom peaks).
FreqPeak freq_analyzer_peak(const std::vector<FreqSample> &samples,
                            int noise_floor_dbm, int min_rise_db);

// ---------------------------------------------------------------- M647
// Add Manually: build a working protocol key without capturing one.
struct SubghzKeySpec {
    std::string protocol; // Gate TX, Nice Flo, CAME, DoorHan, Keeloq, Security+, FAAC SLH
    uint64_t key = 0;     // fixed/serial portion
    uint32_t counter = 0; // rolling counter where the protocol has one
    uint8_t button = 0;
    uint64_t learn_key = 0; // Keeloq learn / manufacturer key input
    uint32_t seed = 0;      // FAAC SLH seed entry
};
bool subghz_key_build(const SubghzKeySpec &spec, SubFile &out, std::string &err);
int subghz_manual_protocol_count();
const char *subghz_manual_protocol_at(int i);
// Keeloq block cipher (published algorithm) - the rolling-code core
// several protocols in this family share.
uint32_t keeloq_encrypt(uint32_t plain, uint64_t key);
uint32_t keeloq_decrypt(uint32_t crypt, uint64_t key);
// Keeloq 66-bit frame: 32 encrypted + 28 fixed + button/status bits.
bool keeloq_frame_build(uint64_t key, uint32_t serial, uint16_t counter,
                        uint8_t button, uint64_t &frame_out);
bool keeloq_frame_parse(uint64_t frame, uint64_t key, uint32_t &serial,
                        uint16_t &counter, uint8_t &button);

// ---------------------------------------------------------------- M648
struct WeatherReading {
    std::string protocol;
    int sensor_id = 0;
    int channel = 0;
    double temp_c = 0;
    int humidity_pct = -1;   // -1 = sensor has no humidity
    double pressure_hpa = 0; // 0 = none
    double wind_kmh = -1;    // -1 = none
    bool battery_low = false;
    bool valid = false;
};
int weather_protocol_count();
const char *weather_protocol_at(int i);
// Decode a demodulated bit frame for the named protocol. Real
// layouts: Nexus-TH, Oregon Scientific v2/v3, Acurite 592TXR class.
// The remaining registry protocols decode their documented ID/temp
// fields where the layout is public and report valid=false with the
// raw frame preserved otherwise - never invented values.
WeatherReading weather_decode(const std::string &protocol,
                              const std::vector<uint8_t> &bits);

// ---------------------------------------------------------------- M649
struct SubRemote {
    // 5 slots, each bound to a saved .sub path (Flipper Sub-GHz
    // Remote model). Persisted as a simple key file.
    std::string slot_path[5];
    bool set_slot(int slot, const std::string &path, std::string &err);
    std::string save() const;
    bool load(const std::string &text, std::string &err);
    int bound_count() const;
};

// ---------------------------------------------------------------- M650
struct PlaylistItem { std::string path; uint32_t delay_ms; };
bool playlist_parse(const std::string &text, std::vector<PlaylistItem> &out,
                    std::string &err);
std::string playlist_write(const std::vector<PlaylistItem> &items);
uint64_t playlist_total_delay_ms(const std::vector<PlaylistItem> &items);

// ---------------------------------------------------------------- M651
// Sub-GHz Chat: small framed text packets (preamble, length, CRC-16)
// with fragmentation for messages longer than one frame.
struct ChatPacket {
    uint8_t seq = 0;
    bool more = false;
    std::string text;
};
std::vector<uint8_t> chat_frame_encode(const ChatPacket &p);
bool chat_frame_decode(const std::vector<uint8_t> &frame, ChatPacket &out);
struct ChatAssembler {
    std::string partial;
    // Fragment sequencing: the first fragment of a message accepts
    // any seq; later fragments must carry the next seq (mod 64). A
    // gap or duplicate drops the partial message (partial cleared)
    // instead of silently concatenating corrupted text - feed()
    // still returns false, and the next fragment starts fresh.
    bool have_seq = false;
    uint8_t expected_seq = 0;
    bool feed(const ChatPacket &p, std::string &complete_out);
};

// ---------------------------------------------------------------- M652
struct SubdriveRecord {
    uint32_t freq_hz = 0;
    std::string protocol;
    uint64_t key = 0;
    double lat = 0, lon = 0;
    bool has_fix = false;
    uint32_t ts = 0;
};
// CSV log line (header written by subdrive_csv_header()).
std::string subdrive_csv_header();
std::string subdrive_csv_line(const SubdriveRecord &r);
bool subdrive_record_accept(const SubdriveRecord &r); // fix-quality gate

// ---------------------------------------------------------------- M653
// Rolling-code counter control: take a saved rolling-code key, edit
// its counter, write it back - with the desync guardrails the
// Unleashed counter mode documents.
struct CounterEdit {
    std::string protocol; // FAAC SLH, BFT, AN-Motors, Alutech
    uint16_t old_counter = 0;
    uint16_t new_counter = 0;
    bool would_desync = false; // new <= old for strict-increase receivers
};
bool counter_edit_apply(SubFile &sub, uint16_t new_counter, CounterEdit &report,
                        std::string &err);
int counter_protocol_count();
const char *counter_protocol_at(int i);

// ---------------------------------------------------------------- M654
// Rolling-code lab trio (Unleashed built-in apps, GPL-3.0 behavior):
struct NiceOcodeResult {
    bool found = false;
    uint32_t installer_code = 0;
    int frames_used = 0;
    // Pairing state lives in the result object (one per capture
    // session) - never in function statics, so concurrent or
    // successive sessions cannot confirm each other's frames.
    uint32_t last_fixed = 0;
    uint16_t last_counter = 0;
    bool have_last = false;
};
// Nice O-Code: the installer code is recoverable from a pair of
// captured frames whose counters differ by a known step; this models
// the frame bookkeeping + extraction over the decoded key fields.
bool nice_ocode_feed(uint64_t frame_key, uint16_t counter, NiceOcodeResult &r);
struct SecurityPinFinder {
    uint32_t next_pin = 0; // 0000..9999 walk
    bool next(uint32_t &pin_out); // false at 10000
    uint32_t tried() const { return next_pin; }
};
struct SeedCapture {
    bool have_seed = false;
    uint32_t seed = 0;
    uint16_t counter = 0;
    // After capture, generate the next transmission block with the
    // seed as the Keeloq key (FAAC SLH / BFT seed-pair model).
    bool capture(uint32_t seed_value, uint16_t counter_value);
    uint32_t next_block() const;
};

} // namespace ctf
