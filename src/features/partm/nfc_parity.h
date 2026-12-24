#pragma once
// Lane 5 Part M - NFC parity family: M638 + M639 + M640 + M641 + M642.
// Flow-steps of the M318 NFC/RFID toolkit, gated on an NFC front-end
// (AdapterKind::kNfc) except M639, which is pure computation over
// captures M638 produces.
//
// Sources (docs/PROVENANCE.md): Flipper Zero official firmware nfc /
// mfkey (GPL-3.0, in pool), noproto/FlipperMfkey (GPL-3.0), the NFC
// Magic catalog app (license check at build - behavior modeled, no
// code taken), bettse/picopass + bettse/seader (GPL-3.0).
//
// Honest scope, same pattern as Lane 4's M246: the crapto1 keystream
// solver core (M639) and the loclass DES diversification core (M641)
// port verbatim from their GPL upstreams at integration time - those
// sources are NOT vendored in this repo, so this lane builds the
// complete surrounding pipeline (capture records, log formats, parity
// extraction, key-file interop, credential codecs, session state
// machines) and reports the solver state plainly instead of faking a
// recovery. Everything else here is real, host-tested logic.
#include <cstdint>
#include <string>
#include <vector>

namespace ctf {

// ---------------------------------------------------------------- M638
// Detect Reader: the device emulates a card; a real reader trying to
// authenticate reveals its nonces (and, for NTAG, its password).
struct ReaderAuthAttempt {
    uint8_t sector = 0;
    bool key_b = false;
    uint32_t nt = 0; // reader nonce (encrypted on air, stored as seen)
    uint32_t nr = 0;
    uint32_t ar = 0;
    bool complete = false; // nt+nr+ar all captured = mfkey-ready
};
struct DetectReaderSession {
    std::vector<ReaderAuthAttempt> attempts;
    bool ntag_pwd_captured = false;
    uint32_t ntag_password = 0; // NTAG PWD_AUTH password, revealed in clear
    void on_auth(uint8_t sector, bool key_b, uint32_t nt, uint32_t nr, uint32_t ar);
    void on_ntag_pwd(uint32_t pwd);
    int mfkey_ready_count() const;
};
// Flipper mfkey nonce log line format (write + parse round-trip).
std::string detect_reader_log_write(const DetectReaderSession &s, uint32_t uid);
bool detect_reader_log_parse(const std::string &text, uint32_t &uid_out,
                             DetectReaderSession &out);

// ---------------------------------------------------------------- M639
struct MfkeyJob {
    uint32_t uid = 0;
    ReaderAuthAttempt attempt;
    // Parity keystream bits extracted from the transcript: in the
    // Mifare Classic auth, the 3 parity bits sent with nr/ar bytes
    // are keystream-encrypted - they are the mfkey32 solver's input.
    uint8_t parity_bits[3] = {0, 0, 0};
    bool parity_extracted = false;
};
bool mfkey_job_prepare(const DetectReaderSession &s, uint32_t uid,
                       std::vector<MfkeyJob> &jobs_out);
// Solver state: kNotRun until run; the crapto1 core is the verbatim
// port owed at integration (see header). Dictionary verification of
// a candidate key against a job ALSO needs that core (scoring a key
// means running its Crypto1 keystream against the extracted parity
// bits), so mfkey_run_dictionary honestly reports kNeedsSolverCore
// until the port lands - it never fabricates a found/not-found.
enum class MfkeyState : uint8_t { kNotRun, kNeedsSolverCore, kKeyFound, kExhausted };
struct MfkeyResult {
    MfkeyState state = MfkeyState::kNotRun;
    uint64_t key = 0; // valid when state == kKeyFound (48-bit)
    int candidates_tried = 0;
};
MfkeyResult mfkey_run_dictionary(const MfkeyJob &job,
                                 const std::vector<uint64_t> &candidate_keys);
// Mifare Classic user dictionary file (Flipper format: hex keys, one
// per line, comments with #) - parse + write round-trip.
bool mfkey_dict_parse(const std::string &text, std::vector<uint64_t> &keys_out);
std::string mfkey_dict_write(const std::vector<uint64_t> &keys);

// ---------------------------------------------------------------- M640
enum class MagicKind : uint8_t { kGen1a, kGen2Cuid, kGen4 };
// Gen1a backdoor: the 7-bit/8-bit unlock command pair.
std::vector<uint8_t> magic_gen1a_unlock_sequence();
// Block 0 construction with correct BCC (UID XOR) and SAK/ATQA.
bool magic_block0_build(const uint8_t uid[4], uint8_t sak, uint16_t atqa,
                        uint8_t block0[16], std::string &err);
bool magic_block0_bcc_ok(const uint8_t block0[16]);
// Gen4 (Ultimate) configuration record: password + feature flags.
struct Gen4Config {
    uint32_t password = 0x00000000;
    bool uid_writable = true;
    bool block0_writable = true;
    bool ats_enabled = false;
    uint8_t total_blocks = 64;
};
std::vector<uint8_t> magic_gen4_config_block(const Gen4Config &c);
bool magic_gen4_config_parse(const std::vector<uint8_t> &block, Gen4Config &out);

// ---------------------------------------------------------------- M641
// HID iCLASS credential model (legacy + SE/SIO bit layouts) over the
// card application data the PicoPass app reads/writes/emulates.
struct IclassCredential {
    uint32_t facility = 0;
    uint32_t card = 0;
    int wiegand_bits = 26;
    bool sio = false; // SE / SIO-encoded payload present
};
bool iclass_decode_wiegand(const uint8_t *app_block, size_t n, IclassCredential &out);
bool iclass_encode_wiegand(const IclassCredential &c, uint8_t app_block[8]);
// Card memory map the app presents: which blocks the read/write/
// emulate plan touches (config, e-purse, application areas).
struct IclassBlockPlan { std::vector<int> blocks; bool includes_key_area = false; };
IclassBlockPlan iclass_read_plan(bool legacy);
// Loclass: the diversification needs the reader's key + DES - the
// elite/standard key dictionary bookkeeping is implemented here; the
// DES core itself is the owed verbatim port (see header).
struct LoclassState {
    std::vector<uint64_t> elite_keys;    // recovered/known elite keys
    std::vector<uint64_t> standard_keys; // known standard keys
    bool des_core_available = false;     // honest: false in this build
    std::string status() const;
};

// ---------------------------------------------------------------- M642
// Seader: emulates an iCLASS SE reader. Builds the interrogation
// command sequence and folds card responses into a credential record.
struct SeaderSession {
    int step = 0; // 0 select, 1 read config, 2 read app, 3 done
    std::vector<uint8_t> next_command();
    bool on_response(const std::vector<uint8_t> &resp, std::string &err);
    bool done() const { return step >= 3; }
    IclassCredential credential;
    bool have_credential = false;
};

} // namespace ctf
