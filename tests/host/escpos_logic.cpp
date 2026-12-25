// Host tests for the ESC/POS + PJL core (src/features/red/escpos.cpp).
// Byte-exact checks against the public Epson ESC/POS and HP PJL
// references; input-validation honesty checks. Build & run
// (also tests/host/run_escpos_tests.sh):
//   g++ -std=c++17 -g -O1 -fsanitize=address,undefined
//       -Isrc -Isrc/features tests/host/escpos_logic.cpp
//       src/features/red/escpos.cpp -o /tmp/escpos_logic && /tmp/escpos_logic
#include "features/red/escpos.h"

#include <cstdio>
#include <cstring>
#include <string>

static int failures = 0;
static void expect(bool cond, const char *what) {
    if (!cond) { std::printf("FAIL: %s\n", what); ++failures; }
    else std::printf("ok: %s\n", what);
}

using namespace escpos;

static std::string hex(const std::vector<uint8_t> &v) {
    static const char *d = "0123456789ABCDEF";
    std::string s;
    for (uint8_t b : v) { s += d[b >> 4]; s += d[b & 0xF]; }
    return s;
}

int main() {
    // ---- basics
    expect(hex(init()) == "1B40", "init = ESC @");
    expect(hex(feed_lines(3)) == "1B6403", "feed_lines ESC d n");
    expect(hex(set_justify(Justify::kCenter)) == "1B6101", "justify center");
    expect(hex(set_emphasis(true)) == "1B4501", "emphasis on");
    expect(hex(set_double(true, false)) == "1D2110", "double width GS !");
    expect(hex(set_double(false, true)) == "1D2120", "double height GS !");

    // ---- sanitization strips control bytes, keeps printable/high
    expect(sanitize_text("hi\x01there\x7F!") == "hithere!",
           "sanitize drops control chars");
    auto t = text("\x02CJK\x03 ok");
    bool has_ctl = false;
    for (uint8_t b : t) if (b != 0x20 && b < 0x20) has_ctl = true;
    expect(!has_ctl, "text() emits no control bytes");

    // ---- cut + drawer
    expect(hex(cut(Cut::kPartial)) == "1D564200", "partial cut GS V B 0");
    expect(hex(cut(Cut::kFull)) == "1D564100", "full cut GS V A 0");
    auto kick = drawer_kick(0, 100);   // 50 steps of 2 ms
    expect(kick.size() == 5 && kick[0] == 0x1B && kick[1] == 0x70 &&
               kick[2] == 0 && kick[3] == 50,
           "drawer kick ESC p 0 50 x");
    expect(drawer_kick(2, 100).empty(), "connector 2 refused");
    expect(drawer_kick(0, 4).empty(), "kick below min duration refused");
    expect(drawer_kick(0, 600).empty(), "kick above 510 ms refused");

    // ---- beep
    auto bp = beep(2, 1);
    expect(bp.size() == 9 && bp[0] == 0x1B && bp[2] == 0x41,
           "beep ESC ( A frame");
    expect(beep(0, 1).empty(), "zero beeps refused");

    // ---- poles
    auto pt = pole_text("TOTAL $42.00");
    expect(pt.size() >= 15 && pt[0] == 0x1B && pt[1] == 0x40,
           "pole begins with init");
    std::string pt_s(pt.begin(), pt.end());
    expect(pt_s.find("TOTAL $42.00") != std::string::npos,
           "pole carries payload");
    auto two = pole_two_line(" gallon:", "$3.099");
    std::string two_s(two.begin(), two.end());
    expect(two_s.find('$') != std::string::npos &&
               two_s.find("3.099") != std::string::npos,
           "two-line pole both lines");

    // ---- status pulls
    expect(hex(status_query(1)) == "100401", "DLE EOT 1");
    expect(hex(status_query(4)) == "100404", "DLE EOT 4");
    expect(status_query(0).empty() && status_query(5).empty(),
           "status category bounds");
    expect(hex(paper_sensor_transmit(1)) == "1D7201", "GS r sensor");

    // ---- receipt composition
    ReceiptJob j;
    j.merchant = "CTF LAB";
    j.lines = {"1 GALLON MILK", "2 BREAD", "TOTAL $9.48"};
    j.barcode = "012345678905";
    auto r = receipt_job(j);
    expect(r.size() > 40, "receipt composed");
    // Must start with init and end with partial cut.
    expect(r[0] == 0x1B && r[1] == 0x40, "receipt opens ESC @");
    expect(r[r.size() - 4] == 0x1D && r[r.size() - 3] == 0x56 &&
               r[r.size() - 2] == 0x42,
           "receipt closes with partial cut");
    std::string rs(r.begin(), r.end());
    expect(rs.find("TOTAL $9.48") != std::string::npos, "total line present");
    // UPC-A 12-digit chooses system 0.
    bool upca = false;
    for (std::size_t i = 0; i + 3 < r.size(); ++i)
        if (r[i] == 0x1D && r[i + 1] == 0x6B && r[i + 2] == 0x00) upca = true;
    expect(upca, "barcode UPC-A system for 12 digits");
    // Junk barcode falls to Code128 (6).
    ReceiptJob j2 = j;
    j2.barcode = "hello世界";
    auto r2 = receipt_job(j2);
    bool c128 = false;
    for (std::size_t i = 0; i + 3 < r2.size(); ++i)
        if (r2[i] == 0x1D && r2[i + 1] == 0x6B && r2[i + 2] == 0x06) c128 = true;
    expect(c128, "fallback barcode Code128");

    // ---- PJL
    expect(pjl::info_id().size() > 15, "INFO ID opener sized");
    {
        auto d = pjl::set_display("FEED ME");
        std::string s(d.begin(), d.end());
        expect(s.find("@PJL RDYMSG DISPLAY=\"FEED ME\"") !=
                   std::string::npos,
               "RDYMSG display set");
        expect(s.find("%-12345X") == 0, "UEL opener first");
        expect(s.find("@PJL EOJ") != std::string::npos, "EOJ closer");
        // Quote doubling in display strings.
        auto dq = pjl::set_display("say \"hi\"");
        std::string sq(dq.begin(), dq.end());
        expect(sq.find("say \"\"hi\"\"") != std::string::npos,
               "quotes doubled per PJL syntax");
    }
    {
        auto sv = pjl::set_variable("COPIES", "3");
        std::string s(sv.begin(), sv.end());
        expect(s.find("@PJL SET COPIES=3") != std::string::npos,
               "SET variable leg");
    }
    {
        auto fd = pjl::fsdownload("/test/blob", {1, 2, 3});
        std::string s(fd.begin(), fd.end());
        expect(s.find("FSDOWNLOAD FORMAT:BINARY SIZE=3") !=
                   std::string::npos,
               "FSDOWNLOAD size leg");
        bool bin = s.find("@PJL FSDOWNLOAD") != std::string::npos;
        expect(bin, "download verb present");
    }
    expect(!pjl::fsquery("/etc/passwd").empty(), "FSQUERY emits");
    expect(hex({}) == "", "hex empty ok");

    if (failures == 0) std::printf("ESCPOS: ALL OK\n");
    else std::printf("ESCPOS: %d CHECK(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
