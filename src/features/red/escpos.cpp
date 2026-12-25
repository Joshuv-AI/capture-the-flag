// ESC/POS + PJL builders — implementation (Konan lane, Dec 24, 2026).
// Byte-exactness per the public Epson ESC/POS and HP PJL references;
// see escpos.h for provenance and honesty rules.

#include "features/red/escpos.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace escpos {

// Local stream-concat sugar for the builder style below.
inline std::vector<uint8_t> &operator+=(std::vector<uint8_t> &a,
                                        const std::vector<uint8_t> &b) {
    a.insert(a.end(), b.begin(), b.end());
    return a;
}
inline std::vector<uint8_t> &operator+=(std::vector<uint8_t> &a,
                                        std::initializer_list<uint8_t> b) {
    a.insert(a.end(), b.begin(), b.end());
    return a;
}

std::vector<uint8_t> &put(std::vector<uint8_t> &out,
                          std::initializer_list<uint8_t> b) {
    out.insert(out.end(), b.begin(), b.end());
    return out;
}

std::vector<uint8_t> init() { return {0x1B, 0x40}; }

std::vector<uint8_t> feed_lines(uint8_t n) { return {0x1B, 0x64, n}; }
std::vector<uint8_t> feed_units(uint8_t dots) { return {0x1B, 0x4A, dots}; }

std::string sanitize_text(const std::string &s) {
    std::string o;
    o.reserve(s.size());
    for (char c : s) {
        const auto u = static_cast<unsigned char>(c);
        if (u >= 0x20 && u != 0x7F) o.push_back(c);
    }
    return o;
}

std::vector<uint8_t> set_justify(Justify j) {
    return {0x1B, 0x61, static_cast<uint8_t>(j)};
}

std::vector<uint8_t> set_emphasis(bool on) {
    return {0x1B, 0x45, on ? 1u : 0u};
}

std::vector<uint8_t> set_double(bool width, bool height) {
    const uint8_t n = (width ? 0x10u : 0u) | (height ? 0x20u : 0u);
    return {0x1D, 0x21, n};
}

std::vector<uint8_t> text(const std::string &s) {
    const std::string clean = sanitize_text(s);
    return std::vector<uint8_t>(clean.begin(), clean.end());
}

std::vector<uint8_t> text_line(const std::string &s) {
    auto v = text(s);
    v.push_back(0x0A);
    return v;
}

std::vector<uint8_t> receipt_job(const ReceiptJob &j) {
    std::vector<uint8_t> o;
    o += init();
    if (!j.merchant.empty()) {
        o += set_justify(Justify::kCenter);
        o += set_emphasis(true);
        o += set_double(j.double_height_title, j.double_height_title);
        o += text_line(sanitize_text(j.merchant));
        o += set_double(false, false);
        o += set_emphasis(false);
        o += set_justify(Justify::kLeft);
    }
    for (const auto &line : j.lines) o += text_line(line);
    if (!j.barcode.empty()) {
        // GS k m [data...] — simplified Code-AUTO path: system 0-6
        // with fixed lengths; we emit UPC-A (0) when 12 digits, EAN13
        // (2) when 13, else Code128 (6) with terminator NUL.
        std::string d = sanitize_text(j.barcode);
        d.erase(std::remove_if(d.begin(), d.end(),
                               [](char c) { return c < 0x20 || c > 0x7E; }),
                d.end());
        if (d.size() == 12) {
            o += {0x1D, 0x6B, 0x00};
            o.insert(o.end(), d.begin(), d.end());
            o.push_back(0x00);
        } else if (d.size() == 13) {
            o += {0x1D, 0x6B, 0x02};
            o.insert(o.end(), d.begin(), d.end());
            o.push_back(0x00);
        } else {
            o += {0x1D, 0x6B, 0x06};
            o.insert(o.end(), d.begin(), d.end());
            o.push_back(0x00);
        }
    }
    o += feed_lines(4);
    o += cut(Cut::kPartial);
    return o;
}

std::vector<uint8_t> cut(Cut mode) { return {0x1D, 0x56, static_cast<uint8_t>(mode), 0x00}; }

std::vector<uint8_t> drawer_kick(uint8_t connector, uint16_t on_ms) {
    if (connector > 1) return {};
    // Manual: pulse time units of 2 ms; 20..500 ms typical, ext to 510.
    const uint16_t steps = on_ms / 2;
    if (steps < 10 || steps > 255) return {};
    return {0x1B, 0x70, connector, static_cast<uint8_t>(steps),
            static_cast<uint8_t>(0x50)};  // second term 0x50 ≈ 80*2ms off
}

std::vector<uint8_t> beep(uint8_t times, uint8_t interval_100ms) {
    if (times == 0) return {};
    return {0x1B, 0x28, 0x41, 0x04, 0x00, 0x30, 0x30,
            static_cast<uint8_t>(times + 0x30),
            static_cast<uint8_t>(interval_100ms + 0x30)};
}

std::vector<uint8_t> pole_text(const std::string &s) {
    std::vector<uint8_t> o;
    o += init();
    // Escape-based display: position to line 1 col 1 (very common
    // pole subset), plain text padded/capped to the 20-col class.
    const std::string clean = sanitize_text(s);
    const std::string clipped = clean.substr(0, 20);
    o += {0x1B, 0x5B, 0x30, 0x26, 0x48};  // display esc bracket variant A
    o.insert(o.end(), clipped.begin(), clipped.end());
    o.push_back(0x0A);
    return o;
}

std::vector<uint8_t> pole_two_line(const std::string &l1, const std::string &l2) {
    std::vector<uint8_t> o;
    o += init();
    o += {0x1B, 0x5B, 0x30, 0x26, 0x48};  // home
    o += text(sanitize_text(l1).substr(0, 20));
    o.push_back(0x0D);                    // carriage return: next line
    o += {0x1B, 0x5B, 0x31, 0x26, 0x48};  // second line select
    o += text(sanitize_text(l2).substr(0, 20));
    o.push_back(0x0A);
    return o;
}

std::vector<uint8_t> status_query(uint8_t category) {
    if (category < 1 || category > 4) return {};
    return {0x10, 0x04, category};
}

std::vector<uint8_t> print_diagnostic_page() {
    std::vector<uint8_t> o;
    o += init();
    o += set_justify(Justify::kCenter);
    o += text_line("---- STATUS PAGE ----");
    o += set_justify(Justify::kLeft);
    // ESC ( A - not universally present; compose via plain text but
    // keep the request shape documented: page dump = config text
    // pulled separately; here we emit the "print roll info" hints.
    o += {0x1D, 0x49, 0x01};  // GS I n — printer info transmit
    o += feed_lines(2);
    return o;
}

std::vector<uint8_t> paper_sensor_transmit(uint8_t sensor) {
    if (sensor > 4) return {};
    return {0x1D, 0x72, sensor};
}

// ---------------------------------------------------------------- PJL
namespace pjl {

namespace {
void pjl_line(std::vector<uint8_t> &o, const std::string &body) {
    o.insert(o.end(), body.begin(), body.end());
    o.push_back(0x0D);
    o.push_back(0x0A);
}
}  // namespace

std::vector<uint8_t> opener() {
    std::vector<uint8_t> o;
    o.insert(o.end(), {'%', '-', '1', '2', '3', '4', '5', 'X'});
    o.push_back(0x0D); o.push_back(0x0A);
    o.insert(o.end(), {'@', 'P', 'J', 'L'});
    o.push_back(0x0D); o.push_back(0x0A);
    o.insert(o.end(), {'@', 'P', 'J', 'L', ' ', 'C', 'O', 'M', 'M', 'E', 'N', 'T'});
    o.push_back(0x0D); o.push_back(0x0A);
    return o;
}

std::vector<uint8_t> closer() {
    std::vector<uint8_t> o;
    pjl_line(o, "@PJL EOJ");
    o.insert(o.end(), {'%', '-', '1', '2', '3', '4', '5', 'X'});
    return o;
}

std::vector<uint8_t> set_display(const std::string &msg) {
    std::vector<uint8_t> o = opener();
    std::string clean = sanitize_text(msg);
    // Quote escaping per PJL syntax: double quotes doubled.
    std::string q;
    for (char c : clean) {
        q.push_back(c);
        if (c == '"') q.push_back('"');
    }
    std::string line = "@PJL RDYMSG DISPLAY=\"" + q + "\"";
    pjl_line(o, line);
    o += closer();
    return o;
}

std::vector<uint8_t> set_ready_line_legacy(const std::string &msg) {
    // Legacy PCL-class printers: status via @PJL OPMSG.
    std::vector<uint8_t> o = opener();
    std::string clean = sanitize_text(msg);
    std::string line = "@PJL OPMSG DISPLAY=\"" + clean + "\"";
    pjl_line(o, line);
    o += closer();
    return o;
}

std::vector<uint8_t> info_id() {
    std::vector<uint8_t> o;
    o = opener();
    pjl_line(o, "@PJL INFO ID");
    // Note: INFO legs RETURN data — device lane reads the socket; the
    // closer is emitted by the transport after reading, not here.
    return o;
}

std::vector<uint8_t> info_variables() {
    std::vector<uint8_t> o = opener();
    pjl_line(o, "@PJL INFO VARIABLES");
    return o;
}

std::vector<uint8_t> info_config() {
    std::vector<uint8_t> o = opener();
    pjl_line(o, "@PJL INFO CONFIG");
    return o;
}

std::vector<uint8_t> info_filesys() {
    std::vector<uint8_t> o = opener();
    pjl_line(o, "@PJL INFO FILESYS");
    return o;
}

std::vector<uint8_t> fsquery(const std::string &path) {
    std::vector<uint8_t> o = opener();
    pjl_line(o, "@PJL FSQUERY NAME=\"" + sanitize_text(path) + "\"");
    return o;
}

std::vector<uint8_t> fsdownload(const std::string &path,
                                const std::vector<uint8_t> &blob) {
    std::vector<uint8_t> o = opener();
    pjl_line(o, "@PJL FSDOWNLOAD FORMAT:BINARY SIZE=" +
                    std::to_string(blob.size()) + " NAME=\"" +
                    sanitize_text(path) + "\"");
    o.insert(o.end(), blob.begin(), blob.end());
    o += closer();
    return o;
}

std::vector<uint8_t> fsmkdir(const std::string &path) {
    std::vector<uint8_t> o = opener();
    pjl_line(o, "@PJL FSMKDIR NAME=\"" + sanitize_text(path) + "\"");
    o += closer();
    return o;
}

std::vector<uint8_t> fsdelete(const std::string &path) {
    std::vector<uint8_t> o = opener();
    pjl_line(o, "@PJL FSDELETE NAME=\"" + sanitize_text(path) + "\"");
    o += closer();
    return o;
}

std::vector<uint8_t> set_variable(const std::string &key, const std::string &value) {
    std::vector<uint8_t> o = opener();
    pjl_line(o, "@PJL SET " + sanitize_text(key) + "=" + sanitize_text(value));
    o += closer();
    return o;
}

}  // namespace pjl

}  // namespace escpos
