// Host sim-exercise for the Part L logging fold-in producers
// (partl_obs): M625 tower longitudinal log, M632 scoped probe corpus,
// M630 wardriving corpus producer — all writing Lane 1B's structured
// observation record. Lane 1B's header/impl are NOT vendored into this
// branch; the runner overlays lane/observation-record's exact files
// (same pattern as Lane 6R's obs_adapter tests).
#include <cstdio>
#include <cstring>

#include "features/partl_obs.h"
#include "features/tools/tools_storage.h"

static int fails = 0, checks = 0;
#define CK(x) do { checks++; if (!(x)) { fails++; std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x); } } while (0)

static CellObs cell(uint32_t id, uint16_t pci, int8_t sig, uint32_t at) {
    CellObs o;
    o.cell_id = id;
    o.pci = pci;
    std::snprintf(o.plmn, sizeof(o.plmn), "310260");
    o.tac = 100;
    o.signal_db = sig;
    o.sib1_present = true;
    o.sib_extra_scheduled = 2;
    o.seen_s = at;
    return o;
}

int main() {
    using namespace partl_obs;

    // ---------- (1) M625 tower longitudinal log ----------
    tower_log_reset();
    CK(tower_log_count() == 0);
    const TowerLogSeries *t = tower_log_observe(cell(4242, 137, -80, 1000));
    CK(t && t->count == 1 && t->sightings == 1 && t->best_signal == -80);
    t = tower_log_observe(cell(4242, 137, -70, 1060));
    CK(tower_log_count() == 1);  // same tower: series, not a new row
    CK(t && t->count == 2 && t->best_signal == -70);
    CK(tower_signal_trend(*t) == 10);
    {  // SIB schedule change + TAC change are longitudinal facts now
        CellObs o = cell(4242, 137, -75, 1120);
        o.sib_extra_scheduled = 3;
        o.tac = 101;
        t = tower_log_observe(o);
        CK(t && t->sib_changes == 1 && t->tac_changes == 1);
    }
    {  // SIB6/7 downgrade posture sighting counted for this tower
        CellObs o = cell(4242, 137, -75, 1180);
        o.sib_extra_scheduled = 3;
        o.tac = 101;
        o.sib67_decoded = true;
        o.prio_2g = 7;
        o.prio_4g_peer = 3;
        t = tower_log_observe(o);
        CK(t && t->downgrade_events == 1);
    }
    tower_log_observe(cell(9999, 55, -90, 1200));
    CK(tower_log_count() == 2);  // distinct cell_id = distinct series
    {  // -> kCellularTower record, Lane 6R-compatible shape
        const TowerLogSeries *s = tower_log_at(0);
        auto r = obs_from_tower_point(*s, s->points[1], "tower_sighting");
        CK(r.corpus == ctf::ObsCorpus::kCellularTower);
        CK(r.source_feature == "M625");
        CK(r.peer_id == "4242" && r.has_channel && r.channel == 137);
        CK(r.has_rssi && r.rssi_dbm == -70 && r.ts == 1060);
        CK(ctf::observation_series_id(r) == "cellular_tower:4242");
    }
    CK(ctf::retention_policy_for(ctf::ObsCorpus::kCellularTower).max_age_sec ==
       28 * ctf::kDaySec);

    // ---------- (2) M632 probe corpus: session/hashed/expiring ----------
    br_reset();
    probe_corpus_end();
    CK(!probe_corpus_active(2000));
    BrLogEntry e;
    e.at_s = 2000;
    std::snprintf(e.mac, sizeof(e.mac), "AA:BB:CC:DD:EE:FF");
    std::snprintf(e.ssid, sizeof(e.ssid), "HomeWiFi");
    e.decision = BR_ANSWER;
    CK(!probe_corpus_record(e, 2000));  // no session = nothing stored
    probe_corpus_begin(2000, 600);
    CK(probe_corpus_active(2000));
    CK(probe_corpus_record(e, 2000));
    CK(probe_corpus_count(2000) == 1);
    const ProbeCorpusEntry *pe = probe_corpus_at(0);
    CK(pe && std::strlen(pe->station_hash) == 64 && std::strlen(pe->ssid_hash) == 64);
    // Hashed means hashed: neither raw value appears anywhere in the entry.
    CK(std::strstr(pe->station_hash, "AA:BB") == nullptr);
    CK(std::strcmp(pe->ssid_hash, "HomeWiFi") != 0);
    CK(pe->decision == BR_ANSWER && pe->ts_s == 2000);
    // Deterministic salt: same input hashes identically (re-linkable
    // within the session), different SSID hashes differently.
    BrLogEntry e2 = e;
    std::snprintf(e2.ssid, sizeof(e2.ssid), "CoffeeShop");
    CK(probe_corpus_record(e2, 2010));
    CK(std::strcmp(probe_corpus_at(1)->station_hash, pe->station_hash) == 0);
    CK(std::strcmp(probe_corpus_at(1)->ssid_hash, pe->ssid_hash) != 0);
    // Drain path: M632's own response log feeds the same corpus.
    br_reset();
    probe_corpus_begin(3000, 600);
    br_probe("11:22:33:44:55:66", "TargetNet", 7, 9, 3001);
    CK(probe_corpus_drain_br_log(3002) >= 1);
    CK(probe_corpus_count(3002) >= 1);
    // Auto-expiry: past begin+TTL the corpus is GONE, not just closed.
    CK(!probe_corpus_active(3000 + 601));
    CK(probe_corpus_count(3000 + 601) == 0);
    CK(probe_corpus_at(0) == nullptr);

    // ---------- (3) Wardriving corpus producer ----------
    wardrive_reset();
    CK(kWardriveRetentionS ==
       ctf::retention_policy_for(ctf::ObsCorpus::kWardrive).max_age_sec);
    ReconRecord rr;
    std::snprintf(rr.bssid, sizeof(rr.bssid), "DE:AD:BE:EF:00:01");
    std::snprintf(rr.ssid, sizeof(rr.ssid), "ShopAP");
    rr.band = BAND_24;
    rr.channel = 6;
    rr.rssi = -82;
    rr.first_seen_s = rr.last_seen_s = 5000;
    CK(wardrive_observe(rr, true, 28.1, -81.2));  // new emitter
    CK(wardrive_count() == 1);
    rr.rssi = -60;
    rr.last_seen_s = 5060;
    CK(!wardrive_observe(rr, true, 28.5, -81.6));  // dedup: same emitter
    CK(wardrive_count() == 1);
    const WardriveEntry *w = wardrive_at(0);
    CK(w && w->sightings == 2 && w->best_rssi == -60);
    CK(w->has_position && w->lat == 28.5 && w->lon == -81.6);  // pos at BEST rssi
    rr.rssi = -75;  // weaker sighting must NOT move the stored position
    rr.last_seen_s = 5120;
    wardrive_observe(rr, true, 29.0, -82.0);
    w = wardrive_at(0);
    CK(w && w->best_rssi == -60 && w->lat == 28.5);
    {  // same BSSID on another band is a different emitter record
        ReconRecord r5 = rr;
        r5.band = BAND_5;
        r5.channel = 36;
        CK(wardrive_observe(r5, false, 0, 0));
        CK(wardrive_count() == 2);
        const WardriveEntry *w5 = wardrive_at(1);
        CK(w5 && !w5->has_position);  // no fix = no position, never fabricated
        auto ro = obs_from_wardrive(*w5);
        CK(ro.corpus == ctf::ObsCorpus::kWardrive && !ro.has_position);
    }
    {  // -> kWardrive record carries best-RSSI position when present
        auto ro = obs_from_wardrive(*wardrive_at(0));
        CK(ro.source_feature == "M630" && ro.peer_id == "DE:AD:BE:EF:00:01");
        CK(ro.has_rssi && ro.rssi_dbm == -60 && ro.has_channel && ro.channel == 6);
        CK(ro.has_position && ro.lat == 28.5 && ro.lon == -81.6);
    }
    // Retention: days-to-weeks, enforced by prune.
    CK(wardrive_prune(5120 + kWardriveRetentionS + 1) == 2);
    CK(wardrive_count() == 0);

    // ---------- End-to-end: producers -> Lane 1B ObservationStore ----------
    {
        ctf::Storage &mem = ctf::tools_storage();
        ctf::ObservationStore store(mem);
        const TowerLogSeries *s = tower_log_at(0);  // (tower log still populated)
        tower_log_reset();
        const TowerLogSeries *s2 = tower_log_observe(cell(777, 200, -66, 9000));
        auto rt = obs_from_tower_point(*s2, s2->points[0], "tower_sighting");
        auto wr = store.append(rt);
        CK(wr.summary_recorded);  // summary always lands in the internal ring
        (void)s;
        if (wr.recorded) {  // SD tier present in host memory storage
            CK(store.records().size() == 1);
            CK(store.series(ctf::observation_series_id(rt)).size() == 1);
        } else {  // cardless honesty: full tier says so, out loud
            CK(!wr.honesty_note.empty());
        }
    }

    std::printf("partl_obs: %d checks, %d fails\n", checks, fails);
    return fails ? 1 : 0;
}
