#pragma once
// Lane 4 residual logic (Tools tiles/flow-steps not built at wave-final).
// Pure, host-testable logic for the genuinely implementable set:
// detection/utility/data features. Hardware execution halves that
// need a radio/USB-OTG/LoRa part not on the CYD are NOT faked here:
// the functions model, parse, classify and dry-run, and the screens
// say which half is bench/board-owed. Provenance per module is in
// docs/PROVENANCE.md (same commits).
#include <cstdint>
#include <string>
#include <vector>
#include "tools_storage.h"
namespace ctf {
// M69 BadUSB Hunter (vetting; S3 OTG enumeration itself bench-owed)
struct UsbInterfaceDesc { uint8_t cls=0, sub=0, proto=0; };
struct UsbDeviceDesc { uint16_t vid=0, pid=0; uint8_t dev_class=0; std::vector<UsbInterfaceDesc> interfaces; bool has_serial=false; std::string name; };
struct HunterVerdict { int score=0; std::string level; std::vector<std::string> reasons; };
HunterVerdict badusb_hunter_assess(const UsbDeviceDesc& d);
// M103 BadUSB execution dry-run + M255/M301/M304/M305/M306 flow-steps
struct DuckyAction { std::string kind; std::string arg; uint32_t delay_ms=0; };
struct DuckyIdentity { uint16_t vid=0x1234, pid=0x5678; std::string manufacturer="CTF", product="Keyboard", layout="US"; bool randomize=false; };
bool ducky_parse(const std::string& script, std::vector<DuckyAction>& out, std::string& err);
bool ducky_identity_valid(const DuckyIdentity& id, std::string& err);
std::vector<std::pair<int,int>> jiggler_pattern(uint32_t seed, int steps); // M306 offsets
// M98 Printer discovery (POSEIDON inspiration, original build)
struct PrinterService { std::string name, host; uint16_t port=0; std::string type; };
std::string printer_classify(const PrinterService& p);
std::vector<std::string> printer_risk_flags(const PrinterService& p);
// M183 Serial CLI + M559 dump_session + M171/M270 companion line protocol
struct SerialCliState { std::vector<std::string> live_log, prev_log; bool headless=false; };
std::string serial_cli_execute(SerialCliState& st, const std::string& line);
std::string companion_parse_summary(const std::string& json_line); // M171/M270/M560 shared line shape
// M258 Clock + M470 Focus timer + stopwatch (M613 bundle member)
std::string clock_format_12h(int h, int m, int s);
struct FocusTimer { uint32_t focus_s=1500, rest_s=300, elapsed_s=0; bool resting=false, done=false; void tick(uint32_t s); };
// M189 Draw canvas model
struct DrawCanvas { std::vector<std::pair<int,int>> pts; void add(int x,int y); bool undo(); void clear(); int width() const; int height() const; };
// M61 Car Mode (listen-only) + M93 KARR verdict (inspiration only, original)
struct CanFrame { uint32_t id=0; uint8_t len=0; uint8_t data[8]={}; uint32_t ts_ms=0; };
struct CarReport { int frames=0, unknown_ids=0; double chatter_per_s=0; std::string karr_verdict; int karr_score=0; };
CarReport car_mode_analyze(const std::vector<CanFrame>& frames, const std::vector<uint32_t>& known_ids);
// M65/M88/M386 mesh packet + MeshCore (M387 view model, M388 DM seal, M389 adverts/contacts)
struct MeshPacket { uint32_t to=0, from=0; uint8_t channel=0; bool want_ack=false; std::string payload; };
std::vector<uint8_t> mesh_packet_encode(const MeshPacket& p);
bool mesh_packet_decode(const uint8_t* d, std::size_t n, MeshPacket& out);
struct MeshContact { std::string name, pubkey_hex; double lat=0, lon=0; };
bool meshcore_advert_parse(const std::string& text, MeshContact& out);
std::string meshcore_dm_seal(const std::string& shared_secret, const std::string& plaintext);
bool meshcore_dm_open(const std::string& shared_secret, const std::string& sealed, std::string& out);
// M253 WebUI serving layer + M369 mirroring flag
struct WebResponse { int status=200; std::string content_type="text/html"; std::string body; };
WebResponse webui_route(const std::string& method, const std::string& path, bool mirroring);
// M186 Headless mode state
struct HeadlessState { bool enabled=false; bool display_on=true; std::string last_wake; };
void headless_enter(HeadlessState& s); void headless_wake(HeadlessState& s, const std::string& why);
// M184 Flipper companion framing
std::string flipper_frame(const std::string& cmd, const std::string& payload);
bool flipper_parse(const std::string& line, std::string& cmd, std::string& payload);
// M365 Ghostchi + M210 peer mood + M474 visitor greet
struct Ghostchi { int hunger=80, happy=80, energy=80, xp=0; void tick_hours(int h); void feed(); void play(); std::string face() const; std::string greet(const std::string& visitor); void observe_peers(int peers); };
// M613 Tools bundle utilities + M249 QR payload + M350/M351/M352 sensors + M591 parser
std::string morse_encode(const std::string& text);
bool calc_eval(const std::string& expr, double& out);
int dice_roll(uint32_t seed, int sides);
std::string eight_ball(uint32_t seed);
std::string qr_payload_pix(const std::string& key, const std::string& name, double amount); // M249/M250 req
double compass_heading_deg(double mx, double my);
void accel_tilt_deg(double ax, double ay, double az, double& pitch, double& roll);
std::string env_comfort(double temp_c, double humidity);
bool salty_deep_parse(const uint8_t* d, std::size_t n, int& battery, int& command); // M591 BLE toy frame decode (receive only)
// M112 format interop: Flipper .sub + hashcat 22000 + pcap header
struct SubFile { uint32_t frequency=0; std::string protocol; int bit=0, te=0; std::string key_hex; };
bool sub_parse(const std::string& text, SubFile& out);
std::string sub_write(const SubFile& s);
std::string hashcat22000_pmkid(const std::string& pmkid_hex, const std::string& mac_ap, const std::string& mac_sta, const std::string& essid);
bool pcap_check(const uint8_t* d, std::size_t n, uint32_t& linktype, uint32_t& packets);
// M570-M573/M575 offline map cache + tracked objects
uint64_t mbtiles_key(uint8_t z, uint32_t x, uint32_t y);
struct TrackObs { std::string identity; double lat=0, lon=0, hdop=99; int sats=0; uint32_t ts=0; };
bool tracked_obs_accept(const TrackObs& o); // M575 fix-quality rejection
std::string tracked_recurrence_label(const std::vector<TrackObs>& obs, const std::string& identity); // M573
bool map_cache_put(Storage& st, uint8_t z, uint32_t x, uint32_t y, const std::vector<uint8_t>& tile);
bool map_cache_get(Storage& st, uint8_t z, uint32_t x, uint32_t y, std::vector<uint8_t>& out);
// M172 Direct Upload planning
uint32_t upload_chunks(uint64_t bytes); uint32_t upload_retry_delay_s(uint32_t attempt);
// M335 MP3 frame header logic (playback bench-owed)
bool mp3_frame_info(const uint8_t* d, std::size_t n, int& bitrate_kbps, int& samplerate, std::size_t& header_skip);
// M247/M359/M361 app manifest + M360 build-manifest check
struct AppManifest { std::string name, version, author, entry; int sdk=0; };
bool app_manifest_parse(const std::string& text, AppManifest& out, std::string& err);
// M427 LLM SSE stream token extraction (client logic; endpoint/key user-supplied, none built in)
std::string llm_sse_extract(const std::string& chunk);
// M473 Theater frame player logic
int theater_frame_at(uint32_t t_ms, int frames, int fps, bool loop);
// M377 GhostLink packet
std::vector<uint8_t> ghostlink_encode(uint8_t cmd, const std::string& text);
bool ghostlink_decode(const uint8_t* d, std::size_t n, uint8_t& cmd, std::string& text);
// M488 web-flasher ESP image validation (host-side logic)
bool esp_image_validate(const uint8_t* d, std::size_t n, std::string& why);
// M533 ESPARGOS waterfall scaling (host logic; C6+USB host hardware not on CYD)
std::vector<uint8_t> waterfall_row(const std::vector<float>& mags_db, int width);
} // namespace ctf
namespace ctf {
// M267 Mass Storage mode (flow-step of M181): while exposed to a USB
// host the device-side FS is locked out - the state machine enforces it.
struct MassStorageMode { bool exposed=false; bool enter(); bool exit(); bool device_fs_allowed() const { return !exposed; } };
// M301 USB keyboard HOST mode: decode an 8-byte HID boot-protocol report.
struct HidReport { uint8_t mods=0; std::vector<uint8_t> keys; };
bool hid_boot_report_decode(const uint8_t* d, std::size_t n, HidReport& out);
char hid_key_ascii(uint8_t code, bool shift);
// M305 BadUSB trackpad: relative gesture deltas -> scroll/click intents.
std::string trackpad_gesture(int dx, int dy, bool two_finger);
// M622 GSM/SIM800L logging (flow-step of M172): parse a modem log line.
bool gsm800_log_parse(const std::string& line, int& rssi, std::string& state);
} // namespace ctf
