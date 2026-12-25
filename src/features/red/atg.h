#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Veeder-Root TLS / ILS Automated Tank Gauge protocol — pure logic
// core (Konan lane, Dec 24, 2026, M686 Part Q). The console's ASCII
// command grammar and the inventory/status response formats are
// PUBLIC per Veeder-Root TLS console manuals (documented command
// reference, decades-old and stable); Rapid7's 2015 exposure study
// demonstrated unauthenticated operation end to end. This file is an
// ORIGINAL implementation of that documented grammar - no upstream
// code exists to pull.
//
// Console link facts (manual/public): TCP 10001 via the comm bridge
// (or direct serial), 9600-8-N-1 wrapped in the same ASCII frame
// (SOH addr CTL data CMD + ETX historically - on the Ethernet
// bridges the practical form is bare ASCII "I20100" style command
// terminated by CR, replies terminated by the "^G"-ish
// "17\r\n..." / "13\r\n..." status headers). We implement BOTH the
// legacy SOH/CTL framing switch and the bare-ASCII short form,
// selected by link kind. Parsing is forgiving but never inventive:
// unknown lines land in an "unparsed" bucket, sizes counted.
//
// Safety/honesty: every builder validates command/opcodes; the parse
// side never fabricates readings - a blank numeric field stays
// blank-flagged. Configuration-change commands are their own
// builders so the UI can hold-to-confirm them distinctly.

namespace atg {

// -------------------------------------------------------- transports
enum class Framing : uint8_t {
    kBareAscii = 0,  // TCP bridge short form: "I10100\r\n"
    kLegacySoh = 1,  // SOH <addr> CTL <cmd> ETX long form
};

std::vector<uint8_t> build_command(Framing f, const std::string &cmd,
                                   uint8_t station_addr);

// ------------------------------------------------- core command set
// All as 2-letter ops with suffixes per the TLS command reference:
namespace cmds {
constexpr const char *kSetupHelp       = "?";        // help/setup mode
constexpr const char *kInventoryAll    = "I10100";   // all tanks
constexpr const char *kInventoryShift  = "I10200";   // shift report
constexpr const char *kDeliveryAll     = "I10300";   // deliveries
constexpr const char *kInTankAll       = "I10400";   // in-tank curves
constexpr const char *kSensorStatusAll = "I20100";   // sensors
constexpr const char *kAlarmHistory    = "I20200";   // alarms
constexpr const char *kRelayHistory    = "I20300";   // relays
constexpr const char *kSystemStatus    = "I20300";   // aliased leg
constexpr const char *kProbeStatusAll  = "I20800";   // probes
constexpr const char *kTankCalib       = "I20810";   // calibration view
}  // namespace cmds

std::vector<uint8_t> cmd_inventory_all();
std::vector<uint8_t> cmd_shift_report();
std::vector<uint8_t> cmd_delivery_report();
std::vector<uint8_t> cmd_sensor_status();
std::vector<uint8_t> cmd_alarm_history();
std::vector<uint8_t> cmd_probe_status();
std::vector<uint8_t> cmd_custom(const std::string &five_char_cmd);

// Configuration-change family (distinct builders; hold-to-confirm on
// UI). Alarm-limit set & probe install per manual shapes:
struct TankAlarmSet {
    uint8_t tank = 1;
    double high_product_alert_mm = 0.0;
    double low_product_warn_mm = 0.0;
    double water_high_mm = 0.0;
};
std::vector<uint8_t> cmd_set_tank_alarms(const TankAlarmSet &a,
                                         Framing f, uint8_t station);
std::vector<uint8_t> cmd_disable_probe(uint8_t tank, Framing f,
                                       uint8_t station);

// -------------------------------------------------------- responses
struct TankReading {
    uint8_t tank = 0;
    std::string product;
    double volume_l = 0.0;      // -1 = not reported (blank)
    double tc_volume_l = 0.0;   // temperature-compensated; -1 blank
    double ullage_l = 0.0;
    double height_mm = 0.0;
    double water_mm = 0.0;
    double temp_c = 0.0;
    bool valid = false;
};

enum class ReplyKind : uint8_t {
    kUnknown = 0,
    kInventory, kShift, kDelivery, kSensors, kAlarms, kProbes,
    kErrorMessage, kHelpBanner,
};

struct ParseResult {
    ReplyKind kind = ReplyKind::kUnknown;
    std::vector<TankReading> tanks;
    uint32_t unparsed_lines = 0;
    std::string error_text;    // set for kErrorMessage ("-F00" codes)
};

// Parser: tolerant to CRLF/LF, blank padding; requires the classic
// numeric-field columns; lines that fail shape-check increment
// unparsed_lines (never fabricated readings).
ParseResult parse_reply(const std::string &raw);

// Header detectors ("17\r\n" inventory-of-N header; "-F00" errors).
bool reply_header_is_inventory(const std::string &head);

// Flat JSON export line per tank for LogStore/dashboard symmetry.
std::string tank_to_json(const TankReading &t);

}  // namespace atg
