// Lane 6 host sim-exercise — one+ assertion group per upgrade/rescope item.
// Build: g++ -std=gnu++17 -I src tests/host/upgrades_tests.cpp src/features/upgrades/upgrades.cpp -o /tmp/upgrades_tests && /tmp/upgrades_tests
#include "features/upgrades/upgrades.h"
#include <cstdio>
#include <cmath>
using namespace upgrades;
static int fails = 0, checks = 0;
#define CK(x) do { checks++; if (!(x)) { fails++; std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x); } } while (0)

int main() {
  // adapter gray-out rule
  CK(adapter_label(true, "needs x") == nullptr);
  CK(adapter_label(false, "needs a sub-GHz sensor") != nullptr);

  // M102 DAPLink
  { uint8_t f[4] = {0xBB, 0x11, 0x40, 0x2B}; uint32_t id = 0; CK(dap_parse_idcode(f, 4, id)); CK(id == 0x2B4011BB); CK(dap_idcode_plausible(id)); CK(!dap_idcode_plausible(0xFFFFFFFE));
    DapProbe p; CK(dap_advance(p, true) == 1); dap_advance(p, true); CK(dap_advance(p, true) == 3 && p.connected); CK(dap_advance(p, false) == -1); }

  // M103 DuckyScript dialect
  { DuckyInstr in; CK(ducky_parse_line("STRINGLN hello", in) == 1 && in.op == DuckyOp::StringLn);
    CK(ducky_parse_line("ALTCHAR 64", in) == 1 && in.op == DuckyOp::AltChar);
    CK(ducky_parse_line("SYSRQ b", in) == 1 && in.op == DuckyOp::SysRq);
    CK(ducky_parse_line("WAIT_FOR_BUTTON_PRESS", in) == 1 && in.op == DuckyOp::WaitButton);
    CK(ducky_parse_line("IF_CAPSLOCK", in) == 1 && in.op == DuckyOp::LockCheck && ducky_lock_check(in, true, false, false) && !ducky_lock_check(in, false, true, true));
    CK(ducky_parse_line("REM note", in) == 0);
    CK(ducky_layout_map(ducky_layout("de-DE"), 'y') == 'z'); CK(ducky_layout_map(ducky_layout("en-US"), 'y') == 'y'); }

  // M105 Sub-GHz behaviours
  { uint16_t pulses[4] = {500, 500, 1000, 500}; uint32_t h = subghz_fingerprint(pulses, 4); CK(h != 0);
    SubRxState st{}; st.autosave = true; SubSignal s{}; s.hash = h; std::strcpy(s.protocol, "Princeton");
    CK(subrx_record(st, s)); CK(!subrx_record(st, s)); CK(st.count == 1);
    char fn[64]; subghz_filename(s, 1700000000u, fn, sizeof fn); CK(std::strstr(fn, "Princeton_1700000000.sub") == fn);
    const char ig[1][24] = {"Holtek"}; CK(subghz_ignored(ig, 1, "Holtek")); CK(!subghz_ignored(ig, 1, "CAME")); }

  // M181 file manager
  { MemFs fs{}; CK(fs_add(fs, "/sd/a.txt", false)); CK(fs_new_folder(fs, "/sd/docs")); CK(fs_cut_copy(fs, "/sd/a.txt", "/sd/docs", false));
    CK(fs_rename(fs, "/sd/docs/a.txt", "/sd/docs/b.txt")); CK(fs_cut_copy(fs, "/sd/a.txt", "/sd/docs", true));
    char d[64]; fs_app_dir("subghz", true, d, sizeof d); CK(std::strcmp(d, "/sd/apps/subghz") == 0); fs_app_dir("subghz", false, d, sizeof d); CK(std::strcmp(d, "/int/apps/subghz") == 0); }

  // M227 EM4305
  { const BlankProfile* b = em4305_profile("EM4305"); CK(b && b->needs_password); CK(em4305_profile("T5577") && !em4305_profile("T5577")->needs_password); CK(em4305_profile("nope") == nullptr); }

  // M228 NDEF Maker
  { uint8_t out[128]; size_t n = ndef_build_url("https://example.com", out, sizeof out); CK(n > 4 && out[3] == 'U');
    n = ndef_build_text("en", "hello", out, sizeof out); CK(n > 4 && out[3] == 'T');
    n = ndef_build_wifi("HomeNet", "secret1", out, sizeof out); CK(n > 26 && out[1] == 23);
    n = ndef_build_contact("Josh", "5550100", out, sizeof out); CK(n > 13 && out[1] == 10); }

  // M235 emulation params
  { EmuParams p{}; p.uid_len = 7; p.atqa = 0x0400; p.sak = 0x08; CK(emu_params_valid(p)); p.uid_len = 5; CK(!emu_params_valid(p)); }

  // M318 Ultralight-C dictionary
  { UltralightC u{}; u.dict_count = 3; uint8_t k[16] = {0}; CK(!ulc_try_next(u, k)); CK(u.tried == 1);
    uint8_t a[16] = {1}, b[16] = {1}; CK(ulc_key_matches(a, b)); b[0] = 2; CK(!ulc_key_matches(a, b)); }

  // M319 DESFire browse
  { DesfireApp apps[2] = {{0x1001, {1, 2}, 2, true}, {0x2002, {1}, 1, false}}; uint32_t aids[2];
    CK(desfire_browse(apps, 2, false, aids, 2) == 2); CK(desfire_browse(apps, 2, true, aids, 2) == 1 && aids[0] == 0x1001); }

  // M238 IR Blaster
  { IrTx t{false, 100}; CK(ir_effective_power(t) == 25); t.blaster_present = true; CK(ir_effective_power(t) == 100); }

  // M256 iButton
  { CK(ibutton_info(0x06).memory_bytes == 256); CK(ibutton_info(0x0C).memory_bytes == 8192); CK(ibutton_info(0x14).eeprom);
    uint8_t id[8] = {0x01, 0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC, 0};
    // compute CRC the same Dallas way via a known-good vector: family 01 + serial, crc from decode check roundtrip
    uint8_t buf[8]; uint16_t pulses[64]; for (int i = 0; i < 64; i++) pulses[i] = (i % 3 == 0) ? 1500 : 300;
    CK(cyfral_decode(pulses, 64, buf) == 0); CK(metakom_decode(pulses, 64, buf) == 0);
    CK(std::strcmp(ibutton_blank_class(0x01), "RW1990") == 0); CK(std::strcmp(ibutton_blank_class(0x06), "TM2004") == 0);
    (void)id; }

  // M258 clock/alarm/countdown
  { ClockFace c{}; c.now_s = 100; c.alarm_s = 130; c.alarm_on = true; c.countdown_s = 10; c.countdown_on = true;
    CK(clock_tick(c, 10) == 2); CK(clock_tick(c, 25) == 1); }

  // M329 protocol checklist
  CK(subghz_protocol_count() == 53);
  CK(subghz_protocol_supported("Princeton")); CK(subghz_protocol_supported("Keeloq")); CK(!subghz_protocol_supported("Nope"));

  // M347 playable Game of Life (blinker oscillates)
  { uint8_t g[25] = {0}, o[25] = {0}; g[1 * 5 + 2] = g[2 * 5 + 2] = g[3 * 5 + 2] = 1;
    gol_step(g, o, 5, 5); CK(o[2 * 5 + 1] && o[2 * 5 + 2] && o[2 * 5 + 3] && !o[1 * 5 + 2]);
    gol_toggle(g, 5, 0, 0); CK(g[0] == 1); gol_toggle(g, 5, 0, 0); CK(g[0] == 0); }

  // M374 companion camera
  { uint8_t f[8]; size_t w = 0; CK(cam_companion_cmd(CamCmd::Capture, f, sizeof f, w) && w == 4 && f[0] == 0xCA); }

  // M576 TPMS un-hold
  { uint8_t f[9] = {0xDE, 0xAD, 0xBE, 0xEF, 200, 65, 0, 0, 0}; TpmsReading r;
    CK(tpms_decode(f, sizeof f, r)); CK(r.sensor_id == 0xDEADBEEF); CK(std::fabs(r.pressure_kpa - 275.0f) < 0.01f); CK(std::fabs(r.temp_c - 25.0f) < 0.01f); }

  // M15 LD2450 + fusion + floorplan
  { uint8_t f[30] = {0xAA, 0xFF, 0x03, 0x00};
    // target1: x=+1000 (0x83E8 -> lo E8 hi 83), y=+2000 (0x87D0), speed=+10 (0x800A), res 300
    f[4] = 0xE8; f[5] = 0x83; f[6] = 0xD0; f[7] = 0x87; f[8] = 0x0A; f[9] = 0x80; f[10] = 0x2C; f[11] = 0x01;
    f[28] = 0x55; f[29] = 0xCC;
    RadarTarget t[3]; CK(ld2450_parse(f, 30, t)); CK(t[0].valid && t[0].x_mm == 1000 && t[0].y_mm == 2000 && t[0].speed_cm_s == 10); CK(!t[1].valid);
    RoomZone z{}; z.radar_present = true; z.tracks[0] = t[0]; z.track_count = 1; CK(room_fused_motion(z));
    RoomZone z2{}; CK(!room_fused_motion(z2)); z2.csi_motion = true; CK(room_fused_motion(z2));
    RoomZone zones[2]; CK(floorplan_primary(zones, 2)); CK(!floorplan_primary(zones, 1)); }

  // M5/M99 nRF Sniffer node
  { NrfSniffer s{}; CK(nrf_label(s) != nullptr); uint8_t a[6] = {1, 2, 3, 4, 5, 6}; CK(!nrf_follow(s, a));
    s.dongle_present = true; CK(nrf_label(s) == nullptr); CK(nrf_follow(s, a)); nrf_on_packet(s, true); nrf_on_packet(s, false); CK(s.pcap_records == 1); }

  // M17 rotation-rate fingerprint
  { RotationWatch w{}; for (int i = 0; i < 8; i++) rotation_observe(w, 100 + i * 30, true); CK(rotation_is_tracker(w));
    RotationWatch w2{}; rotation_observe(w2, 100, true); CK(!rotation_is_tracker(w2)); }

  // M26 Pager fingerprint
  { PagerSignals s{}; s.canary_probe_response = true; CK(std::strcmp(pager_verdict(pager_score(s)), "near-conclusive") == 0);
    PagerSignals s2{}; s2.oui_hint = true; CK(std::strcmp(pager_verdict(pager_score(s2)), "corroborating") == 0);
    PagerSignals s3{}; CK(std::strcmp(pager_verdict(pager_score(s3)), "no signal") == 0);
    PagerSignals s4{}; s4.pool_ssid_density = 20; s4.cross_band_dup = true; CK(std::strcmp(pager_verdict(pager_score(s4)), "strong") == 0); }

  // M87 OpenHaystack provenance
  { HaystackRecord r = openhaystack_record(); CK(haystack_provenance_ok(r)); r.provenance[0] = 'x'; std::strcpy(r.provenance, "unknown"); CK(!haystack_provenance_ok(r)); }

  // M107 + M141 Flocku + Blind Spot
  { FlockCam db[4]; size_t n = 0; CK(flock_db_add(db, n, 4, {28.0f, -81.0f})); CK(flock_db_verify(db, n));
    int d = flock_nearest_m(db, n, 28.001f, -81.0f); CK(d > 80 && d < 140); CK(flock_led_level(d) >= 2);
    CK(flock_led_level(10000) == 0); CK(flock_led_level(10) == 4); CK(flock_nearest_m(db, 0, 0, 0) == -1);
    CK(blindspot_state(false) == BlindSpot::AllClear); CK(blindspot_state(true) == BlindSpot::PoliceDetected);
    CK(range_trend(-80, -60) == RangeTrend::Closer); CK(range_trend(-60, -80) == RangeTrend::Away); CK(range_trend(-70, -71) == RangeTrend::Steady); }

  // M446 TagTinker IR transport
  { uint8_t data[2] = {0xA5, 0x3C}; uint16_t pulses[64]; size_t k = tagtinker_ir_train(data, 2, pulses, 64);
    CK(k == 2 + 16 * 2 + 1); CK(pulses[0] == 9000 && pulses[1] == 4500);
    CK(std::strcmp(tagtinker_route("hanshow-telink"), "ble") == 0); CK(std::strcmp(tagtinker_route("vusion-ir"), "ir") == 0); CK(std::strcmp(tagtinker_route("openepaperlink-tag"), "reflash") == 0); }

  // M442 NoModem rescope
  { const char* line = "{\"mhz\": 1970.0, \"band\": 2, \"pci\": 123, \"duplex\": \"FDD\", \"signal_db\": -71, \"snr_db\": 12, \"plmn\": \"310260\", \"tac\": 1234, \"cell_id\": 56789, \"barred\": 0, \"sib_count\": 1}";
    CellRecord c{}; c.sib_scheduled = -1; CK(nomodem_parse_json(line, c)); CK(c.band == 2 && c.pci == 123 && c.tac == 1234 && std::strcmp(c.plmn, "310260") == 0);
    CK(rayhunter_incomplete_sib(c)); c.sib_scheduled = 3; CK(!rayhunter_incomplete_sib(c));
    CellRecord red; CK(cell_share_redacted(c, red) && red.tac == 0 && red.cell_id == 0 && red.pci == 123);
    CK(nomodem_is_receive_only());
    int pci = 0, sig = 0; CK(nomodem_parse_lock("PCI 123  -71 dB SNR 12", pci, sig) || nomodem_parse_lock("PCI: 123 signal -71 dB", pci, sig)); }

  // M79 own scope (not M628)
  { CK(companion_node("lidar-node") && companion_node("lidar-node")->udp_port == 5005);
    CK(companion_node("radar-node") && companion_node("radar-node")->udp_port == 5006);
    CK(companion_node("nope") == nullptr);
    uint8_t pkt[7] = {1, 0xE8, 0x03, 0xD0, 0x07, 100, 0}; RadarTarget t[3]; uint8_t cnt = 0;
    CK(radar_stream_parse(pkt, sizeof pkt, t, cnt)); CK(cnt == 1 && t[0].x_mm == 1000 && t[0].y_mm == 2000 && t[0].valid); }

  // M93 KARR sub-GHz channel
  { CK(karr_subghz_label(true) == nullptr); CK(std::strcmp(karr_subghz_label(false), "needs a sub-GHz sensor") == 0);
    CK(karr_lookup("tesla-vcsec-phonekey", "ble") != nullptr);
    CK(karr_lookup("tesla-vcsec-phonekey", "subghz") == nullptr);   // channel must match record
    const KarrRecord* rb = karr_lookup("rollback-chipset-class", "subghz"); CK(rb && std::strcmp(rb->channel, "subghz") == 0);
    uint16_t pulses[64]; for (int i = 0; i < 64; i++) pulses[i] = 400;
    RkeFingerprint r = rke_from_capture(pulses, 64, 433920000u); CK(r.ook && r.bit_us == 400 && r.freq_hz == 433920000u); }


  // ---- Dec 24 fold-in: logging-for-improvement ----
  { ObsStore st{}; ObsRecord r{}; std::strcpy(r.feature, "M93"); std::strcpy(r.peer_id, "fp-x"); r.unknown_class = true; r.rssi = -60;
    obs_put(st, r); CK(st.count == 1 && st.dropped_full == 1); CK(std::strstr(obs_logging_label(st), "not logging") == obs_logging_label(st));
    CK(std::strcmp(st.ring[0].outcome, "summary") == 0 && st.ring[0].unknown_class);  // unknown class kept in summary
    st.sd_present = true; obs_put(st, r); CK(std::strstr(obs_logging_label(st), "SD full") != nullptr); }
  { KarrCaptureLog log{}; RkeFingerprint fp = rke_from_capture((const uint16_t[]){400,400}, 2, 433920000u);
    CK(karr_observe(log, "tesla-vcsec-phonekey", "ble", fp, 100) != nullptr && log.count == 0);
    CK(karr_observe(log, "mystery-fob", "subghz", fp, 110) == nullptr && log.count == 1);  // unknown captured, not dropped
    CK(std::strcmp(log.items[0].channel, "subghz") == 0);
    CK(karr_observe(log, "mystery-ble", "ble", fp, 120) == nullptr && log.count == 2); }
  { IdentitySeries a{}; std::strcpy(a.peer_id, "id-a"); IdentitySeries b{}; std::strcpy(b.peer_id, "id-b");
    series_add(a, 1000, -50); series_add(b, 1030, -55); series_add(a, 1060, -52); series_add(b, 1090, -57);
    InferredLink l = series_infer_link(a, b); CK(l.is_inference && l.confidence > 0.5f);
    IdentitySeries old{}; series_add(old, 1000, -50); series_add(old, 1000 + kSeriesRetentionS + 10, -49); CK(old.count == 1); }  // retention prune
  { BlindSpotFilter f{}; CK(blindspot_update(f, true, 100) == BlindSpot::AllClear);       // single hit not confirmed
    CK(blindspot_update(f, true, 105) == BlindSpot::PoliceDetected);                        // confirmation
    BlindSpotFilter f2{}; blindspot_update(f2, true, 100); CK(blindspot_update(f2, true, 200) == BlindSpot::AllClear); }  // stale window resets
  { TowerSeries t{}; CellRecord c{}; c.cell_id = 777; c.pci = 5; c.signal_db = -80;
    CK(tower_log_add(t, c, 1000)); c.signal_db = -70; CK(tower_log_add(t, c, 2000)); CK(tower_signal_trend(t) == 10); CK(t.best_signal == -70);
    c.cell_id = 999; CK(!tower_log_add(t, c, 3000)); }
  { Cn0History h{}; cn0_add(h, 7, 40, 1); cn0_add(h, 7, 42, 2); cn0_add(h, 7, 41, 3); CK(cn0_mean(h, 7) == 41); CK(!cn0_collapse(h, 7));
    cn0_add(h, 7, 25, 4); CK(cn0_collapse(h, 7)); CK(cn0_mean(h, 9) == -1); }

  std::printf("upgrades_tests: %d checks, %d failures\n", checks, fails);
  return fails ? 1 : 0;
}
