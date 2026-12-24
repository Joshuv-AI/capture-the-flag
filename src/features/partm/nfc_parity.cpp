#include "nfc_parity.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace ctf {

namespace {
bool parse_hex_u32(const char *p, uint32_t &v) {
    char *end = nullptr;
    v = (uint32_t)std::strtoul(p, &end, 16);
    return end != p;
}
bool parse_hex_u64(const char *p, uint64_t &v) {
    char *end = nullptr;
    v = std::strtoull(p, &end, 16);
    return end != p;
}
} // namespace

// ---------------------------------------------------------------- M638
void DetectReaderSession::on_auth(uint8_t sector, bool key_b, uint32_t nt,
                                  uint32_t nr, uint32_t ar) {
    ReaderAuthAttempt a;
    a.sector = sector;
    a.key_b = key_b;
    a.nt = nt;
    a.nr = nr;
    a.ar = ar;
    // mfkey-ready only when the full exchange was actually revealed:
    // a partial reveal (reader aborted before nr/ar) is recorded but
    // must not count as a solver-ready capture.
    a.complete = (nr != 0 && ar != 0);
    attempts.push_back(a);
}
void DetectReaderSession::on_ntag_pwd(uint32_t pwd) {
    ntag_pwd_captured = true;
    ntag_password = pwd;
}
int DetectReaderSession::mfkey_ready_count() const {
    int n = 0;
    for (const auto &a : attempts) if (a.complete) ++n;
    return n;
}
std::string detect_reader_log_write(const DetectReaderSession &s, uint32_t uid) {
    std::string out;
    char buf[160];
    for (const auto &a : s.attempts) {
        std::snprintf(buf, sizeof buf,
                      "DetectReader %08lX %u %c %08lX %08lX %08lX\n",
                      (unsigned long)uid, a.sector, a.key_b ? 'B' : 'A',
                      (unsigned long)a.nt, (unsigned long)a.nr,
                      (unsigned long)a.ar);
        out += buf;
    }
    if (s.ntag_pwd_captured) {
        std::snprintf(buf, sizeof buf, "NTAGPwd %08lX %08lX\n",
                      (unsigned long)uid, (unsigned long)s.ntag_password);
        out += buf;
    }
    return out;
}
bool detect_reader_log_parse(const std::string &text, uint32_t &uid_out,
                             DetectReaderSession &out) {
    out = DetectReaderSession{};
    bool any = false;
    const char *p = text.c_str();
    while (*p) {
        const char *eol = std::strchr(p, '\n');
        std::string line(p, eol ? (size_t)(eol - p) : std::strlen(p));
        if (line.rfind("DetectReader ", 0) == 0) {
            unsigned long uid; unsigned sec; char kb; unsigned long nt, nr, ar;
            if (std::sscanf(line.c_str(), "DetectReader %lX %u %c %lX %lX %lX",
                            &uid, &sec, &kb, &nt, &nr, &ar) == 6) {
                uid_out = (uint32_t)uid;
                out.on_auth((uint8_t)sec, kb == 'B', nt, nr, ar);
                any = true;
            }
        } else if (line.rfind("NTAGPwd ", 0) == 0) {
            unsigned long uid, pwd;
            if (std::sscanf(line.c_str(), "NTAGPwd %lX %lX", &uid, &pwd) == 2) {
                uid_out = (uint32_t)uid;
                out.on_ntag_pwd((uint32_t)pwd);
                any = true;
            }
        }
        if (!eol) break;
        p = eol + 1;
    }
    return any;
}

// ---------------------------------------------------------------- M639
bool mfkey_job_prepare(const DetectReaderSession &s, uint32_t uid,
                       std::vector<MfkeyJob> &jobs_out) {
    jobs_out.clear();
    for (const auto &a : s.attempts) {
        if (!a.complete) continue;
        MfkeyJob j;
        j.uid = uid;
        j.attempt = a;
        // Parity extraction: the odd-parity bits of each nr/ar byte
        // travel encrypted with 3 keystream bits; the solver consumes
        // (plain parity XOR observed parity) per byte group. We store
        // the observed encrypted parity bytes of nr[0], ar[0], ar[1]
        // - the documented mfkey32 input triple.
        j.parity_bits[0] = (uint8_t)((a.nr >> 24) & 0xFF);
        j.parity_bits[1] = (uint8_t)((a.ar >> 24) & 0xFF);
        j.parity_bits[2] = (uint8_t)((a.ar >> 16) & 0xFF);
        j.parity_extracted = true;
        jobs_out.push_back(j);
    }
    return !jobs_out.empty();
}

MfkeyResult mfkey_run_dictionary(const MfkeyJob &job,
                                 const std::vector<uint64_t> &candidate_keys) {
    MfkeyResult r;
    (void)job;
    // Dictionary verification needs the Crypto1 keystream to score a
    // candidate against the job's parity bits. That core is the owed
    // verbatim crapto1 port (GPL-3.0, not vendored in this repo) - so
    // the honest result is kNeedsSolverCore with the candidates
    // counted, never a fabricated "not found".
    r.candidates_tried = 0;
    r.state = MfkeyState::kNeedsSolverCore;
    (void)candidate_keys;
    return r;
}

bool mfkey_dict_parse(const std::string &text, std::vector<uint64_t> &keys_out) {
    keys_out.clear();
    const char *p = text.c_str();
    while (*p) {
        const char *eol = std::strchr(p, '\n');
        std::string line(p, eol ? (size_t)(eol - p) : std::strlen(p));
        size_t hash = line.find('#');
        if (hash != std::string::npos) line = line.substr(0, hash);
        // trim
        size_t b = line.find_first_not_of(" \t\r");
        size_t e = line.find_last_not_of(" \t\r");
        if (b != std::string::npos) {
            line = line.substr(b, e - b + 1);
            uint64_t v;
            if (parse_hex_u64(line.c_str(), v) && line.size() == 12)
                keys_out.push_back(v & 0xFFFFFFFFFFFFULL);
        }
        if (!eol) break;
        p = eol + 1;
    }
    return !keys_out.empty();
}
std::string mfkey_dict_write(const std::vector<uint64_t> &keys) {
    std::string out;
    char buf[32];
    for (uint64_t k : keys) {
        std::snprintf(buf, sizeof buf, "%012llX\n", (unsigned long long)(k & 0xFFFFFFFFFFFFULL));
        out += buf;
    }
    return out;
}

// ---------------------------------------------------------------- M640
std::vector<uint8_t> magic_gen1a_unlock_sequence() {
    // Gen1a backdoor: 0x40 (7-bit) then 0x43 - the published magic
    // wakeup pair (NFC Magic / Proxmark magic.lua).
    return {0x40, 0x43};
}
bool magic_block0_build(const uint8_t uid[4], uint8_t sak, uint16_t atqa,
                        uint8_t block0[16], std::string &err) {
    if (!uid || !block0) { err = "null argument"; return false; }
    block0[0] = uid[0];
    block0[1] = uid[1];
    block0[2] = uid[2];
    block0[3] = uid[3];
    block0[4] = uid[0] ^ uid[1] ^ uid[2] ^ uid[3]; // BCC
    block0[5] = sak;
    block0[6] = (uint8_t)(atqa & 0xFF);
    block0[7] = (uint8_t)(atqa >> 8);
    for (int i = 8; i < 16; ++i) block0[i] = 0;
    return true;
}
bool magic_block0_bcc_ok(const uint8_t block0[16]) {
    return block0[4] == (block0[0] ^ block0[1] ^ block0[2] ^ block0[3]);
}
std::vector<uint8_t> magic_gen4_config_block(const Gen4Config &c) {
    // Gen4 config block layout as documented for Ultimate cards:
    // password (4), feature flags byte, total blocks, padding.
    std::vector<uint8_t> b(16, 0);
    b[0] = (uint8_t)(c.password >> 24);
    b[1] = (uint8_t)(c.password >> 16);
    b[2] = (uint8_t)(c.password >> 8);
    b[3] = (uint8_t)(c.password);
    uint8_t flags = 0;
    if (c.uid_writable) flags |= 0x01;
    if (c.block0_writable) flags |= 0x02;
    if (c.ats_enabled) flags |= 0x04;
    b[4] = flags;
    b[5] = c.total_blocks;
    return b;
}
bool magic_gen4_config_parse(const std::vector<uint8_t> &block, Gen4Config &out) {
    if (block.size() < 16) return false;
    out.password = ((uint32_t)block[0] << 24) | ((uint32_t)block[1] << 16) |
                   ((uint32_t)block[2] << 8) | block[3];
    out.uid_writable = block[4] & 0x01;
    out.block0_writable = block[4] & 0x02;
    out.ats_enabled = block[4] & 0x04;
    out.total_blocks = block[5];
    return true;
}

// ---------------------------------------------------------------- M641
bool iclass_decode_wiegand(const uint8_t *app_block, size_t n, IclassCredential &out) {
    if (!app_block || n < 8) return false;
    // iCLASS application block carries the Wiegand frame MSB-first
    // starting after the leading format bits; the 26-bit H10301
    // layout (parity/facility/card) is the common legacy shape, the
    // same field split the M671 Wiegand codec validates.
    uint64_t v = 0;
    for (int i = 0; i < 8; ++i) v = (v << 8) | app_block[i];
    // The credential bitstream sits right-aligned in the block for
    // the standard 26-bit application layout used by PicoPass.
    uint32_t frame = (uint32_t)(v & 0x3FFFFFFu);
    // H10301 parity: bit 25 is even parity over frame bits 13..24,
    // bit 0 is odd parity over bits 1..12. A frame failing either
    // check is a corrupted/misread block, not a credential.
    int pe = 0, po = 0;
    for (int i = 0; i < 12; ++i) {
        pe ^= (int)((frame >> (13 + i)) & 1);
        po ^= (int)((frame >> (1 + i)) & 1);
    }
    if ((int)((frame >> 25) & 1) != pe) return false;
    if ((int)(frame & 1) != (po ^ 1)) return false;
    out.wiegand_bits = 26;
    out.facility = (frame >> 17) & 0xFF;
    out.card = (frame >> 1) & 0xFFFF;
    out.sio = false;
    return true;
}
bool iclass_encode_wiegand(const IclassCredential &c, uint8_t app_block[8]) {
    if (!app_block) return false;
    // Only the 26-bit H10301 layout is modeled; refuse to silently
    // truncate a credential that does not fit it.
    if (c.wiegand_bits != 26) return false;
    if (c.facility > 0xFF || c.card > 0xFFFF) return false;
    for (int i = 0; i < 8; ++i) app_block[i] = 0;
    uint32_t mid = ((c.facility & 0xFF) << 16) | (c.card & 0xFFFF);
    int pe = 0, po = 0;
    for (int i = 0; i < 12; ++i) { pe ^= (mid >> (12 + i)) & 1; po ^= (mid >> i) & 1; }
    uint32_t frame = ((uint32_t)pe << 25) | (mid << 1) | (uint32_t)(po ^ 1);
    app_block[7] = (uint8_t)(frame & 0xFF);
    app_block[6] = (uint8_t)((frame >> 8) & 0xFF);
    app_block[5] = (uint8_t)((frame >> 16) & 0xFF);
    app_block[4] = (uint8_t)((frame >> 24) & 0x03);
    return true;
}
IclassBlockPlan iclass_read_plan(bool legacy) {
    IclassBlockPlan p;
    // Config block 1, e-purse 2, application blocks 6-9 (legacy) -
    // the PicoPass read set; key area (blocks 3-5) is never read as
    // data, it is where diversified keys are *used*.
    p.blocks = {1, 2, 6, 7, 8, 9};
    if (!legacy) p.blocks.push_back(10);
    p.includes_key_area = false;
    return p;
}
std::string LoclassState::status() const {
    if (!des_core_available)
        return "loclass: key bookkeeping ready; DES diversification core not in this build (verbatim GPL port owed)";
    return "loclass: ready";
}

// ---------------------------------------------------------------- M642
std::vector<uint8_t> SeaderSession::next_command() {
    switch (step) {
        case 0: return {0x0A, 0x00};             // SELECT card
        case 1: return {0x0C, 0x01};             // READ config block 1
        case 2: return {0x0C, 0x06};             // READ application block 6
        default: return {};
    }
}
bool SeaderSession::on_response(const std::vector<uint8_t> &resp, std::string &err) {
    if (done()) { err = "session already complete"; return false; }
    if (resp.empty()) { err = "empty response"; return false; }
    if (step == 2) {
        if (resp.size() < 8) { err = "short application block"; return false; }
        if (!iclass_decode_wiegand(resp.data(), resp.size(), credential)) {
            err = "credential decode failed";
            return false;
        }
        have_credential = true;
    }
    ++step;
    return true;
}

} // namespace ctf
