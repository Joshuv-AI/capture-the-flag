// Host tests for Lane 2's Sentry always-on layer (Dec 24, 2026):
// boot baseline window, posture hysteresis, two-tier pop-ups,
// evidence bundles + corroboration, forwarding hooks, definition
// packs, the M672 pairing detector, the M673 door triggers,
// retention/wipe. ASan/UBSan build (run_sentry_tests.sh).
#include <cstdio>
#include <cstring>

static int g_checks = 0, g_fails = 0;
#define CHECK(cond, name)                                       \
    do {                                                        \
        ++g_checks;                                             \
        if (!(cond)) {                                          \
            ++g_fails;                                          \
            std::printf("FAIL: %s\n", name);                    \
        }                                                       \
    } while (0)
#include <string>
#include <vector>

#include "features/blue/noise_floor.h"
#include "features/blue/notify.h"
#include "features/blue/sentry.h"
#include "features/blue/sentry_observe_record.h"
#include "features/blue/sentry_detect.h"
#include "features/blue/sentry_evidence.h"
#include "features/blue/sentry_forward.h"
#include "features/blue/sentry_layer.h"
#include "features/blue/sentry_packs.h"

namespace {

BlueObs obs(const char *id, uint8_t kind, int8_t rssi = -60) {
    BlueObs o{};
    std::snprintf(o.id, sizeof(o.id), "%s", id);
    o.kind = kind;
    o.rssi = rssi;
    return o;
}

void reset_all() {
    slayer_reset();
    sentry_reset();
    notify_reset();
    evidence_reset();
    obsrec_reset();
    obsrec_bind_sink(nullptr);
    obsrec_set_card_present(false);
    obsrec_set_credential_flow(false);
    noise_floor_reset();
    noise_floor_bind_sink(nullptr);
    noise_floor_set_card_present(false);
    sentry_forward_reset();
    pairing_reset();
    probing_reset();
    door_trigger_reset();
    sentry_packs_unload_all();
}

// Boot at t=1000 with AP1/AP2 in the room; settle past the new-place
// min with a stable picture; returns the armed time.
uint32_t boot_and_settle(const char *place = "home") {
    slayer_boot(place, 1000);
    CHECK(slayer_state() == SL_SETTLING, "layer: settling after boot");
    CHECK(slayer_coverage() == COV_SETTLING, "layer: coverage honestly settling");
    slayer_observe(obs("AA:AP1", BK_AP), "net1", 1010);
    slayer_observe(obs("AA:AP2", BK_AP), "net2", 1020);
    slayer_tick(1100);  // 100 s in, stable but below min 120
    CHECK(slayer_state() == SL_SETTLING, "layer: min window holds (slow beacons)");
    slayer_tick(1151);  // 151 s in, >=30 s stable
    CHECK(slayer_state() == SL_ARMED, "layer: adaptive close after min+stable");
    return 1151;
}

// ---- forwarding sinks (test doubles) ----
std::string g_mqtt_payload;
bool mqtt_ok(const char *, const char *p) { g_mqtt_payload = p; return true; }
bool hook_fail(const char *, const char *) { return false; }

// ---- plog sink (test double for the Lane 1 logging API) ----
std::vector<SentryLogRecord> g_plog;
bool plog_write(const SentryLogRecord &r) { g_plog.push_back(r); return true; }

// ---- pack verifier (test double over the FT-75 contract) ----
bool verify_sum(const uint8_t *pack, std::size_t len, const uint8_t pub[32]) {
    (void)pub;
    if (len < 64) return false;
    uint8_t sum = 0;
    for (std::size_t i = 0; i + 64 < len; ++i) sum ^= pack[i];
    for (int i = 0; i < 64; ++i) {
        if (pack[len - 64 + i] != sum) return false;
    }
    return true;
}

std::vector<uint8_t> make_pack(const char *name, uint32_t version, const char *body) {
    std::vector<uint8_t> p;
    const char *magic = "CTFPACK1";
    p.insert(p.end(), magic, magic + 8);
    p.insert(p.end(), name, name + std::strlen(name) + 1);
    for (int i = 0; i < 4; ++i) p.push_back((version >> (8 * i)) & 0xFF);
    const uint32_t blen = std::strlen(body);
    for (int i = 0; i < 4; ++i) p.push_back((blen >> (8 * i)) & 0xFF);
    p.insert(p.end(), body, body + blen);
    uint8_t sum = 0;
    for (uint8_t b : p) sum ^= b;
    for (int i = 0; i < 64; ++i) p.push_back(sum);
    return p;
}

}  // namespace

int main() {
    // ---------- two-tier pop-up surface ----------
    reset_all();
    NotifyPopup pop{};
    CHECK(notify_post(TIER_NOTICE, "Sentry is learning", "Learning the room", 100) != 0,
          "notify: notice posts");
    CHECK(notify_current(100, pop) && pop.tier == TIER_NOTICE, "notify: notice is tier 0");
    CHECK(notify_tier_accent(TIER_SENTRY) != notify_tier_accent(TIER_NOTICE),
          "notify: sentry tier visually distinct (accent)");
    CHECK(notify_tier_ttl(TIER_SENTRY) > notify_tier_ttl(TIER_NOTICE),
          "notify: sentry tier dwells longer");
    CHECK(!notify_current(200, pop), "notify: notice expires on its own");
    // Clean content discipline: over-long content is capped, not wrapped.
    notify_post(TIER_SENTRY, "a very long title that goes on and on and on",
                "a very long body that also goes on and on and on and on and on", 300);
    CHECK(notify_current(300, pop) && std::strlen(pop.title) < kNotifyTitleCap &&
              std::strlen(pop.body) < kNotifyBodyCap,
          "notify: pop-up carries only what it needs (capped)");

    // ---------- boot window: attack override + appearance hold ----------
    reset_all();
    slayer_boot("home", 1000);
    CHECK(slayer_attack_event(SDET_JAM, "ch6", EV_CH_WIFI, 0, 1010) != 0,
          "layer: active attack alerts during baseline window (override)");
    CHECK(evidence_count() == 1, "layer: override alert captured evidence");
    CHECK(slayer_observe(obs("AA:NEW", BK_AP), "newnet", 1020) == 0,
          "layer: appearance alerts held while settling");
    slayer_tick(1000 + kSettleMaxS + 1);
    CHECK(slayer_state() == SL_ARMED, "layer: window closes at max even if unstable");

    // ---------- armed: detection 1 + tamper (det 9) ----------
    reset_all();
    const uint32_t armed = boot_and_settle();
    CHECK(slayer_coverage() == COV_FULL, "layer: full coverage when armed+stationary");
    CHECK(slayer_observe(obs("AA:NEW", BK_AP), "newnet", armed + 10) != 0,
          "layer: new AP vs baseline alerts (det 1)");
    // Baseline AP disappears past the tamper span, then returns.
    slayer_observe(obs("AA:AP2", BK_AP), "net2", armed + 20);
    slayer_tick(armed + 20 + kTamperAbsentS + 1);
    CHECK(slayer_observe(obs("AA:AP1", BK_AP), "net1", armed + 30 + kTamperAbsentS) != 0,
          "layer: baseline device gone+returned = tamper (det 9)");

    // ---------- lingering (det 6) ----------
    reset_all();
    const uint32_t a2 = boot_and_settle();
    uint32_t linger_id = 0;
    for (int i = 0; i < 6; ++i) {
        const uint32_t id = slayer_observe(obs("BB:LINGER", BK_BLE), nullptr, a2 + i * 40);
        if (id) linger_id = id;
    }
    CHECK(linger_id != 0, "layer: persistent non-baseline device = lingering (det 6)");

    // ---------- radio-sharing honesty ----------
    reset_all();
    boot_and_settle();
    notify_reset();
    slayer_set_radio_owner(RADIO_OTHER_FEATURE, 5000);
    CHECK(slayer_coverage() == COV_REDUCED_RADIO, "layer: radio busy = reduced coverage");
    CHECK(notify_current(5000, pop) && pop.tier == TIER_NOTICE &&
              std::strstr(pop.title, "reduced") != nullptr,
          "layer: degraded coverage stated as a pop-up");
    CHECK(slayer_observe(obs("AA:NEW2", BK_AP), "n2", 5010) == 0,
          "layer: no appearance claims while it cannot hear");
    slayer_set_radio_owner(RADIO_SENTRY, 5020);
    CHECK(slayer_coverage() == COV_FULL, "layer: coverage restored with radio");

    // ---------- posture: mobile suppresses appearance, keeps persistence ----------
    reset_all();
    const uint32_t a3 = boot_and_settle();
    const char *strangers[] = {"CC:1", "CC:2", "CC:3"};
    for (int cyc = 0; cyc < 3; ++cyc) {
        slayer_scan_cycle(strangers, 3, a3 + 100 + cyc * 60);
    }
    CHECK(slayer_posture() == SL_MOBILE, "layer: sustained turnover -> mobile (hysteresis)");
    CHECK(std::strcmp(slayer_posture_label(), "Moving") == 0, "layer: posture indicator");
    CHECK(slayer_coverage() == COV_MOBILE_PARTIAL, "layer: mobile coverage stated partial");
    CHECK(slayer_observe(obs("DD:SCENERY", BK_AP), "cafe", a3 + 400) == 0,
          "layer: appearance suppressed while mobile (scenery)");
    watchlist_star("DD:STAR");
    CHECK(slayer_observe(obs("DD:STAR", BK_BLE), nullptr, a3 + 410) != 0,
          "layer: watchlist stays live while mobile");
    // One home-ish cycle does NOT flap back; three stable cycles re-settle.
    const char *home_ids[] = {"AA:AP1", "AA:AP2"};
    slayer_scan_cycle(home_ids, 2, a3 + 500);
    CHECK(slayer_posture() == SL_MOBILE, "layer: no posture flapping (hysteresis)");
    slayer_scan_cycle(home_ids, 2, a3 + 560);
    slayer_scan_cycle(home_ids, 2, a3 + 620);
    CHECK(slayer_state() == SL_SETTLING, "layer: stopped -> re-settle window opens");

    // ---------- saved per-place baseline: fast settle ----------
    reset_all();
    CHECK(slayer_baseline_import("cabin", "AA:AP1\nAA:AP2\n"), "layer: baseline import");
    slayer_boot("cabin", 2000);
    slayer_observe(obs("AA:AP1", BK_AP), "net1", 2010);
    slayer_tick(2000 + kSettleMinKnownS + kSettleStableS + 1);
    CHECK(slayer_state() == SL_ARMED, "layer: known place settles on the fast min");
    char exp_buf[64];
    CHECK(slayer_baseline_export("cabin", exp_buf, sizeof(exp_buf)) &&
              std::strstr(exp_buf, "AA:AP1") != nullptr,
          "layer: baseline export round-trips");

    // ---------- evidence: corroboration + plog + retention ----------
    reset_all();
    CHECK(evidence_corroboration_score(EV_CH_WIFI) == 1 &&
              evidence_corroboration_score(EV_CH_WIFI | EV_CH_MOTION) == 2,
          "evidence: score counts distinct channels");
    CHECK(!evidence_corroborated(EV_CH_BLE) && evidence_corroborated(EV_CH_BLE | EV_CH_DOOR),
          "evidence: two channels corroborate, one does not");
    const uint8_t raw[4] = {0xDE, 0xAD, 0xBE, 0xEF};
    evidence_capture(SDET_LINGERING, "BB:X", EV_CH_BLE, -70, raw, 4, 100, "home/stationary",
                     false, 0, 0);
    EvidenceBundle b{};
    CHECK(evidence_at(0, b) && b.raw_len == 4 && b.raw[0] == 0xDE && !b.has_coords,
          "evidence: raw bytes kept; coords absent when no position (never faked)");
    CHECK(evidence_unlogged() == 1, "evidence: unbound plog counted honestly");
    g_plog.clear();
    evidence_bind_plog(plog_write);
    evidence_capture(SDET_JAM, "ch6", EV_CH_WIFI, 0, nullptr, 0, 200, "home/stationary",
                     true, 28.5f, -81.3f);
    CHECK(g_plog.size() == 1 && std::strcmp(g_plog[0].feature, "sentry") == 0 &&
              g_plog[0].bundle.has_coords,
          "evidence: plog record carries provenance + coords when available");
    CHECK(evidence_unlogged() == 1, "evidence: bound plog stops the unlogged count");
    evidence_bind_plog(nullptr);
    EvidenceBundle hi{}, lo{};
    hi.score = 2; hi.now_s = 50; lo.score = 1; lo.now_s = 999;
    CHECK(evidence_ranks_above(hi, lo), "evidence: corroborated ranks above single-channel");
    evidence_set_retention(100, 0);  // 100 s max age
    evidence_capture(SDET_JAM, "ch6", EV_CH_WIFI, 0, nullptr, 0, 100000, "x", false, 0, 0);
    CHECK(evidence_count() == 1, "evidence: retention prunes aged bundles");

    // ---------- forwarding hooks ----------
    reset_all();
    SentryForwardSink sink{};
    sink.mqtt = mqtt_ok;
    sink.webhook = hook_fail;
    sentry_forward_bind(&sink);
    SentryForwardConfig cfg{};
    cfg.mqtt_enabled = true;
    cfg.webhook_enabled = true;
    std::snprintf(cfg.mqtt_topic_prefix, sizeof(cfg.mqtt_topic_prefix), "ctf/sentry");
    std::snprintf(cfg.webhook_url, sizeof(cfg.webhook_url), "http://node.local/hook");
    sentry_forward_configure(cfg);
    EvidenceBundle fb{};
    fb.alert_id = 7; fb.now_s = 42; fb.det_class = SDET_EVIL_TWIN;
    std::snprintf(fb.subject, sizeof(fb.subject), "HomeNet");
    CHECK(sentry_forward_alert(fb, "home") == 1, "forward: mqtt accepts, webhook fails");
    CHECK(sentry_forward_sent() == 1 && sentry_forward_failed() == 1,
          "forward: accepts and failures both counted (stated, not hidden)");
    CHECK(g_mqtt_payload.find("evil twin") != std::string::npos,
          "forward: JSON payload carries the detection class");

    // ---------- definition packs (M57 loading/management) ----------
    reset_all();
    const uint8_t pub[32] = {};
    auto pack = make_pack("trackers", 3, "BB:TAG1|tracker|generic tag\n# comment\n");
    CHECK(sentry_pack_load(pack.data(), pack.size()) == SPACK_REJECT_UNVERIFIED,
          "packs: no verifier bound = no load (never accept-on-trust)");
    sentry_packs_bind_verifier(verify_sum, pub);
    CHECK(sentry_pack_load(pack.data(), pack.size()) == SPACK_OK, "packs: signed pack loads");
    CHECK(sentry_pack_count() == 1, "packs: loaded pack counted");
    char label[32];
    CHECK(sentry_packs_match("BB:TAG1", label, sizeof(label)) == SPACK_TRACKER,
          "packs: fingerprint lookup hits");
    auto bad = make_pack("evil", 1, "BB:X|tracker|x\n");
    bad[25] ^= 0xFF;  // corrupt a body byte: signature no longer valid
    CHECK(sentry_pack_load(bad.data(), bad.size()) == SPACK_REJECT_UNVERIFIED,
          "packs: tampered pack rejected by verification");
    CHECK(sentry_pack_unload("trackers") && sentry_pack_count() == 0, "packs: unload works");

    // Pack hit drives a tracker alert through the layer.
    reset_all();
    sentry_packs_bind_verifier(verify_sum, pub);
    auto pack2 = make_pack("trackers", 3, "BB:TAG1|tracker|generic tag\n");
    CHECK(sentry_pack_load(pack2.data(), pack2.size()) == SPACK_OK, "packs: reload for layer");
    const uint32_t a4 = boot_and_settle();
    CHECK(slayer_observe(obs("BB:TAG1", BK_TRACKER), nullptr, a4 + 10) != 0,
          "packs: pack-classified tracker alerts via the layer");

    // ---------- M672 pairing detector ----------
    reset_all();
    pairing_observe("EE:PHONE", PAIR_REQUEST, 100);
    PairingAlert pa{};
    CHECK(pairing_poll_alert(pa) && !pa.repeat, "pairing: single attempt alerts (det 3)");
    pairing_observe("EE:PHONE", PAIR_CONNECT, 110);
    pairing_observe("EE:PHONE", PAIR_AUTH_FAIL, 120);
    pairing_observe("EE:PHONE", PAIR_REQUEST, 130);
    bool saw_repeat = false;
    while (pairing_poll_alert(pa)) saw_repeat = saw_repeat || pa.repeat;
    CHECK(saw_repeat, "pairing: repeats inside the window escalate");

    // Layer dispatch of pairing alerts via tick.
    reset_all();
    boot_and_settle();
    const std::size_t before = evidence_count();
    pairing_observe("EE:PHONE", PAIR_REQUEST, 9000);
    slayer_tick(9001);
    CHECK(evidence_count() == before + 1, "pairing: layer dispatches detector alerts");

    // ---------- probing (det 4) ----------
    reset_all();
    for (int i = 0; i < 4; ++i) probing_observe("EE:PROBE", 100 + i * 10);
    ProbingAlert pr{};
    CHECK(!probing_poll_alert(pr), "probing: below threshold stays quiet");
    probing_observe("EE:PROBE", 150);
    CHECK(probing_poll_alert(pr) && pr.knocks >= kProbingKnockCount,
          "probing: repeated knocks alert (det 4)");

    // ---------- M673 door triggers: adapter-gated gray-out ----------
    reset_all();
    char gray_label[32] = "";
    CHECK(!door_trigger_live(gray_label, sizeof(gray_label)) &&
              std::strcmp(gray_label, "needs a door sensor") == 0,
          "door: no sensor -> grayed with a general-words label");
    door_observe_trigger("front", 100);
    CHECK(door_trigger_ignored() == 1 && door_trigger_total() == 0,
          "door: trigger without hardware is impossible, counted honestly");
    door_sensor_set_present(true);
    CHECK(door_trigger_live(nullptr, 0), "door: sensor attached -> sub-feature live");
    door_observe_trigger("front", 200);
    char door_id[24];
    uint32_t door_s = 0;
    CHECK(door_poll_trigger(door_id, sizeof(door_id), door_s) &&
              std::strcmp(door_id, "front") == 0,
          "door: live trigger delivered (det 8)");

    // ---------- observation records: labels, tiers, honesty ----------
    reset_all();
    ObsRecord orec{};
    orec.now_s = 100;
    std::snprintf(orec.peer_id, sizeof(orec.peer_id), "FF:DEV1");
    orec.medium = EV_CH_BLE;
    orec.rssi = -55;
    orec.det_class = SDET_TRACKER;
    orec.score = 1;
    orec.outcome = OUT_UNLABELED;
    obsrec_emit(orec);
    CHECK(obsrec_ring_count() == 1, "obsrec: summary lands in the internal ring");
    CHECK(!obsrec_full_logging() && obsrec_dropped_full() == 1,
          "obsrec: cardless = full tier NOT logging, stated honestly");
    CHECK(obsrec_label("FF:DEV1", OUT_FALSE_ALARM), "obsrec: outcome label attaches");
    CHECK(obsrec_label_count(OUT_FALSE_ALARM) == 1, "obsrec: labels counted per outcome");
    ObsRecord got{};
    CHECK(obsrec_ring_at(0, got) && got.outcome == OUT_FALSE_ALARM,
          "obsrec: label persists on the record");
    // With card + sink bound, the full tier records.
    static std::vector<ObsRecord> sd;
    sd.clear();
    obsrec_bind_sink([](const ObsRecord &r) { sd.push_back(r); return true; });
    obsrec_set_card_present(true);
    CHECK(obsrec_full_logging(), "obsrec: card+sink = full tier logging");
    orec.has_coords = true; orec.lat = 28.5f; orec.lon = -81.3f;
    obsrec_emit(orec);
    CHECK(sd.size() == 1 && sd[0].has_coords, "obsrec: full record carries coords to SD tier");
    CHECK(obsrec_ring_at(obsrec_ring_count() - 1, got) && !got.has_coords,
          "obsrec: internal ring holds summaries only (coords stripped)");

    // ---------- near-miss sampling + daily cap ----------
    reset_all();
    ObsRecord nm{};
    nm.det_class = SDET_LINGERING;
    for (int i = 0; i < 8; ++i) {
        nm.now_s = 1000 + i;
        std::snprintf(nm.peer_id, sizeof(nm.peer_id), "FF:NM%d", i);
        obsrec_near_miss(nm);
    }
    CHECK(obsrec_near_miss_kept() == 2 && obsrec_near_miss_dropped() == 6,
          "obsrec: near-misses sampled deterministically 1-in-4");
    // Cap: 200 kept per day max (feed 1000 sampled-eligible records).
    reset_all();
    for (int i = 0; i < 1000; ++i) {
        nm.now_s = 5000 + i;
        std::snprintf(nm.peer_id, sizeof(nm.peer_id), "FF:C%d", i % 50);
        obsrec_near_miss(nm);
    }
    CHECK(obsrec_near_miss_kept() == 200, "obsrec: near-miss daily cap is 200");

    // ---------- unknown signatures -> pack pipeline ----------
    reset_all();
    ObsRecord un{};
    un.now_s = 700;
    std::snprintf(un.peer_id, sizeof(un.peer_id), "FF:MYSTERY");
    un.det_class = SDET_TRACKER;
    obsrec_unknown_sig(un);
    CHECK(obsrec_unknown_count() == 1, "obsrec: unknown signature captured, not dropped");
    ObsRecord uo{};
    CHECK(obsrec_unknown_at(0, uo) && uo.obs_class == OBS_CLASS_UNKNOWN &&
              uo.outcome == OUT_UNKNOWN_SIG,
          "obsrec: unknown class kept with its outcome marker");

    // ---------- linkage inferences carry confidence, never facts ----------
    reset_all();
    obsrec_link_inference("FF:DEV9", "seen-at-2-places", 70, 800);
    char inf[24];
    uint8_t conf = 0;
    CHECK(obsrec_link_for("FF:DEV9", inf, sizeof(inf), conf) && conf == 70 &&
              std::strcmp(inf, "seen-at-2-places") == 0,
          "obsrec: inference stored WITH its confidence");
    CHECK(obsrec_ring_at(0, got) && got.inference[0] == 0,
          "obsrec: inference detail never enters the summary ring");

    // ---------- credential-capture flows: no extra logging ----------
    reset_all();
    obsrec_set_credential_flow(true);
    obsrec_emit(orec);
    obsrec_near_miss(nm);
    obsrec_unknown_sig(un);
    CHECK(obsrec_ring_count() == 0 && obsrec_unknown_count() == 0 &&
              obsrec_suppressed_credential() == 3,
          "obsrec: credential flows record NOTHING (suppressed + counted)");
    obsrec_set_credential_flow(false);

    // Layer integration: an alert lands as an unlabeled record, and
    // an unnamed tracker lands in the unknown-signature capture.
    reset_all();
    const uint32_t a5 = boot_and_settle();
    slayer_observe(obs("FF:NEWTRACK", BK_TRACKER), nullptr, a5 + 10);
    CHECK(obsrec_unknown_count() == 1, "layer: unnamed tracker captured as unknown signature");
    watchlist_star("FF:STAR2");
    slayer_observe(obs("FF:STAR2", BK_BLE), nullptr, a5 + 20);
    bool saw_unlabeled = false;
    for (std::size_t i = 0; i < obsrec_ring_count(); ++i) {
        ObsRecord r{};
        if (obsrec_ring_at(i, r) && std::strcmp(r.peer_id, "FF:STAR2") == 0 &&
            r.outcome == OUT_UNLABELED && r.det_class == SDET_WATCHLIST) {
            saw_unlabeled = true;
        }
    }
    CHECK(saw_unlabeled, "layer: detections land as unlabeled observation records");

    // ---------- agent-run bench labels (locked addition) ----------
    reset_all();
    obsrec_label_agent_run("FF:BENCH1", SDET_EVIL_TWIN, OUT_AGENT_PASS, 41, "cp-twin-3", 1000);
    obsrec_label_agent_run("FF:BENCH1", SDET_JAM, OUT_AGENT_ASSERT_FAIL, 42, "cp-jam-1", 1001);
    obsrec_label_agent_run("FF:BENCH2", SDET_PAIRING, OUT_AGENT_CRASH, 43, "cp-pair-7", 1002);
    CHECK(obsrec_agent_label_count() == 3, "agent: run labels accepted and counted");
    AgentLabel al{};
    CHECK(obsrec_agent_label_at(0, al) && al.seq == 41 && al.agr_outcome == OUT_AGENT_PASS &&
              std::strcmp(al.checkpoint, "cp-twin-3") == 0,
          "agent: corpus keeps sequence + checkpoint references");
    CHECK(obsrec_label_count(OUT_AGENT_ASSERT_FAIL) == 1 &&
              obsrec_label_count(OUT_AGENT_CRASH) == 1,
          "agent: labels land in the SAME outcome slot (no format fork)");
    bool saw_src = false;
    for (std::size_t i = 0; i < obsrec_ring_count(); ++i) {
        ObsRecord r{};
        if (obsrec_ring_at(i, r) && r.label_source == LBL_AGENT_RUN) saw_src = true;
    }
    CHECK(saw_src, "agent: records carry the agent-run label source");
    // Deliberate labels are NOT subject to the near-miss cap: fill
    // the daily near-miss cap, then confirm agent labels still land.
    ObsRecord nmf{};
    nmf.det_class = SDET_LINGERING;
    for (int i = 0; i < 1000; ++i) {
        nmf.now_s = 5000 + i;
        std::snprintf(nmf.peer_id, sizeof(nmf.peer_id), "FF:F%d", i % 50);
        obsrec_near_miss(nmf);
    }
    CHECK(obsrec_near_miss_kept() == 200, "agent: near-miss cap reached for the test");
    obsrec_label_agent_run("FF:BENCH3", SDET_TRACKER, OUT_AGENT_FAIL, 99, "cp-trk-2", 9000);
    CHECK(obsrec_agent_label_count() == 4 && obsrec_label_count(OUT_AGENT_FAIL) == 1,
          "agent: deliberate labels bypass the ambient near-miss cap");
    obsrec_label_agent_run("FF:X", SDET_JAM, OUT_TRUE_ALERT, 100, "cp-bad", 9001);
    CHECK(obsrec_agent_label_count() == 4, "agent: non-agent outcome values rejected");

    // ---------- M21 noise-floor history (Tier 2) ----------
    reset_all();
    NoiseSample ns{};
    ns.channel = 6;
    ns.busy_pct = 20;
    for (int i = 0; i < 10; ++i) {
        ns.now_s = 3600 + i * 60;
        ns.noise_dbm = -95;
        noise_floor_observe(ns);
    }
    CHECK(noise_floor_normal_dbm(6) == -95, "noise: per-channel normal from history");
    CHECK(!noise_floor_full_logging() && noise_floor_dropped_full() == 10,
          "noise: cardless = full history NOT logging, stated honestly");
    NoiseHourSummary hs{};
    CHECK(noise_floor_hour_at(0, hs) && hs.samples == 10 && hs.mean_dbm == -95,
          "noise: internal tier keeps hourly summaries");
    ns.now_s = 7200;
    ns.noise_dbm = -70;  // floor jumps 25 dB: jam-pattern rise
    ns.busy_pct = 97;
    noise_floor_observe(ns);
    CHECK(noise_floor_latest_rise_db(6) >= kJamRiseDb,
          "noise: sudden floor rise measured against the channel's own normal");
    static std::vector<NoiseSample> nsd;
    nsd.clear();
    noise_floor_bind_sink([](const NoiseSample &s) { nsd.push_back(s); return true; });
    noise_floor_set_card_present(true);
    CHECK(noise_floor_full_logging(), "noise: card+sink = full history logging");
    noise_floor_observe(ns);
    CHECK(nsd.size() == 1, "noise: full-resolution sample reaches the SD tier");

    // ---------- sentry_summary format (Testing lane F-T1 regression) ----------
    // Pre-fix the format string had 6 conversions for 5 arguments (a
    // stale "Est. watching: %u h (2000 mAh, est.)" clause left over from
    // the removed battery-hours helper): sightings/watchlist values
    // shifted by one and the final %u read a nonexistent vararg (UB).
    // Battery/runtime estimates are DECIDED — NOT FEATURES (sentry.h),
    // so the clause stays out and every number must land in its slot.
    reset_all();
    sentry_observe("SS:1", "home", 100);
    sentry_observe("SS:2", "home", 101);
    sentry_observe("SS:3", "home", 102);
    watchlist_star("SS:STAR1");
    watchlist_star("SS:STAR2");
    {
        char sbuf[256];
        sentry_summary(sbuf, sizeof(sbuf));
        CHECK(std::strstr(sbuf, "Sightings logged: 3\n") != nullptr,
              "summary: sightings count in its own slot");
        CHECK(std::strstr(sbuf, "Watchlist: 2 starred") != nullptr,
              "summary: watchlist count in its own slot");
        CHECK(std::strstr(sbuf, "Est. watching") == nullptr &&
                  std::strstr(sbuf, "mAh") == nullptr,
              "summary: no battery-hours estimate (not a feature)");
    }

    // ---------- wipe hook ----------
    reset_all();
    boot_and_settle();
    slayer_observe(obs("AA:NEW9", BK_AP), "n9", 8000);
    CHECK(evidence_count() > 0, "wipe: evidence present before wipe");
    CHECK(slayer_wipe() > 0 && evidence_count() == 0, "wipe: clears stored records");

    std::printf("SENTRY LAYER TESTS: %d checks, %d failures\n", g_checks, g_fails);
    return g_fails ? 1 : 0;
}
