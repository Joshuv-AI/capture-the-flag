#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Capture/Recorder lane — Konan lane, Dec 24, 2026. The field
// research instrument: when Joshua is near real hardware, the DEVICE
// does the acquiring. Three recorders, one file format, one
// importer.
//
//   1. ESL/RF session recorder  — BLE adv/GATT + IR timing dumps:
//      raw exchanges tagged (medium, vendor-guess, timestamps) and
//      ring-buffered, then flushed to SD as `ctfcap` v1 files.
//   2. Forecourt/console logger — ASCII line protocol sniffer
//      (ATG TLS grammar + any "\r\n"-terminated console on TCP):
//      records request/response pairings verbatim to ctfcap.
//   3. Framing LAN recorder — first-lines capture from arbitrary TCP
//      ports (McGrew-style POS console planes) into the same format.
//
// FILE FORMAT `ctfcap` v1 (ours, text, git-friendly):
//   CTFCAP1
//   H meta key=value            (header: device, medium, started_utc...)
//   R ts_ms med vendor dir hex  (one record: timestamp, medium,
//                                vendor guess, dir in|out, payload hex)
// Text + hex payloads: diffable, greppable, pack-pipe compatible.
//
// IMPORTER: ingest_ctfcap() parses a capture and (a) classifies
// known structures (ATG replies parse through the atg core), (b)
// counts media/vendors, (c) emits codec-development notes — the
// promotion path from near-hardware session to grounded codec.
//
// Honest limits recorded: capture != a codec. Nothing here invents
// radio bytes; the recorder is the evidence collector the grounding
// passes needed.

namespace ctfcap {

enum class Medium : uint8_t {
    kBle = 0, kIr, kTcpConsole, kTcpGeneric, kSubGhz, kUnknown
};

const char *medium_name(Medium m);

enum class Dir : uint8_t { kIn = 0, kOut };

struct Record {
    uint32_t ts_ms = 0;
    Medium medium = Medium::kUnknown;
    Dir dir = Dir::kIn;
    uint8_t vendor_guess = 0;   // esl::Vendor value or 0=unknown
    std::vector<uint8_t> payload;
    // Optional ASCII projection (console mediums): verbatim line.
    std::string ascii_note;
};

// -------------------------------------------------------- recorder
class Recorder {
public:
    explicit Recorder(std::size_t ring_capacity_records = 512);

    void reset();
    bool add(Medium m, Dir d, uint8_t vendor_guess, uint32_t ts_ms,
             const uint8_t *data, std::size_t len, const char *ascii = "");
    bool add_hex(Medium m, Dir d, uint8_t vendor_guess, uint32_t ts_ms,
                 const std::string &hex, const char *ascii = "");

    std::size_t count() const { return ring_.size(); }
    bool overflowed() const { return overflowed_; }

    // Flush to the ctfcap v1 text image (device lane writes it to SD
    // via LogStore verified-write; host lane returns the string).
    std::string flush_to_ctfcap(const std::string &meta_device,
                                const std::string &meta_medium_note) const;

private:
    std::vector<Record> ring_;
    std::size_t capacity_;
    bool overflowed_ = false;
};

// ------------------------------------------------------ console pair
// Forecourt/logger convenience: pair a request with its response into
// one Recorder (two records, shared close timestamps) and keep a
// rolling verbatim transcript (ASCII console lanes love grep).
class ConsoleLogger {
public:
    void log_request(const std::string &line, uint32_t ts_ms);
    void log_response(const std::string &line, uint32_t ts_ms);
    // Registers a callback-free sink: this class OWNS a Recorder.
    Recorder &recorder() { return rec_; }
    const std::string &transcript() const { return transcript_; }
private:
    Recorder rec_{256};
    std::string transcript_;
};

// --------------------------------------------------------- importer
struct ImportStats {
    uint32_t records = 0;
    uint32_t atg_replies_parsed = 0;   // classified by atg core
    uint32_t atg_tank_rows = 0;
    uint32_t errors = 0;               // malformed lines (counted,
                                       // never fatal)
    bool header_ok = false;
};

// Ingest a ctfcap image (from SD or host); classifies what our
// parsers know, counts the rest. Never throws on junk lines.
ImportStats ingest_ctfcap(const std::string &text);

// Codec-note extraction: for ESL-medium captures, surface the distinct
// payload length classes + first-bytes histograms per vendor guess —
// the structure a codec author needs most. Deterministic.
struct CodecNote {
    uint8_t vendor_guess = 0;
    std::vector<std::size_t> length_classes;   // distinct payload lens
    std::vector<std::string> leading_bytes;    // hex, first 4 bytes
};
std::vector<CodecNote> codec_notes_esl(const std::string &text);

}  // namespace ctfcap
