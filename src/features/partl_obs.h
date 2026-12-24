#pragma once

#include <cstddef>
#include <cstdint>

#include "features/blue/cellular_detect.h"
#include "features/platform/observation_record.h"
#include "features/red/beacon_response.h"
#include "features/red/companion_radio.h"

// Part L logging fold-in producers (adopted in full, Joshua Dec 24
// 2026 4:36 AM ET; coordination record in BUILD-LOG-2026-12-24.md).
// All three producers write Lane 1B's structured observation record
// (src/features/platform/observation_record.h, lane/observation-record
// @ 2fbbb24) — the same bridge pattern as Lane 6R's obs_adapter. Full
// records are SD-tier via ctf::ObservationStore; cardless = not
// logging for that tier, reported by the store, never hidden here.

namespace partl_obs {

// ------------------------------------------------------------------
// (1) M625 per-tower longitudinal log — DETECTION side. The series
// shape mirrors Lane 6's upgrades::TowerSeries field-for-field
// (cell_id / pci / points[24] of {ts_s, rssi} / first_s / last_s /
// best_signal) so Lane 6's M442 scanner side and this side consume
// ONE shape; Lane 6R's obs_adapter (kCellularTower, peer = cell_id,
// channel = PCI) is the reference conversion, matched below.
// ------------------------------------------------------------------
struct TowerSighting {
    uint32_t ts_s = 0;
    int32_t rssi = 0;
};
struct TowerLogSeries {
    long cell_id = 0;
    int pci = -1;
    TowerSighting points[24] = {};
    std::size_t count = 0;
    uint32_t first_s = 0;
    uint32_t last_s = 0;
    int32_t best_signal = 0;
    // Detection-side longitudinal state (what a single scan cannot
    // supply): SIB-schedule / TAC changes between sightings and
    // SIB6/7 downgrade-posture sightings for THIS tower.
    uint32_t sightings = 0;
    uint32_t sib_changes = 0;
    uint32_t tac_changes = 0;
    uint32_t downgrade_events = 0;
    uint32_t last_tac = 0;
    uint8_t last_sib_extra = 0;
    bool sib_seen = false;
};

void tower_log_reset();
// Feed one scanner-lane cell observation; find-or-create its series.
const TowerLogSeries *tower_log_observe(const CellObs &obs);
std::size_t tower_log_count();
const TowerLogSeries *tower_log_at(std::size_t i);
int32_t tower_signal_trend(const TowerLogSeries &t);  // last - first, dB
// One series point -> kCellularTower observation record (peer =
// cell_id decimal, channel = PCI, RSSI typed — same as Lane 6R).
ctf::ObservationRecord obs_from_tower_point(const TowerLogSeries &t,
                                            const TowerSighting &p,
                                            const char *classification);

// ------------------------------------------------------------------
// (2) M632 PROBE CORPUS — exactly as scoped in the adopted analysis,
// no more: SESSION-SCOPED (exists only between begin/end and dies
// with the session TTL), HASHED (station MAC and SSID stored only as
// salted SHA-256 hex; raw values are never retained), AUTO-EXPIRING
// (any access past begin+ttl wipes the corpus). NO other extra
// logging exists on M632/M633 credential flows — this corpus is the
// sole addition, and M633 has none.
// ------------------------------------------------------------------
struct ProbeCorpusEntry {
    char station_hash[65] = {};  // sha256 hex of salted station MAC
    char ssid_hash[65] = {};     // sha256 hex of salted probed SSID
    uint8_t decision = 0;        // BrDecision
    uint32_t ts_s = 0;
};
constexpr uint32_t kProbeCorpusDefaultTtlS = 3600;  // 1 h session cap

void probe_corpus_begin(uint32_t now_s, uint32_t ttl_s);
void probe_corpus_end();
bool probe_corpus_active(uint32_t now_s);  // false (and wiped) past TTL
// Hash-at-ingest: the raw MAC/SSID in `e` are hashed and dropped.
bool probe_corpus_record(const BrLogEntry &e, uint32_t now_s);
std::size_t probe_corpus_count(uint32_t now_s);
const ProbeCorpusEntry *probe_corpus_at(std::size_t i);
// Drain M632's own response log (new entries since last drain) into
// the corpus. Returns entries drained.
std::size_t probe_corpus_drain_br_log(uint32_t now_s);

// ------------------------------------------------------------------
// (3) Wardriving corpus producer (Part L surface: M630 tri-band
// recon sightings). One DEDUPLICATED record per unique emitter
// (BSSID + band): repeat sightings update count/last-seen, and the
// stored position is the position at BEST RSSI (replaced only by a
// stronger sighting that carries a position). Retention is
// days-to-weeks: kWardriveRetentionS mirrors Lane 1B's
// kRetentionWardrive (21 days), enforced by wardrive_prune().
// ------------------------------------------------------------------
constexpr uint32_t kWardriveRetentionS = 21 * 86400;
struct WardriveEntry {
    char bssid[18] = {};
    char ssid[33] = {};
    uint8_t band = 0;  // WifiBand
    uint8_t channel = 0;
    int8_t best_rssi = 0;
    bool has_position = false;  // position AT best RSSI only
    double lat = 0, lon = 0;
    uint32_t first_seen_s = 0;
    uint32_t last_seen_s = 0;
    uint32_t sightings = 0;
};

void wardrive_reset();
// True when this sighting created a new emitter record.
bool wardrive_observe(const ReconRecord &rec, bool has_pos, double lat,
                      double lon);
std::size_t wardrive_count();
const WardriveEntry *wardrive_at(std::size_t i);
std::size_t wardrive_prune(uint32_t now_s);  // drops aged-out, returns count
// One corpus entry -> kWardrive observation record (position carried
// only when the entry actually has one — never fabricated).
ctf::ObservationRecord obs_from_wardrive(const WardriveEntry &e);

}  // namespace partl_obs
