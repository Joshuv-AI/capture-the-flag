// Capture/recorder lane — implementation (see ctfcap.h). Konan lane,
// Dec 24, 2026.
#include "features/red/ctfcap.h"
#include "features/red/atg.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <sstream>

namespace ctfcap {

const char *medium_name(Medium m) {
    switch (m) {
        case Medium::kBle: return "ble";
        case Medium::kIr: return "ir";
        case Medium::kTcpConsole: return "tcp-console";
        case Medium::kTcpGeneric: return "tcp-generic";
        case Medium::kSubGhz: return "subghz";
        default: return "unknown";
    }
}

namespace {
Medium medium_from_name(const std::string &s) {
    if (s == "ble") return Medium::kBle;
    if (s == "ir") return Medium::kIr;
    if (s == "tcp-console") return Medium::kTcpConsole;
    if (s == "tcp-generic") return Medium::kTcpGeneric;
    if (s == "subghz") return Medium::kSubGhz;
    return Medium::kUnknown;
}

std::string to_hex(const uint8_t *d, std::size_t n) {
    static const char *h = "0123456789abcdef";
    std::string s;
    s.reserve(n * 2);
    for (std::size_t i = 0; i < n; ++i) {
        s.push_back(h[d[i] >> 4]);
        s.push_back(h[d[i] & 0xF]);
    }
    return s;
}

bool from_hex(const std::string &hex, std::vector<uint8_t> &out) {
    if (hex.size() % 2 != 0) return false;
    out.clear();
    out.reserve(hex.size() / 2);
    auto nib = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (std::size_t i = 0; i + 1 < hex.size(); i += 2) {
        const int hi = nib(hex[i]), lo = nib(hex[i + 1]);
        if (hi < 0 || lo < 0) return false;
        out.push_back(static_cast<uint8_t>((hi << 4) | lo));
    }
    return true;
}

std::string sanitize_ascii(const std::string &s) {
    std::string o;
    for (char c : s) {
        const auto u = static_cast<unsigned char>(c);
        if (u >= 0x20 && u != 0x7F) o.push_back(c);
    }
    return o.substr(0, 96);
}
}  // namespace

// -------------------------------------------------------- recorder
Recorder::Recorder(std::size_t ring_capacity_records)
    : capacity_(ring_capacity_records) {}

void Recorder::reset() {
    ring_.clear();
    overflowed_ = false;
}

bool Recorder::add(Medium m, Dir d, uint8_t vendor_guess, uint32_t ts_ms,
                   const uint8_t *data, std::size_t len,
                   const char *ascii) {
    if (data == nullptr && len > 0) return false;
    if (len > 512) len = 512;  // record cap: big frames truncated, noted
    Record r;
    r.ts_ms = ts_ms;
    r.medium = m;
    r.dir = d;
    r.vendor_guess = vendor_guess;
    r.payload.assign(data, data + len);
    if (ascii && *ascii) r.ascii_note = sanitize_ascii(ascii);
    if (ring_.size() >= capacity_) {
        // Ring-drop oldest (cache semantics), flag it.
        ring_.erase(ring_.begin());
        overflowed_ = true;
    }
    ring_.push_back(std::move(r));
    return true;
}

bool Recorder::add_hex(Medium m, Dir d, uint8_t vendor_guess, uint32_t ts_ms,
                       const std::string &hex, const char *ascii) {
    std::vector<uint8_t> raw;
    if (!from_hex(hex, raw)) return false;
    return add(m, d, vendor_guess, ts_ms, raw.data(), raw.size(), ascii);
}

std::string Recorder::flush_to_ctfcap(
    const std::string &meta_device, const std::string &meta_medium_note) const {
    std::string o = "CTFCAP1\n";
    o += "H device=" + sanitize_ascii(meta_device) + "\n";
    if (!meta_medium_note.empty())
        o += "H note=" + sanitize_ascii(meta_medium_note) + "\n";
    char line[640];
    for (const auto &r : ring_) {
        std::snprintf(line, sizeof(line), "R %u %s %s %u %s",
                      static_cast<unsigned>(r.ts_ms), medium_name(r.medium),
                      r.dir == Dir::kIn ? "in" : "out",
                      static_cast<unsigned>(r.vendor_guess),
                      to_hex(r.payload.data(), r.payload.size()).c_str());
        o += line;
        if (!r.ascii_note.empty()) {
            o += " # ";
            o += r.ascii_note;
        }
        o += "\n";
    }
    return o;
}

// ------------------------------------------------------ console pair
void ConsoleLogger::log_request(const std::string &line, uint32_t ts_ms) {
    const std::string clean = sanitize_ascii(line);
    rec_.add(Medium::kTcpConsole, Dir::kOut, 0, ts_ms,
             reinterpret_cast<const uint8_t *>(clean.data()), clean.size(),
             clean.c_str());
    transcript_ += "> " + clean + "\n";
}

void ConsoleLogger::log_response(const std::string &line, uint32_t ts_ms) {
    const std::string clean = sanitize_ascii(line);
    rec_.add(Medium::kTcpConsole, Dir::kIn, 0, ts_ms,
             reinterpret_cast<const uint8_t *>(clean.data()), clean.size(),
             clean.c_str());
    transcript_ += "< " + clean + "\n";
}

// --------------------------------------------------------- importer
ImportStats ingest_ctfcap(const std::string &text) {
    ImportStats st;
    std::istringstream ss(text);
    std::string line;
    if (!std::getline(ss, line)) return st;
    if (line.compare(0, 7, "CTFCAP1") != 0) return st;
    st.header_ok = true;
    // Aggregate atg replies: consecutive in-records of tcp-console
    // medium concatenate into a reply blob (requests interleave; the
    // parser keys on the LAST "I10100"-heading to stay robust).
    std::string atg_blob;
    while (std::getline(ss, line)) {
        if (line.compare(0, 2, "H ") == 0) continue;
        if (line.compare(0, 2, "R ") != 0) { ++st.errors; continue; }
        const std::size_t hash = line.find(" # ");
        std::string core =
            hash == std::string::npos ? line : line.substr(0, hash);
        std::istringstream ls(core);
        std::string tk_r, tk_ts, tk_med, tk_dir, tk_vendor, tk_hex;
        if (!(ls >> tk_r >> tk_ts >> tk_med >> tk_dir >> tk_vendor >>
              tk_hex)) {
            ++st.errors;
            continue;
        }
        std::vector<uint8_t> raw;
        if (!from_hex(tk_hex, raw)) { ++st.errors; continue; }
        ++st.records;
        if (tk_med == "tcp-console" && tk_dir == "in")
            atg_blob.append(reinterpret_cast<const char *>(raw.data()),
                            raw.size());
    }
    if (!atg_blob.empty()) {
        // Take everything from the LAST occurrence of the inventory
        // heading so a leading request echo cannot demote the reply.
        const std::size_t h = atg_blob.rfind("I10100");
        const std::string tail =
            h == std::string::npos ? atg_blob : atg_blob.substr(h);
        const auto p = atg::parse_reply(tail);
        st.atg_replies_parsed =
            p.kind == atg::ReplyKind::kInventory ? 1 : 0;
        st.atg_tank_rows = p.tanks.size();
    }
    return st;
}

std::vector<CodecNote> codec_notes_esl(const std::string &text) {
    std::istringstream ss(text);
    std::string line;
    // vendor -> (length-class set, leading-4-byte set)
    std::vector<CodecNote> notes;
    auto find_or_make = [&](uint8_t v) -> CodecNote & {
        for (auto &n : notes)
            if (n.vendor_guess == v) return n;
        notes.push_back(CodecNote{});
        notes.back().vendor_guess = v;
        return notes.back();
    };
    while (std::getline(ss, line)) {
        if (line.compare(0, 2, "R ") != 0) continue;
        std::istringstream ls(line);
        std::string tk_r, tk_ts, tk_med, tk_dir, tk_vendor, tk_hex;
        if (!(ls >> tk_r >> tk_ts >> tk_med >> tk_dir >> tk_vendor >> tk_hex))
            continue;
        if (tk_med != "ble" && tk_med != "ir") continue;
        const uint8_t vend = static_cast<uint8_t>(atoi(tk_vendor.c_str()));
        CodecNote &note = find_or_make(vend);
        std::vector<uint8_t> raw;
        if (!from_hex(tk_hex, raw) || raw.empty()) continue;
        if (std::find(note.length_classes.begin(), note.length_classes.end(),
                      raw.size()) == note.length_classes.end())
            note.length_classes.push_back(raw.size());
        const std::string lead = to_hex(raw.data(),
                                        std::min<std::size_t>(raw.size(), 4));
        if (std::find(note.leading_bytes.begin(), note.leading_bytes.end(),
                      lead) == note.leading_bytes.end())
            note.leading_bytes.push_back(lead);
    }
    return notes;
}

}  // namespace ctfcap
