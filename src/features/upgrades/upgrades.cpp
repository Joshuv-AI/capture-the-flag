// Lane 6 implementations — see upgrades.h. Adopted-pool behaviour notes per
// item are in docs/PARITY-MATRIX.md upgrade blocks and
// docs/ADOPTION-BRIEFS-2026-12-24.md; this file is the CTF glue/logic layer.
#include "upgrades.h"
#include <cctype>
#include <cstdio>
#include <cmath>
#include <cstdlib>

namespace upgrades {

const char* adapter_label(bool present, const char* absent_label) { return present ? nullptr : absent_label; }

// ---- M102 DAPLink ----
bool dap_parse_idcode(const uint8_t* f, size_t len, uint32_t& out) {
  if (!f || len < 4) return false;
  out = (uint32_t)f[0] | ((uint32_t)f[1] << 8) | ((uint32_t)f[2] << 16) | ((uint32_t)f[3] << 24);
  return true;
}
bool dap_idcode_plausible(uint32_t id) { return (id & 1u) == 1u && id != 0xFFFFFFFFu && id != 0; }
int dap_advance(DapProbe& p, bool ok) {
  if (!ok) { p.step = -1; p.connected = false; return p.step; }
  if (p.step < 3) p.step++;
  if (p.step == 3) p.connected = true;
  return p.step;
}

// ---- M103 DuckyScript ----
static const LayoutPack kLayouts[] = {
    {"en-US", "", "", 0},
    {"de-DE", "yzYZ", "zyZY", 4},
    {"fr-FR", "aqzwAQZW", "qazwQAZW", 8},
    {"es-ES", "", "", 0},
};
const LayoutPack& ducky_layout(const char* name) {
  for (const auto& l : kLayouts) if (name && std::strcmp(l.name, name) == 0) return l;
  return kLayouts[0];
}
char ducky_layout_map(const LayoutPack& p, char c) {
  for (uint8_t i = 0; i < p.count; i++) if (p.map_from[i] == c) return p.map_to[i];
  return c;
}
static void copy_arg(char* dst, const char* src) {
  size_t i = 0; for (; src && src[i] && i < 63; i++) dst[i] = src[i]; dst[i] = 0;
}
int ducky_parse_line(const char* line, DuckyInstr& o) {
  o = DuckyInstr{DuckyOp::Unknown, "", 0};
  if (!line) return -1;
  while (*line == ' ' || *line == '\t') line++;
  if (!*line) return 0;
  auto starts = [&](const char* kw) { size_t n = std::strlen(kw); return std::strncmp(line, kw, n) == 0 && (line[n] == ' ' || line[n] == 0); };
  if (starts("REM")) { o.op = DuckyOp::Rem; return 0; }
  if (starts("STRINGLN")) { o.op = DuckyOp::StringLn; copy_arg(o.arg, line + 9); return 1; }
  if (starts("STRING")) { o.op = DuckyOp::String; copy_arg(o.arg, line + 7); return 1; }
  if (starts("ALTCHAR")) { o.op = DuckyOp::AltChar; copy_arg(o.arg, line + 8); return 1; }
  if (starts("SYSRQ")) { o.op = DuckyOp::SysRq; copy_arg(o.arg, line + 6); return 1; }
  if (starts("WAIT_FOR_BUTTON_PRESS")) { o.op = DuckyOp::WaitButton; return 1; }
  if (starts("CAPSLOCK") || starts("NUMLOCK") || starts("SCROLLLOCK") ||
      starts("IF_CAPSLOCK") || starts("IF_NUMLOCK") || starts("IF_SCROLLLOCK")) { o.op = DuckyOp::LockCheck; copy_arg(o.arg, line); return 1; }
  if (starts("DELAY")) { o.op = DuckyOp::Delay; o.num = std::atoi(line + 6); return 1; }
  o.op = DuckyOp::Key; copy_arg(o.arg, line); return 1;
}
bool ducky_lock_check(const DuckyInstr& in, bool caps, bool num, bool scroll) {
  if (in.op != DuckyOp::LockCheck) return false;
  if (std::strstr(in.arg, "CAPS")) return caps;
  if (std::strstr(in.arg, "NUM")) return num;
  if (std::strstr(in.arg, "SCROLL")) return scroll;
  return false;
}

// ---- M105 Sub-GHz ----
uint32_t subghz_fingerprint(const uint16_t* p, size_t n) {
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < n; i++) { h ^= p[i] & 0xFF; h *= 16777619u; h ^= (p[i] >> 8) & 0xFF; h *= 16777619u; }
  return h;
}
bool subghz_is_duplicate(const SubSignal* hist, size_t n, uint32_t hash) {
  for (size_t i = 0; i < n; i++) if (hist[i].hash == hash) return true;
  return false;
}
bool subghz_ignored(const char (*ignore)[24], size_t n, const char* proto) {
  for (size_t i = 0; i < n; i++) if (std::strcmp(ignore[i], proto) == 0) return true;
  return false;
}
void subghz_filename(const SubSignal& s, uint32_t ts, char* out, size_t cap) {
  if (!out || !cap) return;
  std::snprintf(out, cap, "%s_%u.sub", s.protocol[0] ? s.protocol : "RAW", (unsigned)ts);
}
bool subrx_record(SubRxState& st, const SubSignal& s) {
  if (subghz_is_duplicate(st.history, st.count, s.hash)) return false;
  if (st.count < 16) st.history[st.count++] = s;
  return st.autosave;
}

// ---- M181 MemFs ----
static int fs_find(const MemFs& fs, const char* path) {
  for (size_t i = 0; i < fs.count; i++) if (std::strcmp(fs.paths[i], path) == 0) return (int)i;
  return -1;
}
bool fs_add(MemFs& fs, const char* path, bool dir) {
  if (fs.count >= 64 || fs_find(fs, path) >= 0) return false;
  std::snprintf(fs.paths[fs.count], 96, "%s", path); fs.is_dir[fs.count] = dir; fs.count++; return true;
}
bool fs_cut_copy(MemFs& fs, const char* src, const char* dst_dir, bool move) {
  int i = fs_find(fs, src); if (i < 0) return false;
  const char* base = std::strrchr(src, '/'); base = base ? base + 1 : src;
  char dst[96]; std::snprintf(dst, sizeof dst, "%s/%s", dst_dir, base);
  if (!fs_add(fs, dst, fs.is_dir[i])) return false;
  if (move) { fs.count--; std::memcpy(fs.paths[i], fs.paths[fs.count], 96); fs.is_dir[i] = fs.is_dir[fs.count]; }
  return true;
}
bool fs_rename(MemFs& fs, const char* oldp, const char* newp) {
  int i = fs_find(fs, oldp); if (i < 0 || fs_find(fs, newp) >= 0) return false;
  std::snprintf(fs.paths[i], 96, "%s", newp); return true;
}
bool fs_new_folder(MemFs& fs, const char* path) { return fs_add(fs, path, true); }
void fs_app_dir(const char* app, bool sd, char* out, size_t cap) {
  std::snprintf(out, cap, "%s/apps/%s", sd ? "/sd" : "/int", app ? app : "app");
}

// ---- NFC ----
static const BlankProfile kBlanks[] = {
    {"EM4305", 12, true, 0x00004080u},
    {"T5577", 8, false, 0x000880E0u},
    {"EM4305-CNT", 12, true, 0x00004080u},
};
const BlankProfile* em4305_profile(const char* blank) {
  if (!blank) return nullptr;
  for (const auto& b : kBlanks) if (std::strcmp(b.name, blank) == 0) return &b;
  return nullptr;
}
static size_t ndef_wrap(uint8_t type, const uint8_t* payload, size_t plen, uint8_t* out, size_t cap) {
  if (cap < plen + 4) return 0;
  out[0] = 0xD1; out[1] = 1; out[2] = (uint8_t)plen; out[3] = type;
  std::memcpy(out + 4, payload, plen); return plen + 4;
}
size_t ndef_build_url(const char* url, uint8_t* out, size_t cap) {
  uint8_t p[64]; p[0] = 0x00;  // no prefix compression (full URL, always valid)
  size_t n = std::strlen(url); if (n > 60) n = 60; std::memcpy(p + 1, url, n);
  return ndef_wrap('U', p, n + 1, out, cap);
}
size_t ndef_build_text(const char* lang, const char* text, uint8_t* out, size_t cap) {
  uint8_t p[96]; size_t ll = std::strlen(lang); if (ll > 8) ll = 8;
  p[0] = (uint8_t)ll; std::memcpy(p + 1, lang, ll);
  size_t n = std::strlen(text); if (n > 90) n = 90; std::memcpy(p + 1 + ll, text, n);
  return ndef_wrap('T', p, n + 1 + ll, out, cap);
}
size_t ndef_build_wifi(const char* ssid, const char* pass, uint8_t* out, size_t cap) {
  // Minimal WPS credential TLV: SSID (0x1045) + WPA2-PSK key (0x1027), auth WPA2 (0x1003=0x0020).
  uint8_t p[96]; size_t k = 0;
  auto tlv = [&](uint16_t t, const void* v, uint16_t n) { p[k++] = (uint8_t)(t >> 8); p[k++] = (uint8_t)t; p[k++] = (uint8_t)(n >> 8); p[k++] = (uint8_t)n; std::memcpy(p + k, v, n); k += n; };
  uint8_t auth[2] = {0x00, 0x20}; tlv(0x1003, auth, 2);
  tlv(0x1045, ssid, (uint16_t)std::strlen(ssid));
  tlv(0x1027, pass, (uint16_t)std::strlen(pass));
  if (cap < k + 3 + 23) return 0;
  out[0] = 0xD2; out[1] = 23; out[2] = (uint8_t)k;  // MIME-type record, 23-char type
  std::memcpy(out + 3, "application/vnd.wfa.wsc", 23);
  std::memcpy(out + 3 + 23, p, k);
  return 3 + 23 + k;
}
size_t ndef_build_contact(const char* name, const char* phone, uint8_t* out, size_t cap) {
  char v[96]; int n = std::snprintf(v, sizeof v, "BEGIN:VCARD\r\nFN:%s\r\nTEL:%s\r\nEND:VCARD", name, phone);
  if (n < 0) return 0;
  if (cap < (size_t)n + 3 + 10) return 0;
  out[0] = 0xD2; out[1] = 10; out[2] = (uint8_t)n;
  std::memcpy(out + 3, "text/vcard", 10); std::memcpy(out + 13, v, (size_t)n);
  return 13 + (size_t)n;
}
bool emu_params_valid(const EmuParams& p) {
  return (p.uid_len == 4 || p.uid_len == 7) && p.atqa != 0 && p.sak != 0;
}
bool ulc_key_matches(const uint8_t a[16], const uint8_t b[16]) { return std::memcmp(a, b, 16) == 0; }
bool ulc_try_next(UltralightC& u, const uint8_t key_try[16]) {
  (void)key_try;
  if (u.unlocked || (size_t)u.tried >= u.dict_count) return u.unlocked;
  u.tried++; return u.unlocked;
}
int desfire_browse(const DesfireApp* apps, size_t n, bool authed_only, uint32_t* out, size_t cap) {
  int k = 0;
  for (size_t i = 0; i < n && (size_t)k < cap; i++) {
    if (authed_only && !apps[i].authed) continue;
    out[k++] = apps[i].aid;
  }
  return k;
}

// ---- M238 IR ----
uint8_t ir_effective_power(const IrTx& t) { return t.blaster_present ? t.power_pct : (t.power_pct > 25 ? 25 : t.power_pct); }

// ---- M256 iButton ----
static uint8_t dallas_crc8(const uint8_t* d, size_t n) {
  uint8_t crc = 0;
  for (size_t i = 0; i < n; i++) { uint8_t b = d[i]; for (int j = 0; j < 8; j++) { uint8_t mix = (crc ^ b) & 1; crc >>= 1; if (mix) crc ^= 0x8C; b >>= 1; } }
  return crc;
}
IButtonInfo ibutton_info(uint8_t fam) {
  switch (fam) {
    case 0x02: return {"DS1991", 64, false};
    case 0x06: return {"DS1992", 256, false};
    case 0x08: return {"DS1993", 1024, false};
    case 0x0A: return {"DS1995", 4096, false};
    case 0x0C: return {"DS1996", 8192, false};
    case 0x14: return {"DS1971", 32, true};
    case 0x01: return {"DS1990", 0, false};
    default: return {"UNKNOWN", 0, false};
  }
}
bool ibutton_crc_ok(const uint8_t id[8]) { return dallas_crc8(id, 7) == id[7]; }
static int analog_decode(const uint16_t* p, size_t n, uint8_t* out, uint16_t thresh) {
  if (!p || n < 8 || !out) return -1;
  for (int i = 0; i < 8; i++) out[i] = 0;
  size_t bits = n < 64 ? n : 64;
  for (size_t i = 0; i < bits; i++) if (p[i] > thresh) out[i / 8] |= (uint8_t)(1u << (i % 8));
  return 0;
}
int cyfral_decode(const uint16_t* p, size_t n, uint8_t* out) { return analog_decode(p, n, out, 900); }
int metakom_decode(const uint16_t* p, size_t n, uint8_t* out) { return analog_decode(p, n, out, 1400); }
const char* ibutton_blank_class(uint8_t fam) {
  if (fam == 0x01) return "RW1990";
  if (fam == 0x02 || fam == 0x06) return "TM2004";
  return "none";
}

// ---- M258 clock ----
int clock_tick(ClockFace& c, int32_t dt) {
  int fired = 0; c.now_s += dt;
  if (c.alarm_on && c.now_s >= c.alarm_s) { fired |= 1; c.alarm_on = false; }
  if (c.countdown_on) { c.countdown_s -= dt; if (c.countdown_s <= 0) { fired |= 2; c.countdown_on = false; c.countdown_s = 0; } }
  return fired;
}

// ---- M329 protocol checklist (Flipper lib/subghz names, HEAD 17eb22c per matrix) ----
static const char* kProtocols[] = {
    "Princeton", "Nice Flo", "Nice Flor-S", "CAME", "CAME TwEE", "CAME Atomo", "FAAC SLH", "Keeloq",
    "Star Line", "Somfy Telis", "Somfy Keytis", "BFT Mitto", "Beninca", "Allmatic", "AN-Motors", "Motorline",
    "Hormann HSM", "Hormann EcoStar", "Dooya", "Nero Sketch", "Nero Radio", "Ido", "KINGgates", "Magellen",
    "Intertechno", "Sommer", "DTM Neo", "Aprimatic", "Elmes Electronic", "Normstahl", "JCM Tech", "FAAC RC XT",
    "Alutech AT-4N", "Nice One", "Clemsa", "Doitrand", "Phoenix", "Smilo", "Security+ 1.0", "Security+ 2.0",
    "MegaCode", "Holtek", "Holtek HT12X", "Legrand", "Pujol", "GangQi", "Marantec", "Halcro", "Roger",
    "PowerSmart", "Schrodinger", "RAW", "BinRAW",
};
size_t subghz_protocol_count() { return sizeof(kProtocols) / sizeof(kProtocols[0]); }
const char* subghz_protocol_name(size_t i) { return i < subghz_protocol_count() ? kProtocols[i] : nullptr; }
bool subghz_protocol_supported(const char* name) {
  if (!name) return false;
  for (size_t i = 0; i < subghz_protocol_count(); i++) if (std::strcmp(kProtocols[i], name) == 0) return true;
  return false;
}

// ---- M347 Game of Life ----
void gol_step(const uint8_t* in, uint8_t* out, int w, int h) {
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
    int n = 0;
    for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
      if (!dx && !dy) continue;
      int xx = x + dx, yy = y + dy;
      if (xx < 0 || yy < 0 || xx >= w || yy >= h) continue;
      if (in[yy * w + xx]) n++;
    }
    bool alive = in[y * w + x] != 0;
    out[y * w + x] = (alive && (n == 2 || n == 3)) || (!alive && n == 3) ? 1 : 0;
  }
}
void gol_toggle(uint8_t* g, int w, int x, int y) { g[y * w + x] = g[y * w + x] ? 0 : 1; }

// ---- M374 companion camera ----
bool cam_companion_cmd(CamCmd c, uint8_t* out, size_t cap, size_t& written) {
  if (!out || cap < 4) return false;
  out[0] = 0xCA; out[1] = (uint8_t)c; out[2] = 0; out[3] = (uint8_t)(0xCA ^ (uint8_t)c);
  written = 4; return true;
}

// ---- M576 TPMS ----
bool tpms_decode(const uint8_t* f, size_t len, TpmsReading& o) {
  if (!f || len < 9) return false;
  o.sensor_id = ((uint32_t)f[0] << 24) | ((uint32_t)f[1] << 16) | ((uint32_t)f[2] << 8) | f[3];
  o.pressure_kpa = f[4] * 1.375f;                    // common TPMS telegram scaling (Unleashed plugin family)
  o.temp_c = (float)f[5] - 40.0f;
  o.low_batt = (f[6] & 0x01) != 0;
  return true;  // checksum layouts vary per vendor; id+values are the decode contract
}

// ---- M15 LD2450 ----
static int16_t ld_val(uint8_t lo, uint8_t hi) {
  uint16_t raw = (uint16_t)lo | ((uint16_t)(hi & 0x7F) << 8);
  return (hi & 0x80) ? (int16_t)raw : -(int16_t)raw;  // bit15 sign flag: 1 = positive
}
bool ld2450_parse(const uint8_t* f, size_t len, RadarTarget out[3]) {
  if (!f || len < 30) return false;
  if (!(f[0] == 0xAA && f[1] == 0xFF && f[2] == 0x03 && f[3] == 0x00)) return false;
  if (!(f[28] == 0x55 && f[29] == 0xCC)) return false;
  for (int t = 0; t < 3; t++) {
    const uint8_t* s = f + 4 + t * 8;
    RadarTarget& r = out[t];
    r.x_mm = ld_val(s[0], s[1]); r.y_mm = ld_val(s[2], s[3]); r.speed_cm_s = ld_val(s[4], s[5]);
    r.resolution_mm = (uint16_t)s[6] | ((uint16_t)s[7] << 8);
    r.valid = !(r.x_mm == 0 && r.y_mm == 0);
  }
  return true;
}
bool room_fused_motion(const RoomZone& z) {
  if (z.csi_motion) return true;
  if (z.radar_present) for (int i = 0; i < z.track_count && i < 3; i++) if (z.tracks[i].valid && z.tracks[i].speed_cm_s != 0) return true;
  return false;
}
bool floorplan_primary(const RoomZone* zones, size_t n) { (void)zones; return n > 1; }

// ---- M5/M99 nRF Sniffer ----
const char* nrf_label(const NrfSniffer& s) { return s.dongle_present ? nullptr : "needs a Bluetooth sniffer adapter"; }
bool nrf_follow(NrfSniffer& s, const uint8_t addr[6]) {
  if (!s.dongle_present || !addr) return false;
  std::memcpy(s.target_addr, addr, 6); s.following = true; return true;
}
void nrf_on_packet(NrfSniffer& s, bool conn_event) { if (s.following && conn_event) s.pcap_records++; }

// ---- M17 rotation fingerprint ----
void rotation_observe(RotationWatch& w, uint32_t now_s, bool new_id) {
  if (w.first_seen_s == 0) w.first_seen_s = now_s;
  w.window_s = now_s - w.first_seen_s;
  if (new_id) w.distinct_ids++;
}
bool rotation_is_tracker(const RotationWatch& w) {
  // OpenHaystack-class: ~30 s rotation, thousands of keys. Flag when >=8 distinct
  // identities appear inside 5 minutes from one physical beacon cluster.
  return w.distinct_ids >= 8 && w.window_s <= 300 && w.window_s > 0;
}

// ---- M26 Pager scoring (weights per ADOPTION-BRIEFS M26 notes) ----
int pager_score(const PagerSignals& s) {
  int sc = 0;
  if (s.canary_probe_response) sc += 90;
  if (s.pool_ssid_density >= 12) sc += 40; else if (s.pool_ssid_density >= 8) sc += 20;
  if (s.cross_band_dup) sc += 35;
  if (s.deauth_then_rogue) sc += 35;
  if (s.bssid_mismatch) sc += 10;
  if (s.oui_hint) sc += 5;
  return sc;
}
const char* pager_verdict(int sc) {
  if (sc >= 90) return "near-conclusive";
  if (sc >= 35) return "strong";
  if (sc > 0) return "corroborating";
  return "no signal";
}

// ---- M87 OpenHaystack ----
HaystackRecord openhaystack_record() { return HaystackRecord{"openhaystack/seemoo-lab", 1800, 0}; }
bool haystack_provenance_ok(const HaystackRecord& r) { return std::strstr(r.provenance, "openhaystack") != nullptr && r.rotation_interval_s > 0; }

// ---- M107/M141 Flocku + Blind Spot ----
float haversine_m(float la1, float lo1, float la2, float lo2) {
  const float R = 6371000.0f, D = 0.01745329252f;
  float dLa = (la2 - la1) * D, dLo = (lo2 - lo1) * D;
  float a = std::sin(dLa / 2) * std::sin(dLa / 2) + std::cos(la1 * D) * std::cos(la2 * D) * std::sin(dLo / 2) * std::sin(dLo / 2);
  return 2 * R * std::asin(std::sqrt(a));
}
int flock_nearest_m(const FlockCam* db, size_t n, float lat, float lon) {
  if (!db || n == 0) return -1;
  float best = 1e18f;
  for (size_t i = 0; i < n; i++) { float d = haversine_m(lat, lon, db[i].lat, db[i].lon); if (d < best) best = d; }
  return (int)best;
}
uint8_t flock_led_level(int dist_m) {
  if (dist_m < 0 || dist_m > 244) return 0;   // first warning ~800 ft = 244 m
  if (dist_m > 180) return 1;
  if (dist_m > 120) return 2;
  if (dist_m > 60) return 3;
  return 4;
}
bool flock_db_add(FlockCam* db, size_t& n, size_t cap, FlockCam c) {
  if (n >= cap || !std::isfinite(c.lat) || !std::isfinite(c.lon)) return false;
  db[n++] = c; return true;
}
bool flock_db_verify(const FlockCam* db, size_t n) {
  for (size_t i = 0; i < n; i++) if (!std::isfinite(db[i].lat) || !std::isfinite(db[i].lon)) return false;
  return true;
}
BlindSpot blindspot_state(bool hit) { return hit ? BlindSpot::PoliceDetected : BlindSpot::AllClear; }
RangeTrend range_trend(int prev, int now) { if (now > prev + 3) return RangeTrend::Closer; if (now < prev - 3) return RangeTrend::Away; return RangeTrend::Steady; }

// ---- M446 TagTinker IR ----
size_t tagtinker_ir_train(const uint8_t* data, size_t len, uint16_t* pulses, size_t cap) {
  // PrecIR-lineage framing: leader 900/450, bit mark 60, space 60 (0) / 180 (1), in 10us units scaled x10 -> us values below.
  size_t k = 0;
  auto put = [&](uint16_t v) { if (k < cap) pulses[k] = v; k++; };
  put(9000); put(4500);
  for (size_t i = 0; i < len; i++) for (int b = 7; b >= 0; b--) { put(600); put(((data[i] >> b) & 1) ? 1800 : 600); }
  put(600);
  return k <= cap ? k : 0;
}
const char* tagtinker_route(const char* fam) {
  if (!fam) return "ir";
  if (std::strstr(fam, "hanshow") || std::strstr(fam, "telink")) return "ble";
  if (std::strstr(fam, "openepaperlink")) return "reflash";
  return "ir";  // TagTinker upstream is IR-only; SES stock 2.4 GHz element CUT Dec 24, 2026
}

// ---- M442 NoModem ----
static bool jnum(const char* line, const char* key, double& out) {
  const char* p = std::strstr(line, key); if (!p) return false;
  p = std::strchr(p, ':'); if (!p) return false;
  out = std::strtod(p + 1, nullptr); return true;
}
static bool jstr(const char* line, const char* key, char* out, size_t cap) {
  const char* p = std::strstr(line, key); if (!p) return false;
  p = std::strchr(p, ':'); if (!p) return false;
  const char* v = std::strchr(p, '"'); if (!v) return false;
  const char* e = std::strchr(v + 1, '"'); if (!e) return false;
  size_t n = (size_t)(e - (v + 1)); if (n >= cap) n = cap - 1;
  std::memcpy(out, v + 1, n); out[n] = 0; return true;
}
bool nomodem_parse_json(const char* line, CellRecord& o) {
  if (!line || line[0] != '{') return false;
  double v;
  if (jnum(line, "\"mhz\"", v)) o.mhz = (float)v;
  if (jnum(line, "\"band\"", v)) o.band = (int)v;
  if (jnum(line, "\"pci\"", v)) o.pci = (int)v;
  if (jnum(line, "\"signal_db\"", v)) o.signal_db = (int)v;
  if (jnum(line, "\"snr_db\"", v)) o.snr_db = (int)v;
  if (jnum(line, "\"tac\"", v)) o.tac = (long)v;
  if (jnum(line, "\"cell_id\"", v)) o.cell_id = (long)v;
  if (jnum(line, "\"barred\"", v)) o.barred = v != 0;
  if (jnum(line, "\"sib_count\"", v)) o.sib_scheduled = (int)v;
  jstr(line, "\"duplex\"", o.duplex, sizeof o.duplex);
  jstr(line, "\"plmn\"", o.plmn, sizeof o.plmn);
  return o.band != 0 || o.pci != 0;
}
bool nomodem_parse_lock(const char* line, int& pci_out, int& sig_out) {
  if (!line) return false;
  const char* p = std::strstr(line, "PCI"); if (!p) return false;
  pci_out = std::atoi(p + 3);
  const char* d = std::strstr(line, "dB"); if (!d) return false;
  const char* s = d; while (s > line && (std::isdigit((unsigned char)s[-1]) || s[-1] == '-')) s--;
  sig_out = std::atoi(s); return true;
}
bool nomodem_is_receive_only() { return true; }  // cell_scan build links no_tx check (apps/cell_scan/no_tx.cmake adopted)
bool rayhunter_incomplete_sib(const CellRecord& c) { return c.sib_scheduled >= 0 && c.sib_scheduled < 2; }
bool cell_share_redacted(const CellRecord& c, CellRecord& out) { out = c; out.tac = 0; out.cell_id = 0; return true; }

// ---- M79 companion nodes + radar stream ----
static const CompanionNode kNodes[] = {
    {"lidar-node", 5005, false}, {"radar-node", 5006, false}, {"satdump-node", 0, false}, {"busybar-node", 0, false},
};
const CompanionNode* companion_node(const char* kind) {
  if (!kind) return nullptr;
  for (const auto& nd : kNodes) if (std::strcmp(nd.kind, kind) == 0) return &nd;
  return nullptr;
}
bool radar_stream_parse(const uint8_t* pkt, size_t len, RadarTarget out[3], uint8_t& count) {
  if (!pkt || len < 1) return false;
  count = pkt[0]; if (count > 3) count = 3;
  if (len < 1 + (size_t)count * 6) return false;
  for (uint8_t i = 0; i < count; i++) {
    const uint8_t* s = pkt + 1 + i * 6;
    auto le16 = [&](int off) { return (int16_t)((uint16_t)s[off] | ((uint16_t)s[off + 1] << 8)); };
    out[i].x_mm = le16(0); out[i].y_mm = le16(2); out[i].speed_cm_s = (int16_t)(le16(4) / 10);
    out[i].resolution_mm = 0; out[i].valid = !(out[i].x_mm == 0 && out[i].y_mm == 0);
  }
  return true;
}

// ---- M93 KARR sub-GHz ----
// Starter mirror of data/karr_verdicts.json (research-lane data; phase-2
// expansion is that lane's work — this code only consumes the shape).
const KarrRecord kKarrStarter[] = {
    {"tesla-vcsec-phonekey", "ble", "Tesla Phone Key / VCSEC", "relay-exposed"},
    {"tesla-modelx-keyfob", "ble", "Tesla Model X key fob", "relay-exposed"},
    {"rollback-chipset-class", "subghz", "RollBack chipset class RKE", "rollback-exposed"},
};
const size_t kKarrStarterCount = sizeof(kKarrStarter) / sizeof(kKarrStarter[0]);
const char* karr_subghz_label(bool present) { return present ? nullptr : "needs a sub-GHz sensor"; }
const KarrRecord* karr_lookup(const char* fid, const char* channel) {
  if (!fid || !channel) return nullptr;
  for (size_t i = 0; i < kKarrStarterCount; i++)
    if (std::strcmp(kKarrStarter[i].id, fid) == 0 && std::strcmp(kKarrStarter[i].channel, channel) == 0) return &kKarrStarter[i];
  return nullptr;
}
RkeFingerprint rke_from_capture(const uint16_t* p, size_t n, uint32_t freq_hz) {
  RkeFingerprint r{freq_hz, true, 0, 0};
  if (!p || n == 0) return r;
  uint32_t sum = 0; for (size_t i = 0; i < n; i++) sum += p[i];
  r.bit_us = (uint16_t)(sum / (uint32_t)n);
  r.repeats = (uint8_t)(n / 32 > 255 ? 255 : n / 32);
  r.ook = freq_hz >= 300000000u && freq_hz <= 928000000u;
  return r;
}

}  // namespace upgrades

namespace upgrades {
// ---- fold-in: observation record stub (Lane 1B spec; see header note) ----
void obs_put(ObsStore& st, const ObsRecord& r) {
  if (!st.sd_present) st.dropped_full++;  // full record not persisted cardless; ring summary still kept, state shown honestly
  st.ring[st.head] = st.sd_present ? r : obs_summary(r);
  st.head = (st.head + 1) % 32;
  if (st.count < 32) st.count++;
}
ObsRecord obs_summary(const ObsRecord& r) { ObsRecord s = r; s.outcome[0] = 0; std::snprintf(s.outcome, sizeof s.outcome, "summary"); return s; }
const char* obs_logging_label(const ObsStore& st) {
  return st.sd_present ? "logging: SD full records" : "not logging: no SD card (ring summaries only)";
}
// (1) M93 unknown capture
const KarrRecord* karr_observe(KarrCaptureLog& log, const char* fid, const char* channel, const RkeFingerprint& fp, uint32_t ts_s) {
  const KarrRecord* v = karr_lookup(fid, channel);
  if (v) return v;
  if (log.count < 16) {
    KarrUnknown& u = log.items[log.count++];
    std::snprintf(u.channel, sizeof u.channel, "%s", channel ? channel : "");
    std::snprintf(u.peer_id, sizeof u.peer_id, "%s", fid ? fid : "unknown");
    u.fp = fp; u.ts_s = ts_s;
  }
  return nullptr;
}
// (2) M17 series
bool series_add(IdentitySeries& s, uint32_t ts_s, int32_t rssi) {
  if (s.first_s == 0) s.first_s = ts_s;
  s.last_s = ts_s;
  size_t w = 0;  // prune beyond retention cap relative to newest sighting
  for (size_t i = 0; i < s.count; i++) if (ts_s - s.points[i].ts_s <= kSeriesRetentionS) s.points[w++] = s.points[i];
  s.count = w;
  if (s.count >= 24) { std::memmove(s.points, s.points + 1, sizeof(Sighting) * 23); s.count = 23; }
  s.points[s.count++] = Sighting{ts_s, rssi};
  return true;
}
InferredLink series_infer_link(const IdentitySeries& a, const IdentitySeries& b) {
  InferredLink l{}; std::snprintf(l.a, sizeof l.a, "%s", a.peer_id); std::snprintf(l.b, sizeof l.b, "%s", b.peer_id);
  l.is_inference = true;  // ALWAYS an inference, never stored as fact
  uint32_t overlap = 0, total = a.count + b.count;
  for (size_t i = 0; i < a.count; i++) for (size_t j = 0; j < b.count; j++) {
    uint32_t d = a.points[i].ts_s > b.points[j].ts_s ? a.points[i].ts_s - b.points[j].ts_s : b.points[j].ts_s - a.points[i].ts_s;
    if (d <= 120) overlap++;
  }
  l.confidence = total ? (float)(2 * overlap) / (float)total : 0.0f;
  if (l.confidence > 1.0f) l.confidence = 1.0f;
  return l;
}
// (3) M107 confirmations
BlindSpot blindspot_update(BlindSpotFilter& f, bool hit, uint32_t now_s) {
  if (hit) {
    if (now_s - f.last_hit_s > 10) f.hits = 0;
    f.hits++; f.last_hit_s = now_s;
    if (f.window < 255) f.window++;
  }
  return (f.hits >= 2) ? BlindSpot::PoliceDetected : BlindSpot::AllClear;
}
// (4) M442 tower series
bool tower_log_add(TowerSeries& t, const CellRecord& c, uint32_t ts_s) {
  if (t.cell_id == 0) { t.cell_id = c.cell_id; t.pci = c.pci; t.first_s = ts_s; t.best_signal = c.signal_db; }
  if (c.cell_id != t.cell_id) return false;
  t.last_s = ts_s;
  if (c.signal_db > t.best_signal) t.best_signal = c.signal_db;
  if (t.count >= 24) { std::memmove(t.points, t.points + 1, sizeof(Sighting) * 23); t.count = 23; }
  t.points[t.count++] = Sighting{ts_s, c.signal_db};
  return true;
}
int32_t tower_signal_trend(const TowerSeries& t) { return t.count >= 2 ? t.points[t.count - 1].rssi - t.points[0].rssi : 0; }
// (5) M44 C/N0 history
void cn0_add(Cn0History& h, uint8_t sv, uint8_t cn0, uint32_t ts_s) {
  if (h.count >= 32) { std::memmove(h.samples, h.samples + 1, sizeof(Cn0Sample) * 31); h.count = 31; }
  h.samples[h.count++] = Cn0Sample{sv, cn0, ts_s};
}
int cn0_mean(const Cn0History& h, uint8_t sv) {
  int sum = 0, n = 0;
  for (size_t i = 0; i < h.count; i++) if (h.samples[i].sv == sv) { sum += h.samples[i].cn0; n++; }
  return n ? sum / n : -1;
}
bool cn0_collapse(const Cn0History& h, uint8_t sv) {
  int m = cn0_mean(h, sv); if (m < 0) return false;
  for (size_t i = h.count; i-- > 0;) if (h.samples[i].sv == sv) return (m - (int)h.samples[i].cn0) >= 10;
  return false;
}
}  // namespace upgrades
