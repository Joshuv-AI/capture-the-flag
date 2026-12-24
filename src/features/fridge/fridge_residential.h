#pragma once
#include "fridge_common.h"
#include <string>
#include <vector>
// M676 Residential Refrigerator Control. Local channels lead.
// Ch1 Samsung OCF/CoAP (localthings + smartthings-local, MIT, BUILDABLE):
//   resources modelled on pooled fridge.py: /temperature/desired/<comp>/0,
//   vendor /temperatures/vs/0 items write, rapidFridge/rapidFreezing fields.
//   Bounds are the model's own range (golden fixture TP1X_REF_21K US:
//   cooler 34..44 F, freezer -8..5 F) carried in SamsungModel - supplied
//   from the discovered device, never assumed by the builder.
// Ch2 Home Connect Local WebSocket (homeconnect_local_hass, MIT):
//   entity names from pooled refrigeration.py (see .cpp). One-time
//   profile/key fetch seam (homeconnect-profile-downloader, MIT), then local.
// Ch3 GE wired GEA bus (green-bean + gea-plugin-refrigerator, GPL-2.0),
//   ADAPTER-GATED. ERD table from pooled plugin index.js (base 0x1000).
//   The plugin's setpointTemperature ERD is read/subscribe-only: NO write
//   builder for it exists here - gea_setpoint_write_claimed()==false.
// NOT built (seams/named only): GE ERD SmartHQ cloud, LG ThinQ cloud,
//   Home Connect cloud API, Samsung SmartThings cloud.
namespace fridge {
struct Cmd { std::string target; std::string payload; std::vector<uint8_t> frame; };
// --- Samsung ---
struct SamsungModel { Bounds cooler_f, freezer_f; bool paired=false; };
enum class Comp { kCooler, kFreezer };
WStatus samsung_setpoint_cmd(const SamsungModel& m, Comp c, double temp_f, Cmd& out);
WStatus samsung_rapid_cmd(const SamsungModel& m, bool freezer, bool on, Cmd& out); // Power Cool/Freeze
// --- Home Connect ---
struct HcProfile { Bounds fridge_c, freezer_c; bool key_fetched=false; };
extern const char* kHcSetpointFridge; extern const char* kHcSetpointFreezer;
extern const char* kHcSuperFridge; extern const char* kHcSuperFreezer;
WStatus hc_setpoint_cmd(const HcProfile& p, Comp c, double temp_c, Cmd& out);
WStatus hc_super_cmd(const HcProfile& p, Comp c, bool on, Cmd& out);
const char* hc_setup_state(const HcProfile& p); // "needs one-time profile/key fetch" until fetched, then "local"
// --- GE GEA bus ---
constexpr uint16_t kGeaErdCommandFeatures = 0x1002; // base 0x1000 + 2 (plugin index.js order)
constexpr uint16_t kGeaErdDisplayTemp     = 0x1004;
constexpr uint16_t kGeaErdSetpointTemp    = 0x1005; // read/subscribe ONLY in the plugin
constexpr uint8_t  kGeaDoorBoardAddr = 0x03, kGeaCmdDispense = 0x70;
enum class Dispense : uint8_t { kStop=0x00, kWater=0x01, kCubed=0x02, kCrushed=0x04 };
bool gea_setpoint_write_claimed(); // false, always - do not fake a write path
WStatus gea_command_features_cmd(const GeaGate& g, uint8_t mask, Cmd& out);
WStatus gea_dispense_cmd(const GeaGate& g, Dispense d, Cmd& out); // repeat every 250 ms while dispensing (plugin DISPENSE_PERIOD)
// --- Cloud-only / reference seams (named, not built) ---
const char* const kNotBuiltCloudPaths[] = {"GE ERD via SmartHQ cloud (reference-only)", "LG ThinQ cloud (reference-only, no LG local API)", "Home Connect cloud API (reference-only)", "Samsung SmartThings cloud (reference-only)"};
} // namespace fridge
