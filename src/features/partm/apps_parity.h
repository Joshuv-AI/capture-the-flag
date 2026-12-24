#pragma once
// Lane 5 Part M - Tools/apps parity family:
//   M635 U2F security key        M636 FIDO2 / CTAP2 authenticator
//   M637 TOTP authenticator      M658 disk-image mount (data layer)
//   M659 .fap catalog model      M660 SD file search
//   M661 SIM800 GSM companion    M663 expansion-module ecosystem
//   M664 signal generator        M665 barcode generator
//   M666 multi converter         M667 RTTTL + WAV player (logic)
//   M668 text viewer/hex editor  M669 vibro notification channel
//   M670 tally counter
//
// Sources (docs/PROVENANCE.md): Flipper OFW u2f + hid/expansion
// (GPL-3.0, in pool); authenticator app akopachov (GPL-3.0);
// Momentum (GPL-3.0); catalog apps for M664-M670 (license check at
// build - behavior modeled, formats are the public ones: RTTTL,
// WAV/RIFF, Code 39 / EAN-13 / UPC-A symbologies, FAT12/16).
// SHA-1/HMAC-SHA1 are the RFC 3174 / RFC 2104 algorithms (needed by
// TOTP's RFC 6238 test vectors, which the host tests verify).
// U2F/FIDO2 signing goes through an injectable signer: the device
// ECDSA core is platform crypto glue; without it the authenticator
// reports kSignerUnavailable rather than emitting a fake signature.
#include <cstdint>
#include <string>
#include <vector>

namespace ctf {

// ---------------------------------------------------------------- crypto
void sha1(const uint8_t *data, size_t n, uint8_t out[20]);
void hmac_sha1(const uint8_t *key, size_t key_n, const uint8_t *data,
               size_t data_n, uint8_t out[20]);
bool base32_decode(const std::string &s, std::vector<uint8_t> &out);

// ---------------------------------------------------------------- M637
uint32_t hotp(const uint8_t *secret, size_t n, uint64_t counter, int digits);
uint32_t totp_at(const uint8_t *secret, size_t n, uint64_t unix_time,
                 int period_s = 30, int digits = 6);
struct TotpEntry {
    std::string name;
    std::vector<uint8_t> secret;
    int digits = 6;
    int period_s = 30;
};
// otpauth:// URI parse (the format authenticator apps import).
bool totp_parse_uri(const std::string &uri, TotpEntry &out, std::string &err);

// ---------------------------------------------------------------- M635
struct U2fRequest {
    uint8_t ins = 0; // 0x01 register, 0x02 authenticate, 0x03 version
    uint8_t p1 = 0;
    std::vector<uint8_t> data;
};
bool u2f_parse(const std::vector<uint8_t> &apdu, U2fRequest &out);
// Key handle: appId hash bound, wrapped with the device key via
// HMAC-SHA256 tag (ctf_crypto sha256). Signer produces the ECDSA
// signature on device; nullptr signer -> kSignerUnavailable.
enum class U2fStatus : uint8_t { kOk, kBadRequest, kSignerUnavailable, kBadKeyHandle };
struct U2fKeyHandle { std::vector<uint8_t> bytes; uint32_t counter = 0; };
U2fStatus u2f_register_handle(const uint8_t appid[32], U2fKeyHandle &out);
U2fStatus u2f_verify_handle(const uint8_t appid[32], const U2fKeyHandle &kh);
using U2fSigner = std::vector<uint8_t> (*)(const std::vector<uint8_t> &digest);
void u2f_set_signer(U2fSigner s);

// ---------------------------------------------------------------- M636
// Minimal CBOR (RFC 8949) codec: uint/int/text/bytes/array/map/bool.
struct CborValue {
    enum Type : uint8_t { kUint, kInt, kBytes, kText, kArray, kMap, kBool } type = kUint;
    uint64_t u = 0;
    int64_t i = 0;
    bool b = false;
    std::string text;
    std::vector<uint8_t> bytes;
    std::vector<CborValue> items;              // array
    std::vector<std::pair<CborValue, CborValue>> pairs; // map
};
std::vector<uint8_t> cbor_encode(const CborValue &v);
bool cbor_decode(const uint8_t *d, size_t n, CborValue &out, size_t &used);
struct Fido2Info {
    std::vector<std::string> versions = {"FIDO_2_0"};
    bool client_pin = false;
    bool resident_key = true;
    uint32_t api_level = 1;
};
CborValue fido2_get_info(const Fido2Info &info);
struct ResidentKey {
    std::string rp_id;
    std::vector<uint8_t> user_id;
    uint32_t sign_count = 0;
};
struct ResidentKeyStore {
    std::vector<ResidentKey> keys;
    bool add(const ResidentKey &k, std::string &err);
    const ResidentKey *find(const std::string &rp_id) const;
    std::string save() const;
    bool load(const std::string &text);
};

// ---------------------------------------------------------------- M658
struct FatImage {
    uint16_t bytes_per_sector = 0;
    uint8_t sectors_per_cluster = 0;
    uint16_t root_entries = 0;
    uint32_t total_sectors = 0;
    bool valid = false;
};
bool fat_parse_boot(const uint8_t *img, size_t n, FatImage &out);
struct FatDirEntry { std::string name; uint32_t size = 0; bool dir = false; };
// Lists the root directory of a FAT12/16 image held in memory (the
// mount's data layer; USB mass-storage serving is platform glue).
bool fat_list_root(const uint8_t *img, size_t n, const FatImage &fs,
                   std::vector<FatDirEntry> &out);

// ---------------------------------------------------------------- M659
struct FapManifest {
    std::string appid;
    std::string name;
    std::string version;
    int api_major = 0, api_minor = 0;
    std::string category;
};
bool fap_manifest_parse(const std::string &text, FapManifest &out, std::string &err);
enum class FapCompat : uint8_t { kCompatible, kApiTooNew, kApiTooOld, kMalformed };
FapCompat fap_check(const FapManifest &m, int dev_major, int dev_minor);
struct FapCatalog {
    std::vector<FapManifest> available;
    std::vector<std::string> installed_ids;
    bool install(const std::string &appid, std::string &err);
    bool remove(const std::string &appid);
};

// ---------------------------------------------------------------- M660
// Case-insensitive substring + glob search across an SD path listing.
std::vector<std::string> sd_search(const std::vector<std::string> &paths,
                                   const std::string &query);

// ---------------------------------------------------------------- M661
struct Sim800State {
    bool registered = false;
    int rssi = 0; // 0-31, 99 unknown
    std::string last_sms_sender;
    std::string last_sms_body;
};
bool sim800_parse_csq(const std::string &resp, Sim800State &st);
bool sim800_parse_creg(const std::string &resp, Sim800State &st);
bool sim800_parse_cmgr(const std::string &resp, Sim800State &st);
std::string sim800_cmd_sms_send(const std::string &number); // AT+CMGS prelude
std::string sim800_cmd_ussd(const std::string &code);        // AT+CUSD
std::string sim800_cmd_call(const std::string &number);      // ATD

// ---------------------------------------------------------------- M663
struct ExpansionModule {
    std::string kind; // "video-game" class descriptor
    bool hdmi_out = false;
    bool imu = false;
    bool module_apps = false;
    bool detected = false;
};
// Module descriptor parse (the expansion service's identify step).
bool expansion_identify(const std::vector<uint8_t> &id_block, ExpansionModule &out);

// ---------------------------------------------------------------- M664
struct PwmPlan {
    uint32_t freq_hz = 0;
    int duty_pct = 0;
    int resolution_bits = 0;
    bool feasible = false;
};
// LEDC-class plan: resolution from the 80 MHz APB clock budget.
PwmPlan pwm_plan(uint32_t freq_hz, int duty_pct);
// Clock-out divider for a target frequency from the APB clock.
uint32_t clockout_divider(uint32_t target_hz);

// ---------------------------------------------------------------- M665
// Bar width patterns as module strings ('1' = bar, '0' = space run
// unit) at symbology level.
std::string barcode_code39(const std::string &text, std::string &err);
std::string barcode_ean13(const std::string &digits12, std::string &err);
std::string barcode_upca(const std::string &digits11, std::string &err);
int ean13_check_digit(const std::string &digits12);

// ---------------------------------------------------------------- M666
bool convert_units(const std::string &kind, double value,
                   const std::string &from, const std::string &to, double &out);
// Resistor color code: value from 3-4 color names, colors from value.
std::string resistor_colors(double ohms, int tolerance_pct);
bool resistor_value(const std::vector<std::string> &colors, double &ohms,
                    int &tolerance_pct);

// ---------------------------------------------------------------- M667
struct RtttlNote { int freq_hz = 0; int dur_ms = 0; bool rest = false; };
bool rtttl_parse(const std::string &song, std::vector<RtttlNote> &out,
                 std::string &err);
struct WavInfo {
    int channels = 0, sample_rate = 0, bits = 0;
    uint32_t data_bytes = 0;
    bool valid = false;
};
WavInfo wav_parse_header(const uint8_t *d, size_t n);

// ---------------------------------------------------------------- M668
struct TextPager {
    std::string text;
    int page_lines = 8;
    int page_count() const;
    std::string page(int idx) const;
};
std::string hex_dump(const uint8_t *d, size_t n, uint32_t base_addr);
struct HexEditor {
    std::vector<uint8_t> data;
    bool set_byte(size_t off, uint8_t v);
    bool dirty = false;
};

// ---------------------------------------------------------------- M669
struct VibroPattern { std::vector<int> pulses_ms; }; // on/off alternating
VibroPattern vibro_pattern_for(const std::string &alert_class);
struct VibroChannel {
    bool motor_present = false; // AdapterKind::kVibro at the screen layer
    int queued = 0;
    bool enqueue(const std::string &alert_class); // false when no motor (grayed)
};

// ---------------------------------------------------------------- M670
struct Tally {
    int count = 0;
    int target = 0;
    void inc() { ++count; }
    void dec() { if (count > 0) --count; }
    void reset() { count = 0; }
    bool at_target() const { return target > 0 && count >= target; }
    std::string save() const;
    bool load(const std::string &s);
};

} // namespace ctf
