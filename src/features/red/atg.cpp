// ATG (Veeder-Root TLS) protocol core - implementation. Grammar per
// the public TLS console command reference; see atg.h.
#include "features/red/atg.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <sstream>

namespace atg {

std::vector<uint8_t> build_command(Framing f, const std::string &cmd,
                                   uint8_t station_addr) {
    std::string c;
    for (char ch : cmd)
        if (ch >= 0x20 && ch <= 0x7E) c.push_back(ch);  // printable only
    std::vector<uint8_t> o;
    if (f == Framing::kLegacySoh) {
        o.push_back(0x01);  // SOH
        char addr = static_cast<char>('0' + (station_addr % 10));
        o.push_back(static_cast<uint8_t>(addr));
        o.push_back(0x02);  // STX/CTL
        o.insert(o.end(), c.begin(), c.end());
        o.push_back(0x03);  // ETX
        // CR trailing per bridge adaptations
        o.push_back(0x0D);
    } else {
        o.insert(o.end(), c.begin(), c.end());
        o.push_back(0x0D);
    }
    return o;
}

std::vector<uint8_t> cmd_inventory_all() {
    return build_command(Framing::kBareAscii, cmds::kInventoryAll, 1);
}
std::vector<uint8_t> cmd_shift_report() {
    return build_command(Framing::kBareAscii, cmds::kInventoryShift, 1);
}
std::vector<uint8_t> cmd_delivery_report() {
    return build_command(Framing::kBareAscii, cmds::kDeliveryAll, 1);
}
std::vector<uint8_t> cmd_sensor_status() {
    return build_command(Framing::kBareAscii, cmds::kSensorStatusAll, 1);
}
std::vector<uint8_t> cmd_alarm_history() {
    return build_command(Framing::kBareAscii, cmds::kAlarmHistory, 1);
}
std::vector<uint8_t> cmd_probe_status() {
    return build_command(Framing::kBareAscii, cmds::kProbeStatusAll, 1);
}
std::vector<uint8_t> cmd_custom(const std::string &five_char_cmd) {
    if (five_char_cmd.empty() || five_char_cmd.size() > 12) return {};
    for (char c : five_char_cmd)
        if (c != '?' && (c < '0' || c > '9') && (c < 'A' || c > 'Z'))
            return {};
    return build_command(Framing::kBareAscii, five_char_cmd, 1);
}

std::vector<uint8_t> cmd_set_tank_alarms(const TankAlarmSet &a,
                                         Framing f, uint8_t station) {
    if (a.tank < 1 || a.tank > 99) return {};
    if (a.high_product_alert_mm <= a.low_product_warn_mm) return {};
    if (a.water_high_mm < 0) return {};
    // Setup-mode alarm leg (manual shape): "alarm setup" via I30x-ish
    // functional command; parameters high/low/water in mm with 2dp.
    char body[96];
    std::snprintf(body, sizeof(body),
                  "F0%d%02u%.0f/%.0f/%.0f", 1, (unsigned)a.tank,
                  a.high_product_alert_mm, a.low_product_warn_mm,
                  a.water_high_mm);
    return build_command(f, body, station);
}

std::vector<uint8_t> cmd_disable_probe(uint8_t tank, Framing f,
                                       uint8_t station) {
    if (tank < 1 || tank > 99) return {};
    char body[32];
    std::snprintf(body, sizeof(body), "F1%02uDISABLE", (unsigned)tank);
    return build_command(f, body, station);
}

// -------------------------------------------------------- parsing
bool reply_header_is_inventory(const std::string &head) {
    // Inventory replies open with count line "NN\r\n" followed by the
    // heading; detect ANY two-digit leading header + I101 marker.
    return head.find("I10100") != std::string::npos ||
           (head.size() >= 2 && isdigit((unsigned char)head[0]) &&
            isdigit((unsigned char)head[1]));
}

namespace {
// Column splits on ',' — classic I101 lines:
// " 1,Premium+,7605.10,7598.32,4113.03,90.25,0.00,64.8,LEAK OK"
bool parse_num(const std::string &tok, double &out) {
    if (tok.empty()) return false;
    char *end = nullptr;
    const double v = std::strtod(tok.c_str(), &end);
    if (end == tok.c_str()) return false;
    out = v;
    return true;
}
}  // namespace

ParseResult parse_reply(const std::string &raw) {
    ParseResult res;
    if (raw.find("-F") == 0 || raw.find("\n-F") != std::string::npos) {
        res.kind = ReplyKind::kErrorMessage;
        res.error_text = raw.substr(0, 80);
        return res;
    }
    if (raw.find("HELP") != std::string::npos ||
        raw.find("? ") != std::string::npos) {
        res.kind = ReplyKind::kHelpBanner;
        return res;
    }
    std::vector<std::string> lines;
    {
        std::string cur;
        for (char c : raw) {
            if (c == '\n') { lines.push_back(cur); cur.clear(); }
            else if (c != '\r') cur.push_back(c);
        }
        if (!cur.empty()) lines.push_back(cur);
    }
    bool saw_heading = false;
    for (const auto &line : lines) {
        if (line.empty()) continue;
        // Header / heading detection.
        if (line.find("I10100") != std::string::npos ||
            line.find("Product") != std::string::npos ||
            line.find("TANK") != std::string::npos) {
            saw_heading = true;
            res.kind = ReplyKind::kInventory;
            continue;
        }
        if (line.find("I10200") != std::string::npos) { res.kind = ReplyKind::kShift; continue; }
        if (line.find("I10300") != std::string::npos) { res.kind = ReplyKind::kDelivery; continue; }
        if (line.find("I20100") != std::string::npos) { res.kind = ReplyKind::kSensors; continue; }
        if (line.find("I20200") != std::string::npos) { res.kind = ReplyKind::kAlarms; continue; }
        if (line.find("I20800") != std::string::npos) { res.kind = ReplyKind::kProbes; continue; }
        // Two-digit count header like "17"
        if (line.size() <= 3 && line.find_first_not_of("0123456789") == std::string::npos) {
            res.kind = ReplyKind::kInventory;
            continue;
        }
        if (res.kind != ReplyKind::kInventory) {
            if (saw_heading) ++res.unparsed_lines;
            continue;
        }
        // Inventory data line: split commas.
        std::vector<std::string> cols;
        {
            std::stringstream ss(line);
            std::string cell;
            while (std::getline(ss, cell, ',')) cols.push_back(cell);
        }
        if (cols.size() < 8) { ++res.unparsed_lines; continue; }
        auto trim = [](std::string s) {
            while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) s.erase(s.begin());
            while (!s.empty() && (s.back() == ' ' || s.back() == '\t')) s.pop_back();
            return s;
        };
        TankReading t;
        const double tank_no = [&] { double v = 0; parse_num(trim(cols[0]), v); return v; }();
        if (tank_no < 1 || tank_no > 99) { ++res.unparsed_lines; continue; }
        t.tank = static_cast<uint8_t>(tank_no);
        t.product = trim(cols[1]);
        bool all_blank = true;
        for (std::size_t i = 2; i < cols.size(); ++i)
            if (!trim(cols[i]).empty()) all_blank = false;
        if (all_blank) { ++res.unparsed_lines; continue; }  // no fabrication
        auto num = [&](std::size_t i, double &dst) {
            dst = -1.0;                       // blank sentinel
            if (i < cols.size()) {
                double v;
                if (parse_num(trim(cols[i]), v)) dst = v;
            }
        };
        num(2, t.volume_l);
        num(3, t.tc_volume_l);
        num(4, t.ullage_l);
        num(5, t.height_mm);
        num(6, t.water_mm);
        if (cols.size() > 7) num(7, t.temp_c);
        t.valid = true;
        res.tanks.push_back(t);
    }
    return res;
}

std::string tank_to_json(const TankReading &t) {
    char buf[256];
    // Blank sentinel prints as null for honest absence.
    auto numOrNull = [](double v, char *dst, std::size_t n) {
        if (v < 0) std::snprintf(dst, n, "null");
        else std::snprintf(dst, n, "%.2f", v);
    };
    char vol[24], tc[24], ul[24], hh[24], ww[24], tt[24];
    numOrNull(t.volume_l, vol, sizeof(vol));
    numOrNull(t.tc_volume_l, tc, sizeof(tc));
    numOrNull(t.ullage_l, ul, sizeof(ul));
    numOrNull(t.height_mm, hh, sizeof(hh));
    numOrNull(t.water_mm, ww, sizeof(ww));
    numOrNull(t.temp_c, tt, sizeof(tt));
    std::snprintf(buf, sizeof(buf),
                  "{\"tank\":%u,\"product\":\"%s\",\"volume_l\":%s,"
                  "\"tc_volume_l\":%s,\"ullage_l\":%s,\"height_mm\":%s,"
                  "\"water_mm\":%s,\"temp_c\":%s}",
                  (unsigned)t.tank, t.product.c_str(), vol, tc, ul, hh, ww,
                  tt);
    return std::string(buf);
}

}  // namespace atg
