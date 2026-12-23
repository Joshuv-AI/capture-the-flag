// Host unit tests for Lane 2 (Blue) pure-logic engines.
// The LVGL sim cannot reach these engines (no scan-core fan-out into
// Blue yet — Lane 1 dependency), so their DECIDED-spec behavior is
// pinned here instead. Build/run: tests/host/run_blue_tests.sh.
// Every expectation traces to a DECIDED block in
// docs/FUNCTIONAL-TEST-CASES.md or a rubric in docs/DOOR-CENSUS.md.

#include <cstdio>
#include <cstring>

#include "features/blue/alert_io.h"
#include "features/blue/attack.h"
#include "features/blue/baseline.h"
#include "features/blue/csi.h"
#include "features/blue/door_census.h"
#include "features/blue/echo_guard.h"
#include "features/blue/grid_down.h"
#include "features/blue/locate.h"
#include "features/blue/outage.h"
#include "features/blue/sentry.h"
#include "features/blue/spectrum.h"
#include "features/blue/sweeps.h"

static int g_checks = 0, g_fails = 0;
#define CHECK(cond, name)                                       \
    do {                                                        \
        ++g_checks;                                             \
        if (!(cond)) { ++g_fails; std::printf("FAIL %s\n", name); } \
    } while (0)

static BlueObs obs(const char *id, uint8_t kind) {
    BlueObs o{};
    std::snprintf(o.id, sizeof(o.id), "%s", id);
    o.kind = kind;
    o.rssi = -60;
    return o;
}

// Run a full baseline learning cycle: 20 sessions over 7 days, each
// session seeing `ids` at hour 12.
static void learn_place(const char *place, const char *const *ids, int n) {
    for (int s = 0; s < 20; ++s) {
        const uint16_t day = static_cast<uint16_t>(s * 7 / 20);  // spread over 7 days
        baseline_begin_session(place, day, static_cast<uint32_t>(s * 3600));
        for (int i = 0; i < n; ++i) baseline_observe(place, obs(ids[i], BK_AP), 12);
        baseline_end_session(place, static_cast<uint32_t>(s * 3600));
    }
}

int main() {
    // ---------- Baseline (gap #9 numbers) ----------
    baseline_reset_all();
    const char *home_ids[] = {"AA:01", "AA:02"};
    for (int s = 0; s < 19; ++s) {  // 19 sessions: not yet learned
        baseline_begin_session("home", 0, s * 3600);
        baseline_observe("home", obs("AA:01", BK_AP), 12);
        baseline_end_session("home", s * 3600);
    }
    CHECK(!baseline_learning_complete("home"), "baseline: 19 sessions still learning");
    BaselineChange ch{};
    CHECK(!baseline_poll_change(ch), "baseline: no change reports while learning");
    learn_place("home", home_ids, 2);
    CHECK(baseline_learning_complete("home"), "baseline: learned after 20 sessions / 7 days");
    CHECK(baseline_is_persistent("home", "AA:01"), "baseline: persistent rule (3 sess, 2 days)");
    CHECK(baseline_infrastructure_count("home") == 2, "baseline: infra set counts APs");

    // New persistent device after baseline -> NEW_PERSISTENT.
    for (int s = 0; s < 3; ++s) {
        baseline_begin_session("home", static_cast<uint16_t>(10 + s), 100000 + s * 3600);
        baseline_observe("home", obs("AA:01", BK_AP), 12);
        baseline_observe("home", obs("BB:09", BK_BLE), 12);
        baseline_end_session("home", 100000 + s * 3600);
    }
    bool got_new = false, got_door = false;
    while (baseline_poll_change(ch)) {
        if (ch.type == BLC_NEW_PERSISTENT && std::strcmp(ch.id, "BB:09") == 0) got_new = true;
        if (ch.type == BLC_NEW_DOOR) got_door = true;
    }
    CHECK(got_new, "baseline: new persistent device reported");
    CHECK(!got_door, "baseline: non-door new device is not a door alert");

    // New door device -> its own category (FT-49).
    for (int s = 0; s < 3; ++s) {
        baseline_begin_session("home", static_cast<uint16_t>(20 + s), 200000 + s * 3600);
        baseline_observe("home", obs("DD:01", BK_DOOR), 12);
        baseline_end_session("home", 200000 + s * 3600);
    }
    bool got_missing = false;
    while (baseline_poll_change(ch)) {
        if (ch.type == BLC_NEW_DOOR) got_door = true;
        if (ch.type == BLC_MISSING && std::strcmp(ch.id, "AA:02") == 0) got_missing = true;
    }
    CHECK(got_door, "baseline: new door device is its own alert (FT-49)");

    // Wrong-hour: baselined device at hour 3 (never seen then).
    baseline_begin_session("home", 30, 300000);
    baseline_observe("home", obs("AA:01", BK_AP), 3);
    baseline_end_session("home", 300000);
    bool got_wh = false;
    while (baseline_poll_change(ch)) if (ch.type == BLC_WRONG_HOUR) got_wh = true;
    CHECK(got_wh, "baseline: wrong-hour device reported");

    // Missing: persistent device absent 3 sessions spanning >= 24 h.
    // (AA:02's absence began earlier; its event may already have
    // fired in the drain above once the span reached 24 h.)
    for (int s = 0; s < 3; ++s) {
        baseline_begin_session("home", static_cast<uint16_t>(31 + s), 400000 + s * 30000);
        baseline_observe("home", obs("AA:01", BK_AP), 12);
        baseline_end_session("home", 400000 + s * 30000);
    }
    while (baseline_poll_change(ch)) if (ch.type == BLC_MISSING && std::strcmp(ch.id, "AA:02") == 0) got_missing = true;
    CHECK(got_missing, "baseline: missing after 3 absent sessions spanning 24 h");

    // ---------- Outage Sentinel (gap #4 numbers) ----------
    CHECK(outage_qualifies(8, 4), "outage: 4/8 gone qualifies");
    CHECK(!outage_qualifies(8, 3), "outage: 3/8 gone does not qualify");
    CHECK(outage_qualifies(6, 4), "outage: below 8, 4 gone + >=50% qualifies");
    CHECK(!outage_qualifies(6, 3), "outage: below 8, 3 gone does not qualify");
    CHECK(!outage_qualifies(3, 3), "outage: below 4 infra never qualifies");
    CHECK(!outage_qualifies(10, 1), "outage: single dropout never qualifies (FT-62)");

    outage_reset(10);
    const char *miss5[] = {"I1", "I2", "I3", "I4", "I5"};
    outage_scan(1000, miss5, 5);
    CHECK(outage_pending() && !outage_event_active(), "outage: pending before trend confirm");
    outage_scan(1000 + 89, miss5, 5);
    CHECK(!outage_event_active(), "outage: not confirmed before window+30 s");
    outage_scan(1000 + 90, miss5, 5);
    CHECK(outage_event_active(), "outage: confirmed at window close + 30 s (FT-61)");
    CHECK(outage_event().collapse_count == 5, "outage: collapse order recorded");
    const char *miss3[] = {"I3", "I4", "I5"};
    outage_scan(1200, miss3, 3);
    CHECK(outage_event().recovery_count == 2, "outage: recovery order recorded (FT-63)");
    outage_scan(1300, nullptr, 0);
    CHECK(!outage_event_active(), "outage: event ends on full recovery");
    // Reboot ride-out: collapse that recovers before confirm = no event.
    outage_reset(10);
    outage_scan(2000, miss5, 5);
    outage_scan(2030, nullptr, 0);
    outage_scan(2100, nullptr, 0);
    CHECK(!outage_event_active() && !outage_pending(), "outage: recovered set raises no event");

    // ---------- Sentry / Watchlist (gap #8 numbers) ----------
    sentry_reset();
    CHECK(sentry_in_scan_window(0), "sentry: scanning at cycle start");
    CHECK(!sentry_in_scan_window(60), "sentry: asleep mid-cycle (120 s wake / 10 s scan)");
    sentry_wake_now(61);
    CHECK(sentry_in_scan_window(65), "sentry: WAKE NOW forces a scan");
    CHECK(sentry_battery_hours(2000) > 24, "sentry: battery estimate in hours");

    watchlist_star("FP:STAR");
    trusted_add("FP:MINE");
    CHECK(sentry_observe("FP:STAR", "home", 1000) & SENTRY_ALERT_WATCHLIST,
          "watchlist: starred reappearance alerts (FT-52)");
    CHECK(sentry_observe("FP:MINE", "home", 1000) == SENTRY_ALERT_NONE,
          "watchlist: trusted never alerts (FT-53)");
    CHECK(sentry_log_count() == 2, "sentry: every sighting logged (FT-51)");
    sentry_observe("FP:FOL", "a", 2000);
    sentry_observe("FP:FOL", "b", 3000);
    CHECK(sentry_observe("FP:FOL", "c", 4000) & SENTRY_ALERT_FOLLOWER,
          "follower: 3 places within 24 h flags (FT-54)");
    sentry_observe("FP:SLOW", "a", 2000);
    sentry_observe("FP:SLOW", "b", 3000);
    CHECK(!(sentry_observe("FP:SLOW", "c", 2000 + 90000) & SENTRY_ALERT_FOLLOWER),
          "follower: places spread past 24 h do not flag");

    // ---------- Locate (gap #10 table) ----------
    CHECK(locate_beep_interval_ms(-50) == 125, "locate: -50 dBm -> 8 beeps/s");
    CHECK(locate_beep_interval_ms(-52) == 167, "locate: -55 step -> 6/s");
    CHECK(locate_beep_interval_ms(-60) == 250, "locate: -60 -> 4/s");
    CHECK(locate_beep_interval_ms(-75) == 667, "locate: -75 -> 1.5/s");
    CHECK(locate_beep_interval_ms(-90) == 2000, "locate: -90 -> 1 per 2 s");
    CHECK(locate_beep_interval_ms(-100) == 3000, "locate: below -90 -> floor 1 per 3 s");
    CHECK(locate_ring_eligible(ECO_APPLE_FINDMY) && locate_ring_eligible(ECO_TILE),
          "ring it: FindMy + Tile eligible");
    CHECK(!locate_ring_eligible(ECO_SAMSUNG_SMARTTAG) && !locate_ring_eligible(ECO_GENERIC_BLE),
          "ring it: other ecosystems absent (not stubbed)");
    locate_reset();
    locate_set_target("TG:01", ECO_APPLE_FINDMY);
    locate_sighting(-60, 1000);
    CHECK(!locate_signal_lost(1029), "locate: not lost at 29 s silence");
    CHECK(locate_signal_lost(1031), "locate: signal lost after 30 s silence");

    // ---------- Spectrum (gap #16 scales) ----------
    CHECK(spectrum_band(-50) == SPEC_BRIGHT && spectrum_band(-51) == SPEC_MID &&
          spectrum_band(-70) == SPEC_MID && spectrum_band(-71) == SPEC_DIM &&
          spectrum_band(-85) == SPEC_DIM && spectrum_band(-86) == SPEC_FLOOR,
          "spectrum: RSSI-to-color scale boundaries");
    spectrum_reset();
    spectrum_observe_wifi("AP:1", 6, -55, 100, true);
    spectrum_observe_wifi("AP:1", 6, -50, 110, true);  // same device: no double count
    spectrum_observe_wifi("AP:2", 1, -80, 110, false);
    spectrum_observe_ble("BLE:1", 110);
    CHECK(spectrum_network_count(120) == 2, "spectrum: unique BSSIDs counted once");
    CHECK(spectrum_ble_count(120) == 1, "spectrum: unique BLE counted");
    CHECK(spectrum_network_count(200) == 0, "spectrum: 60 s count window expires");
    CHECK(spectrum_channel_is_own(6) && spectrum_channel_rssi(6) == -50,
          "spectrum: own network marked, strongest kept");

    // ---------- Attack-Against-You ----------
    attack_reset();
    AttackAlert al{};
    for (int i = 0; i < 49; ++i) attack_observe_deauth("AP:X", 100);
    CHECK(!attack_poll_alert(al), "attack: 49 deauths in window = no flood alert");
    attack_observe_deauth("AP:X", 100);
    CHECK(attack_poll_alert(al) && al.type == ATK_DEAUTH_FLOOD, "attack: 50th deauth alerts");
    attack_reset();
    attack_observe_beacon("HomeNet", "AP:1", false, false, 0);
    attack_observe_beacon("HomeNet", "AP:2", true, false, 1);
    CHECK(attack_poll_alert(al) && al.type == ATK_EVIL_TWIN,
          "attack: same SSID, new BSSID, open clone = evil twin");
    attack_reset();
    for (int i = 0; i < 30; ++i) attack_observe_ble_spam(500);
    CHECK(attack_poll_alert(al) && al.type == ATK_BLE_SPAM_FLOOD,
          "attack: BLE spam-flood Hunter (M73) alerts");
    attack_reset();
    attack_observe_noise(95, 0, 0);
    CHECK(attack_poll_alert(al) && al.type == ATK_RF_JAM, "attack: jam suspect (M21)");
    attack_observe_noise(95, 5, 1);
    // (decodable frames present -> the second sample must not alert;
    // queue may still hold nothing new)
    attack_reset();
    attack_observe_probe_response("AP:P", "ssid-a", 0);
    attack_observe_probe_response("AP:P", "ssid-b", 0);
    attack_observe_probe_response("AP:P", "ssid-c", 0);
    CHECK(attack_poll_alert(al) && al.type == ATK_PINEAP, "attack: PineAP (M284)");
    attack_reset();
    attack_observe_beacon("Cafe", "AP:9", true, true, 0);
    CHECK(attack_poll_alert(al) && al.type == ATK_WPS_ENABLED, "attack: WPS flagged (M285)");

    // ---------- CSI (gap #15 bands + hysteresis) ----------
    CHECK(csi_band_for_index(9) == CSI_STILL && csi_band_for_index(10) == CSI_WALKING &&
          csi_band_for_index(45) == CSI_WALKING && csi_band_for_index(46) == CSI_ACTIVE,
          "csi: STILL <10, WALKING 10-45, ACTIVE >45");
    csi_reset();
    csi_bind_room("living", "AP:HOME");
    for (uint32_t t = 0; t <= 30000; t += 1000) csi_calibration_feed(1.0f, t);
    CHECK(csi_calibrated(), "csi: 30 s empty-room calibration completes");
    for (uint32_t t = 31000; t < 35000; t += 250) csi_feed(3.0f, t);
    CHECK(csi_current_band() == CSI_STILL, "csi: band holds during 5 s hysteresis");
    for (uint32_t t = 35000; t <= 41000; t += 250) csi_feed(3.0f, t);
    CHECK(csi_current_band() != CSI_STILL, "csi: band switches after 5 s hold");

    // ---------- Sweeps ----------
    sweeps_begin(SWEEP_HOTEL);
    CHECK(sweeps_verdict() == VERDICT_IN_PROGRESS, "sweeps: pending steps = in progress");
    for (std::size_t i = 0; i < sweeps_step_count(SWEEP_HOTEL); ++i) sweeps_set_step(i, STEP_PASS);
    CHECK(sweeps_verdict() == VERDICT_CLEAN, "sweeps: all pass = CLEAN");
    sweeps_set_step(0, STEP_FLAG);
    CHECK(sweeps_verdict() == VERDICT_NOT_CLEAN, "sweeps: any flag = NOT CLEAN");
    CHECK(sweeps_step_count(SWEEP_PRIVACY_CHECKUP) >= 4, "sweeps: privacy checkup steps exist");

    // ---------- Echo Guard (gap #11 numbers) ----------
    echo_reset();
    CHECK(echo_check(0xAB, -60, 12, 100, true) == REPLAY_NOT_ENROLLED,
          "echo: unenrolled signal cannot be judged");
    echo_enroll_capture(0xAB, -60, 12);
    echo_enroll_capture(0xAB, -62, 12);
    CHECK(!echo_enrolled(), "echo: 2 captures = not enrolled");
    echo_enroll_capture(0xAB, -58, 12);
    CHECK(echo_enrolled(), "echo: 3 identical captures = enrolled");
    CHECK(echo_check(0xAB, -60, 12, 1000, true) == REPLAY_OK, "echo: normal arrival OK");
    CHECK(echo_check(0xAB, -60, 12, 1030, true) == REPLAY_DUP_WINDOW,
          "echo: identical frame twice in 60 s flags (FT-59)");
    CHECK(echo_check(0xAB, -80, 12, 2000, true) == REPLAY_GEOMETRY,
          "echo: RSSI 15+ dB off median flags (FT-58)");
    CHECK(echo_check(0xAB, -60, 3, 3000, true) == REPLAY_WRONG_HOUR,
          "echo: wrong-hour arrival flags");
    CHECK(std::strstr(echo_fix_text(REPLAY_DUP_WINDOW, true), "rolling-code") != nullptr,
          "echo: verdict carries the plain-language fix (FT-60)");
    mesh_anti_replay_reset();
    CHECK(mesh_anti_replay_accept(1, 10) && mesh_anti_replay_accept(1, 11),
          "mesh: fresh sequences accepted");
    CHECK(!mesh_anti_replay_accept(1, 10), "mesh: replayed sequence rejected (M47)");
    CHECK(meacon_check(10, 12, 12, 0) & MEACON_CLOCK_DRIFT, "meacon: clock drift flags (M48)");
    CHECK(meacon_check(0, 1, 10, 0) & MEACON_SAT_COLLAPSE, "meacon: sat collapse flags");
    CHECK(echo_integrity_score(0, true, false) == 100, "integrity: clean signal = 100 (M50)");
    CHECK(echo_integrity_score(20, true, false) <= 50, "integrity: geometry break cuts score");

    // ---------- Door Census + Posture rubric (gap #2) ----------
    DoorAdv adv{};
    std::snprintf(adv.name, sizeof(adv.name), "Ring Doorbell");
    DoorRecord rec = door_classify(adv, -55, 100);
    CHECK(rec.door_class == DOOR_VIDEO_DOORBELL && rec.confidence == CONF_REPORTED,
          "door: Ring classified from its own announcement");
    DoorAdv adv2{};
    adv2.lock_service = true;
    rec = door_classify(adv2, -55, 100);
    CHECK(rec.door_class == DOOR_SMART_LOCK &&
          std::strcmp(rec.make_model, "unknown smart lock") == 0 && rec.confidence == CONF_NONE,
          "door: unsupported make = class-level, no guessing (FT-66)");
    DoorAdv adv3{};
    std::snprintf(adv3.name, sizeof(adv3.name), "eufy Lock");
    std::snprintf(adv3.via_hub, sizeof(adv3.via_hub), "HomeBase");
    rec = door_classify(adv3, -55, 100);
    CHECK(rec.confidence == CONF_INFERRED &&
          std::strcmp(door_confidence_name(rec.confidence), "probable") == 0,
          "door: hubbed door is inferred / 'probable'");

    // Rubric worked examples from DOOR-CENSUS.md: screen 27 (one
    // Minor) = B; screen 28 (NOTE only) = A.
    DoorChecks base{};
    base.auth_before_change = TRI_PASS;
    base.encryption = ENC_SECURE;
    base.fob = FOB_ROLLING;
    base.fw_behind = 0;
    base.vuln = VULN_NONE;
    base.lab_probe_answered = TRI_FAIL;  // refused, as required
    DoorChecks c27 = base;
    c27.fw_behind = 1;
    CHECK(door_grade(c27, false).grade == 'B', "door rubric: one Minor = B (screen 27)");
    DoorChecks c28 = base;
    c28.bell_stream_e2e = TRI_PASS;
    c28.bell_lan_exposed = TRI_FAIL;
    c28.bell_announces_lan = true;  // NOTE only
    CHECK(door_grade(c28, true).grade == 'A', "door rubric: NOTE only = A (screen 28)");
    DoorChecks cbad = base;
    cbad.auth_before_change = TRI_FAIL;
    cbad.encryption = ENC_NONE;
    CHECK(door_grade(cbad, false).grade == 'F', "door rubric: 2 Critical = F");
    DoorChecks cpart = base;
    cpart.auth_before_change = TRI_UNKNOWN;
    DoorGrade pg = door_grade(cpart, false);
    CHECK(pg.partial && pg.grade == 'B', "door rubric: unchecked Critical caps at B (partial)");

    // ---------- Grid-Down software members ----------
    CHECK(radio_noaa_preset(0) == 162400 && radio_noaa_preset(6) == 162550 &&
          radio_noaa_preset(7) == 0, "griddown: 7 NOAA presets (M40)");
    rad_reset();
    for (int i = 0; i < 100; ++i) rad_pulse(1000);
    CHECK(rad_cpm(1000) == 100, "griddown: CPM counts pulses in window (M41)");
    CHECK(rad_usv_h(1000, kRadDefaultFactor) > 0.33f, "griddown: uSv/h estimate converts");
    air_reset();
    CHECK(!air_feed_pm(200.0f, 0), "griddown: single PM spike never alarms (M42)");
    air_feed_pm(40.0f, 1);
    air_feed_pm(45.0f, 2);
    CHECK(air_feed_pm(50.0f, 3), "griddown: 3 rising readings above threshold alarm");
    beacon_reset(600);
    beacon_checkin(1000);
    CHECK(!beacon_missed(1500) && beacon_missed(1700), "griddown: missed check-in dead-man (M43)");
    CHECK(gps_watch_check(false, 0, 10, 0, 0) & GPS_LOCK_LOST, "griddown: GPS lock lost (M44)");
    CHECK(gps_watch_check(true, 12, 12, 0, 30) & GPS_CLOCK_DISAGREE, "griddown: GPS clock disagree");
    CHECK(offline_ref_count() == 5, "griddown: offline reference sections indexed (M45)");

    // ---------- Alert IO (CYD onboard LED / speaker / light sensor) ----------
    CHECK(blue_led_pattern(ALERT_NONE).period_ms == 0 &&
          blue_led_pattern(ALERT_NONE).r == 0, "alertio: NONE = LED off");
    CHECK(blue_led_pattern(ALERT_CRITICAL).r == 200 &&
          blue_led_pattern(ALERT_CRITICAL).period_ms == 250,
          "alertio: CRITICAL = red, fastest blink");
    CHECK(blue_led_pattern(ALERT_INFO).period_ms == 0 &&
          blue_led_pattern(ALERT_INFO).b > 0, "alertio: INFO = steady blue");
    ToneNote notes[3];
    CHECK(blue_tone_sequence(TONE_WATCHLIST_HIT, notes, 3) == 2 && notes[0].freq_hz == 880,
          "alertio: watchlist hit is a two-tone speaker alert");
    CHECK(blue_tone_sequence(TONE_LOCATE_BEEP, notes, 3) == 1 && notes[0].dur_ms == 60,
          "alertio: locate beep is one short note (rate from locate.h)");
    CHECK(blue_backlight_pct(2.0f) == 35 && blue_backlight_pct(5.0f) == 35 &&
          blue_backlight_pct(30.0f) == 55 && blue_backlight_pct(100.0f) == 75 &&
          blue_backlight_pct(500.0f) == 100, "alertio: ambient dimming curve boundaries");
    // Sink behavior: unbound emits are safe no-ops; bound sink gets
    // LED + tone + blink + dimming calls.
    blue_alert_set_level(ALERT_URGENT);
    blue_alert_play(TONE_ATTACK);
    static int led_calls, tone_calls, bl_calls;
    led_calls = tone_calls = bl_calls = 0;
    static BlueAlertSink sink = {
        [](uint8_t, uint8_t, uint8_t) { ++led_calls; },
        [](uint16_t, uint16_t) { ++tone_calls; },
        [](uint8_t) { ++bl_calls; },
    };
    blue_alert_bind(&sink);
    blue_alert_set_level(ALERT_URGENT);
    CHECK(led_calls == 1, "alertio: set_level emits LED state once");
    blue_alert_play(TONE_WATCHLIST_HIT);
    CHECK(tone_calls == 2, "alertio: play emits every note to the speaker sink");
    blue_alert_tick(300, 500.0f);   // urgent period 500 ms, 50% duty: 300 = off phase
    CHECK(led_calls >= 2, "alertio: tick drives blink phases");
    CHECK(bl_calls == 1, "alertio: first lux reading applies backlight");
    blue_alert_tick(400, 480.0f);   // still off phase, same lux band: no new calls
    CHECK(led_calls == 2, "alertio: no blink re-emit inside one phase");
    CHECK(bl_calls == 1, "alertio: dimming re-applies only on band change");
    blue_alert_bind(nullptr);
    blue_alert_set_level(ALERT_NONE);
    CHECK(attack_alert_total() >= 0, "attack: alert total accessor linked");

    std::printf("BLUE TESTS: %d checks, %d failures\n", g_checks, g_fails);
    return g_fails ? 1 : 0;
}
