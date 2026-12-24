// Lane 6 — Dec 24, 2026 upgrade blocks + rescopes on existing matrix rows.
// Pure logic (no LVGL, no Arduino) so every item is host sim-exercised in
// tests/host/upgrades_tests.cpp. Hardware-facing halves sit behind the
// adapter-detect functions here: an adapter-dependent sub-feature reports
// present/absent and, when absent, its general gray-out label (SPEC-LOCKED
// Adapter Detection & Gray-Out Rule — general words only, never a part name).
//
// Items: (a) Flipper upgrades M102 M103 M105 M181 M227 M228 M235 M238 M256
// M258 M318 M319 M329 M347 M374 M576; (b) Part L upgrades M15, M5/M99, M17,
// M26, M87, M107+M141, M446; (c) rescopes M442 (NoModem receive-only),
// M79 (own scope; M628 LiDAR discharge is Lane 4's, not duplicated here),
// M93 KARR sub-GHz channel (CC1101 adapter sub-feature; verdict-DB phase-2
// research is data work owned by the KARR research lane, NOT this code).
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace upgrades {

// ---------- shared adapter gray-out helper ----------
// Returns label when absent (general sensor-type words), nullptr when live.
const char* adapter_label(bool present, const char* absent_label);

// ---------- M102: DAPLink SWD/JTAG debug-probe flow (Flipper G4) ----------
struct DapProbe {
  bool connected = false;
  uint32_t idcode = 0;
  int step = 0;  // 0 idle, 1 reset, 2 idcode, 3 ready, -1 error
};
bool dap_parse_idcode(const uint8_t* frame, size_t len, uint32_t& idcode_out);
bool dap_idcode_plausible(uint32_t idcode);  // version nibble + 0x477 part family check is loose: LSB must be 1
int dap_advance(DapProbe& p, bool ok);       // returns new step

// ---------- M103: Flipper DuckyScript dialect (Flipper U2) ----------
enum class DuckyOp : uint8_t { String, StringLn, AltChar, SysRq, WaitButton, LockCheck, Delay, Key, Rem, Unknown };
struct DuckyInstr { DuckyOp op; char arg[64]; int32_t num; };
struct LayoutPack { const char* name; char map_from[9]; char map_to[9]; uint8_t count; };
const LayoutPack& ducky_layout(const char* name);          // "en-US" default; de-DE, fr-FR, es-ES
char ducky_layout_map(const LayoutPack& pack, char c);
int ducky_parse_line(const char* line, DuckyInstr& out);   // 1 parsed, 0 blank/rem, -1 unknown
bool ducky_lock_check(const DuckyInstr& in, bool caps, bool num, bool scroll);  // evaluates IF_LOCK-style state

// ---------- M105: Sub-GHz Momentum/Unleashed behaviours (Flipper S16) ----------
struct SubSignal { uint32_t hash; uint32_t freq_hz; char protocol[24]; uint32_t duration_ms; };
uint32_t subghz_fingerprint(const uint16_t* pulses, size_t n);   // FNV-1a over pulse train
bool subghz_is_duplicate(const SubSignal* hist, size_t n, uint32_t hash);
bool subghz_ignored(const char (*ignore)[24], size_t n, const char* protocol);
void subghz_filename(const SubSignal& s, uint32_t unix_ts, char* out, size_t cap);  // protocol+timestamp .sub name
struct SubRxState { bool autosave; SubSignal history[16]; size_t count; };
bool subrx_record(SubRxState& st, const SubSignal& s);  // false when duplicate (not re-saved)

// ---------- M181: file-manager edit ops + per-app data dirs (Flipper P3/P14) ----------
struct MemFs { char paths[64][96]; bool is_dir[64]; size_t count; };
bool fs_add(MemFs& fs, const char* path, bool dir);
bool fs_cut_copy(MemFs& fs, const char* src, const char* dst_dir, bool move);
bool fs_rename(MemFs& fs, const char* old_path, const char* new_path);
bool fs_new_folder(MemFs& fs, const char* path);
void fs_app_dir(const char* app, bool sd_present, char* out, size_t cap);  // dual-storage per-app dir

// ---------- M227/M228/M235/M318/M319: NFC upgrade blocks ----------
struct BlankProfile { const char* name; uint32_t write_ms; bool needs_password; uint32_t config_word; };
const BlankProfile* em4305_profile(const char* blank);   // M227 EM4305 vs T5577 per-blank behaviour
size_t ndef_build_url(const char* url, uint8_t* out, size_t cap);        // M228 NFC Maker
size_t ndef_build_text(const char* lang, const char* text, uint8_t* out, size_t cap);
size_t ndef_build_wifi(const char* ssid, const char* pass, uint8_t* out, size_t cap);
size_t ndef_build_contact(const char* name, const char* phone, uint8_t* out, size_t cap);
struct EmuParams { uint8_t uid[7]; uint8_t uid_len; uint16_t atqa; uint8_t sak; };  // M235
bool emu_params_valid(const EmuParams& p);
struct UltralightC { const char* dict[8]; size_t dict_count; int tried; bool unlocked; };  // M318
bool ulc_try_next(UltralightC& u, const uint8_t key_try[16]);  // caller supplies device auth result via key match below
bool ulc_key_matches(const uint8_t key[16], const uint8_t device_key[16]);
struct DesfireApp { uint32_t aid; uint8_t files[8]; uint8_t file_count; bool authed; };  // M319
int desfire_browse(const DesfireApp* apps, size_t n, bool authed_only, uint32_t* aids_out, size_t cap);

// ---------- M238: IR Blaster high-power module (Flipper I6) ----------
struct IrTx { bool blaster_present; uint8_t power_pct; };
uint8_t ir_effective_power(const IrTx& t);  // base 25% without module, up to 100% with

// ---------- M256: iButton family (Flipper B2/B3/B5/B6) ----------
struct IButtonInfo { const char* kind; uint16_t memory_bytes; bool eeprom; };
IButtonInfo ibutton_info(uint8_t family);          // DS1992/93/95/96, DS1971, DS1990
bool ibutton_crc_ok(const uint8_t id[8]);           // Dallas CRC8 — add-manually validation
int cyfral_decode(const uint16_t* pulse_us, size_t n, uint8_t* id_out);   // Cyfral analog key
int metakom_decode(const uint16_t* pulse_us, size_t n, uint8_t* id_out);  // Metakom analog key
const char* ibutton_blank_class(uint8_t family);    // RW1990 / TM2004 write classes

// ---------- M258: clock + alarm + countdown (Flipper A2, Unleashed Clock) ----------
struct ClockFace { int32_t now_s; int32_t alarm_s; bool alarm_on; int32_t countdown_s; bool countdown_on; };
int clock_tick(ClockFace& c, int32_t elapsed_s);  // bit0 alarm fired, bit1 countdown fired

// ---------- M329: Flipper ~53-protocol Sub-GHz decoder checklist (Flipper S1) ----------
size_t subghz_protocol_count();
const char* subghz_protocol_name(size_t idx);
bool subghz_protocol_supported(const char* name);

// ---------- M347: playable Game of Life (Flipper V13) ----------
void gol_step(const uint8_t* in, uint8_t* out, int w, int h);
void gol_toggle(uint8_t* grid, int w, int x, int y);  // interactive editing = playable

// ---------- M374: companion-camera control (Flipper G8) ----------
enum class CamCmd : uint8_t { Capture, StreamStart, StreamStop, FlashOn, FlashOff };
bool cam_companion_cmd(CamCmd c, uint8_t* out, size_t cap, size_t& written);  // serial frame to ESP32-CAM companion

// ---------- M576: TPMS un-hold (Flipper S15, Unleashed plugin set) ----------
struct TpmsReading { uint32_t sensor_id; float pressure_kpa; float temp_c; bool low_batt; };
bool tpms_decode(const uint8_t* frame, size_t len, TpmsReading& out);

// ---------- M15: LD2450 adapter + fusion + multi-room floorplan ----------
struct RadarTarget { int16_t x_mm, y_mm, speed_cm_s; uint16_t resolution_mm; bool valid; };
bool ld2450_parse(const uint8_t* frame, size_t len, RadarTarget out[3]);  // 30-byte AA FF 03 00 .. 55 CC
struct RoomZone { char name[16]; RadarTarget tracks[3]; uint8_t track_count; bool csi_motion; bool radar_present; };
bool room_fused_motion(const RoomZone& z);        // either source alone still works
bool floorplan_primary(const RoomZone* zones, size_t n);  // true when >1 zone: floorplan replaces single-room graph

// ---------- M5/M99: nRF Sniffer adapter node (connection-following) ----------
struct NrfSniffer { bool dongle_present; uint8_t target_addr[6]; bool following; uint32_t pcap_records; };
const char* nrf_label(const NrfSniffer& s);       // gray-out label when dongle absent
bool nrf_follow(NrfSniffer& s, const uint8_t addr[6]);   // false when absent
void nrf_on_packet(NrfSniffer& s, bool conn_event);      // counts verified pcap records while following

// ---------- M17: key-rotation-rate fingerprint (OpenHaystack intel) ----------
struct RotationWatch { uint32_t distinct_ids; uint32_t window_s; uint32_t first_seen_s; };
void rotation_observe(RotationWatch& w, uint32_t now_s, bool new_identity);
bool rotation_is_tracker(const RotationWatch& w);  // ~30 s rotation / many keys in window = probable tracker

// ---------- M26: Pineapple Pager fingerprint scoring ----------
struct PagerSignals { bool canary_probe_response; int pool_ssid_density; bool cross_band_dup; bool deauth_then_rogue; bool oui_hint; bool bssid_mismatch; };
int pager_score(const PagerSignals& s);            // weighted per brief: canary near-conclusive
const char* pager_verdict(int score);              // "near-conclusive" / "strong" / "corroborating" / "no signal"

// ---------- M87: OpenHaystack provenance + advertiser ----------
struct HaystackRecord { char provenance[24]; uint32_t rotation_interval_s; uint32_t key_count; };
HaystackRecord openhaystack_record();              // provenance tag: origin implementation, seemoo-lab
bool haystack_provenance_ok(const HaystackRecord& r);

// ---------- M107 + M141: Flocku offline DB + Blind Spot screen ----------
struct FlockCam { float lat, lon; };
float haversine_m(float lat1, float lon1, float lat2, float lon2);
int flock_nearest_m(const FlockCam* db, size_t n, float lat, float lon);  // -1 none
uint8_t flock_led_level(int dist_m);               // 0 none (>244 m), else dim->bright proximity language
bool flock_db_add(FlockCam* db, size_t& n, size_t cap, FlockCam c);       // M141 wardrive grows DB
bool flock_db_verify(const FlockCam* db, size_t n);                       // M141 verify pass (finite coords)
enum class BlindSpot : uint8_t { AllClear, PoliceDetected };
enum class RangeTrend : uint8_t { Closer, Steady, Away };
BlindSpot blindspot_state(bool police_band_hit);
RangeTrend range_trend(int prev_rssi, int now_rssi);

// ---------- M446: TagTinker IR transport ----------
size_t tagtinker_ir_train(const uint8_t* data, size_t len, uint16_t* pulses_us, size_t cap);  // bytes -> pulse/space train
const char* tagtinker_route(const char* tag_family);  // "ir" / "ble" / "reflash" (SES stock 2.4 GHz element CUT Dec 24)

// ---------- M442 rescope: NoModem receive-only cell scan ----------
struct CellRecord { float mhz; int band; int pci; char duplex[5]; int signal_db; int snr_db; char plmn[8]; long tac; long cell_id; bool barred; int sib_scheduled; };
bool nomodem_parse_json(const char* line, CellRecord& out);
bool nomodem_parse_lock(const char* line, int& pci_out, int& signal_db_out);  // lock-mode meter line
bool nomodem_is_receive_only();                    // no_tx link check adopted verbatim in spirit: build carries no TX entry points
bool rayhunter_incomplete_sib(const CellRecord& c);  // SIB1 scheduling <2 further SIBs = weak-alone flag
bool cell_share_redacted(const CellRecord& c, CellRecord& out);  // share export hides TAC/cell_id by default

// ---------- M79 own scope: companion-hardware node registry + radar stream ----------
// (M628 LiDAR mapper is Lane 4's discharge of M79's restored scope — not here.)
struct CompanionNode { const char* kind; uint16_t udp_port; bool streaming; };
const CompanionNode* companion_node(const char* kind);   // lidar / radar / satdump / busybar node kinds
bool radar_stream_parse(const uint8_t* pkt, size_t len, RadarTarget out[3], uint8_t& count);  // sudo_solder port-5006 shape

// ---------- M93: KARR sub-GHz channel (CC1101 adapter sub-feature) ----------
struct KarrRecord { const char* id; const char* channel; const char* system; const char* verdict; };  // channel: "ble" | "subghz"
extern const KarrRecord kKarrStarter[];            // mirrors data/karr_verdicts.json shape (research-lane data)
extern const size_t kKarrStarterCount;
const char* karr_subghz_label(bool cc1101_present);      // "needs a sub-GHz sensor" when absent
const KarrRecord* karr_lookup(const char* fingerprint_id, const char* channel);  // channel must match record
struct RkeFingerprint { uint32_t freq_hz; bool ook; uint16_t bit_us; uint8_t repeats; };
RkeFingerprint rke_from_capture(const uint16_t* pulses, size_t n, uint32_t freq_hz);  // sub-GHz capture features

}  // namespace upgrades

namespace upgrades {
// ---------- Dec 24 4:36 AM fold-in: logging-for-improvement (both tiers) ----------
// Structured observation record — STUB against Lane 1B's spec (building off
// lane/platform-logging; header not yet landed at fold-in time): typed
// RSSI/channel/peer-ID/score, outcome/label, unknown class KEPT, provenance
// (source feature) on every record. SD tier = full records; internal tier =
// ring summaries only. Cardless (no SD) for SD-tier features = NOT LOGGING,
// and that state is surfaced, never hidden. Dependency logged in
// BUILD-LOG-2026-12-24.md: swap this stub for Lane 1B's header when it lands.
struct ObsRecord {
  char feature[12];      // provenance: source feature id, e.g. "M93"
  int32_t rssi;          // typed signal (dBm) or -999 when N/A
  uint32_t channel;      // typed channel/freq context
  char peer_id[32];      // typed peer/fingerprint identity
  int32_t score;         // typed score/verdict strength
  char outcome[16];      // outcome/label, e.g. "unknown", "verdict", "hit"
  bool unknown_class;    // unknown class kept, never dropped
  uint32_t ts_s;
};
struct ObsStore { ObsRecord ring[32]; size_t head; size_t count; bool sd_present; uint32_t dropped_full; };
void obs_put(ObsStore& st, const ObsRecord& r);            // ring always; full fidelity only when sd_present (else summary-only + counted)
const char* obs_logging_label(const ObsStore& st);         // "logging: SD full records" / "not logging: no SD card (ring summaries only)"
ObsRecord obs_summary(const ObsRecord& r);                 // ring summary form (peer truncated class kept)

// (1) M93 KARR unknown-fingerprint capture — BLE + sub-GHz: unknowns are captured, not dropped.
struct KarrUnknown { char channel[8]; RkeFingerprint fp; char peer_id[32]; uint32_t ts_s; };
struct KarrCaptureLog { KarrUnknown items[16]; size_t count; };
const KarrRecord* karr_observe(KarrCaptureLog& log, const char* fingerprint_id, const char* channel, const RkeFingerprint& fp, uint32_t ts_s);  // verdict or nullptr+captured

// (2) M17 longitudinal sighting series — per-identity; linkages are INFERENCES with confidence, never facts.
constexpr uint32_t kSeriesRetentionS = 14u * 24u * 3600u;  // build-time cap: 14 days (days-to-weeks range)
struct Sighting { uint32_t ts_s; int32_t rssi; };
struct IdentitySeries { char peer_id[32]; Sighting points[24]; size_t count; uint32_t first_s; uint32_t last_s; };
bool series_add(IdentitySeries& s, uint32_t ts_s, int32_t rssi);   // prunes beyond retention cap
struct InferredLink { char a[32]; char b[32]; float confidence; bool is_inference; };  // is_inference always true
InferredLink series_infer_link(const IdentitySeries& a, const IdentitySeries& b);      // co-occurrence -> confidence, flagged inference

// (3) M107 confirmations — POLICE DETECTED requires confirmations, not a single hit.
struct BlindSpotFilter { uint8_t hits; uint8_t window; uint32_t last_hit_s; };
BlindSpot blindspot_update(BlindSpotFilter& f, bool hit, uint32_t now_s);  // confirmed at >=2 hits within 10 s window

// (4) M442 per-tower longitudinal log (scanner side; M625 detection side is Lane 4's, same series shape).
struct TowerSeries { long cell_id; int pci; Sighting points[24]; size_t count; uint32_t first_s; uint32_t last_s; int32_t best_signal; };
bool tower_log_add(TowerSeries& t, const CellRecord& c, uint32_t ts_s);
int32_t tower_signal_trend(const TowerSeries& t);  // last-first signal delta dB

// (5) M44 GPS C/N0 history (pairs with Lane 2's M21 noise-floor).
struct Cn0Sample { uint8_t sv; uint8_t cn0; uint32_t ts_s; };
struct Cn0History { Cn0Sample samples[32]; size_t count; };
void cn0_add(Cn0History& h, uint8_t sv, uint8_t cn0, uint32_t ts_s);
int cn0_mean(const Cn0History& h, uint8_t sv);            // -1 none
bool cn0_collapse(const Cn0History& h, uint8_t sv);       // latest >=10 dB-Hz below series mean = drop indicator
}  // namespace upgrades
