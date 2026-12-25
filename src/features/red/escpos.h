#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// ESC/POS + PJL printers/peripherals — pure logic core (Konan lane,
// Dec 24, 2026). LVGL-free and socket-free: every builder is a byte
// emitter host-testable in tests/host/escpos_logic.cpp. Transport is
// the device lane's TCP task (raw 9100 JetDirect = plain bytes; IPP/
// LPD wrappers later). Consumers: redwifi/banner engine + a Printers
// screen (M683) and the register-peripheral leg (M684).
//
// PROVENANCE: public protocol references — Epson ESC/POS Reference
// (columns/justify/cut/kick/status ops as published), HP PJL Technical
// Reference (DISPLAY/INFO/USTATUS legs; grid-aligned with the GPL PRET
// toolkit's PUBLIC behaviors, ported from the manual not the code per
// the Confidence Rule; PRET clone lands in sources/ as the behavior
// cross-check). No upstream code vendored.
//
// Honesty: builders are total functions returning byte vectors; they
// validate inputs (drawer timings 1..510 ms per manual step units,
// line counts 0..255, text widths capped) and refuse nonsense rather
// than emit malformed streams. Display-pole text rides the SAME
// ESC/POS command subset displays accept (common South/Logic Controls
// convention) — device lane picks the port.

namespace escpos {

// ------------------------------------------------------ basic framing
std::vector<uint8_t> &put(std::vector<uint8_t> &out, std::initializer_list<uint8_t> b);

// ESC @ — initialize.
std::vector<uint8_t> init();
// Paper feed.
std::vector<uint8_t> feed_lines(uint8_t n);          // ESC d n
std::vector<uint8_t> feed_units(uint8_t dots);        // ESC J n

// Text normalization strips control bytes (< 0x20 except we keep
// printable range 0x20..0xFE; high-bit CP437-ish passthrough allowed).
std::string sanitize_text(const std::string &s);

// Justify + emphasize + size modes.
enum class Justify : uint8_t { kLeft = 0, kCenter, kRight };
std::vector<uint8_t> set_justify(Justify j);          // ESC a n
std::vector<uint8_t> set_emphasis(bool on);           // ESC E n
std::vector<uint8_t> set_double(bool width, bool height); // GS ! n
std::vector<uint8_t> text(const std::string &s);      // sanitized bytes
std::vector<uint8_t> text_line(const std::string &s); // text + LF

// Full receipt job: init + centered lines + optional barcode + feed.
struct ReceiptJob {
    std::string merchant;
    std::vector<std::string> lines;
    std::string barcode;      // optional; EAN13/Code128 payload
    uint8_t barcode_system = 0; // ESC k system (0=UPI-A ...)
    bool double_height_title = true;
};
std::vector<uint8_t> receipt_job(const ReceiptJob &j);

// ------------------------------------------------- actuators/status
enum class Cut : uint8_t { kPartial = 66, kFull = 65 };  // GS V 65/66 0
std::vector<uint8_t> cut(Cut mode);

// Cash-drawer kick: ESC p m t1 t2 (times in 2-ms steps, value*2 ms).
std::vector<uint8_t> drawer_kick(uint8_t connector /*0|1*/, uint16_t on_ms);

// Buzzer (ESC/POS-ext; ticket printers commonly ship it).
std::vector<uint8_t> beep(uint8_t times, uint8_t interval_100ms);

// Customer display pole: the pole protocol subset virtually all
// serial/VFD poles accept (ESC @, Esc line/col positioning 0-based,
// text, cursor clear).
std::vector<uint8_t> pole_text(const std::string &s);    // clear + line 1
std::vector<uint8_t> pole_two_line(const std::string &l1, const std::string &l2);

// DLE EOT n realtime status pull (n=1..4 per manual: printer/
// offline/error/paper).
std::vector<uint8_t> status_query(uint8_t category /*1..4*/);
// ESC v — raster diagnostic page request (rare but standard).
std::vector<uint8_t> print_diagnostic_page();

// GS r — paper sensor transmit.
std::vector<uint8_t> paper_sensor_transmit(uint8_t sensor);

// ------------------------------------------------------------- PJL
// PJL stream for laser/class printers — status/display/info legs per
// HP PJL reference (and the public PRET behavior set).
namespace pjl {

// UEL + @PJL header opener/closer.
std::vector<uint8_t> opener();   // %-12345X@PJL + CRLF
std::vector<uint8_t> closer();   // @PJL EOJ + UEL

// Ready-message / display manipulation ("ready line" on the panel).
std::vector<uint8_t> set_display(const std::string &msg);   // RDYMSG DISPLAY=".."
std::vector<uint8_t> set_ready_line_legacy(const std::string &msg);

// Info legs: ID, variables, config, file sys query.
std::vector<uint8_t> info_id();          // @PJL INFO ID
std::vector<uint8_t> info_variables();   // @PJL INFO VARIABLES
std::vector<uint8_t> info_config();      // @PJL INFO CONFIG
std::vector<uint8_t> info_filesys();     // @PJL INFO FILESYS (if)
std::vector<uint8_t> fsquery(const std::string &path); // @PJL FSQUERY NAME=".."
std::vector<uint8_t> fsdownload(const std::string &path,
                                const std::vector<uint8_t> &blob);
std::vector<uint8_t> fsmkdir(const std::string &path);
std::vector<uint8_t> fsdelete(const std::string &path);

// Page header wrapper (the classic "@PJL SET ..." banner leg).
std::vector<uint8_t> set_variable(const std::string &key, const std::string &value);

}  // namespace pjl

// ------------------------------------------------ transport helpers
// LPD quirk-free raw 9100: body IS the stream (no framing). Provides
// the common "chunked" helper anyway for the device lane's sanity.
inline std::vector<uint8_t> jetdirect_wrap(const std::vector<uint8_t> &body) {
    return body;  // raw socket payload; documented no-framing
}

}  // namespace escpos
