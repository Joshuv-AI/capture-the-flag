// Part L logging fold-in producers. See partl_obs.h for scope rules.
#include "features/partl_obs.h"

#include <cstdio>
#include <cstring>
#include <new>

#include "features/tools/ctf_crypto.h"

namespace partl_obs {
namespace {

void copy_str(char *dst, std::size_t n, const char *src) {
    if (!dst || n == 0) return;
    std::snprintf(dst, n, "%s", src ? src : "");
}

void salted_hash_hex(const char *salt, const char *value, char out[65]) {
    char buf[160];
    std::snprintf(buf, sizeof(buf), "%s%s", salt, value ? value : "");
    uint8_t h[32];
    ctf::sha256(reinterpret_cast<const uint8_t *>(buf), std::strlen(buf), h);
    for (int i = 0; i < 32; i++) std::snprintf(out + i * 2, 3, "%02x", h[i]);
    out[64] = '\0';
}

}  // namespace

// ---------------- (1) M625 per-tower longitudinal log ----------------
namespace {
constexpr std::size_t kMaxTowers = 32;
TowerLogSeries g_towers[kMaxTowers];
std::size_t g_tower_count = 0;
}  // namespace

void tower_log_reset() {
    for (std::size_t i = 0; i < kMaxTowers; i++) g_towers[i] = TowerLogSeries{};
    g_tower_count = 0;
}

const TowerLogSeries *tower_log_observe(const CellObs &obs) {
    TowerLogSeries *t = nullptr;
    for (std::size_t i = 0; i < g_tower_count; i++)
        if (g_towers[i].cell_id == static_cast<long>(obs.cell_id)) {
            t = &g_towers[i];
            break;
        }
    if (!t) {
        if (g_tower_count >= kMaxTowers) return nullptr;  // full: stated, not silent-grow
        t = &g_towers[g_tower_count++];
        *t = TowerLogSeries{};
        t->cell_id = static_cast<long>(obs.cell_id);
        t->pci = obs.pci;
        t->first_s = obs.seen_s;
        t->best_signal = obs.signal_db;
    }
    t->sightings++;
    t->last_s = obs.seen_s;
    if (obs.signal_db > t->best_signal) t->best_signal = obs.signal_db;
    // Longitudinal change detection against this tower's own history.
    if (t->sib_seen) {
        if (obs.sib_extra_scheduled != t->last_sib_extra) t->sib_changes++;
        if (obs.tac != t->last_tac) t->tac_changes++;
    }
    t->sib_seen = true;
    t->last_sib_extra = obs.sib_extra_scheduled;
    t->last_tac = obs.tac;
    if (obs.sib67_decoded && obs.prio_2g > obs.prio_4g_peer) t->downgrade_events++;
    TowerSighting p;
    p.ts_s = obs.seen_s;
    p.rssi = obs.signal_db;
    if (t->count < 24) {
        t->points[t->count++] = p;
    } else {  // keep the latest 24 points, Lane 6 series capacity
        std::memmove(&t->points[0], &t->points[1], sizeof(TowerSighting) * 23);
        t->points[23] = p;
    }
    return t;
}

std::size_t tower_log_count() { return g_tower_count; }

const TowerLogSeries *tower_log_at(std::size_t i) {
    return i < g_tower_count ? &g_towers[i] : nullptr;
}

int32_t tower_signal_trend(const TowerLogSeries &t) {
    if (t.count == 0) return 0;
    return t.points[t.count - 1].rssi - t.points[0].rssi;
}

ctf::ObservationRecord obs_from_tower_point(const TowerLogSeries &t,
                                            const TowerSighting &p,
                                            const char *classification) {
    ctf::ObservationRecord r;
    r.ts = p.ts_s;
    r.corpus = ctf::ObsCorpus::kCellularTower;
    r.source_feature = "M625";
    char id[24];
    std::snprintf(id, sizeof(id), "%ld", t.cell_id);
    r.peer_id = id;
    r.has_rssi = true;
    r.rssi_dbm = static_cast<int16_t>(p.rssi);
    if (t.pci >= 0 && t.pci <= 65535) {
        r.has_channel = true;
        r.channel = static_cast<uint16_t>(t.pci);
    }
    r.classification = classification ? classification : "";
    return r;
}

// ---------------- (2) M632 probe corpus (scoped) ----------------
namespace {
constexpr std::size_t kMaxProbeEntries = 256;
// DRAM budget (integration link fix, Dec 24 2026): this corpus is
// SESSION-SCOPED by its own spec -- it exists only between
// probe_corpus_begin() and end/TTL-expiry -- yet it held 256 x 136 B =
// 34,816 B of static BSS permanently. The store is now allocated at
// begin and freed at wipe (end/expiry), which is exactly its stated
// lifecycle. If allocation fails, begin leaves the corpus unbegun:
// record/count/at honestly report an inactive corpus.
ProbeCorpusEntry *g_probe = nullptr;
std::size_t g_probe_count = 0;
bool g_probe_begun = false;
uint32_t g_probe_begin_s = 0;
uint32_t g_probe_ttl_s = 0;
std::size_t g_br_drained = 0;

void probe_wipe() {
    delete[] g_probe;
    g_probe = nullptr;
    g_probe_count = 0;
    g_probe_begun = false;
}
}  // namespace

void probe_corpus_begin(uint32_t now_s, uint32_t ttl_s) {
    probe_wipe();
    g_probe = new (std::nothrow) ProbeCorpusEntry[kMaxProbeEntries]();
    if (g_probe == nullptr) return;  // no store: session honestly not begun
    g_probe_begun = true;
    g_probe_begin_s = now_s;
    g_probe_ttl_s = ttl_s ? ttl_s : kProbeCorpusDefaultTtlS;
    g_br_drained = br_log_count();
}

void probe_corpus_end() { probe_wipe(); }

bool probe_corpus_active(uint32_t now_s) {
    if (!g_probe_begun) return false;
    if (now_s < g_probe_begin_s || now_s - g_probe_begin_s > g_probe_ttl_s) {
        probe_wipe();  // auto-expire: the corpus dies with the session
        return false;
    }
    return true;
}

bool probe_corpus_record(const BrLogEntry &e, uint32_t now_s) {
    if (!probe_corpus_active(now_s)) return false;
    if (g_probe_count >= kMaxProbeEntries) return false;  // capped, stated by count
    ProbeCorpusEntry &out = g_probe[g_probe_count++];
    salted_hash_hex("ctf-probe-mac-v1:", e.mac, out.station_hash);
    salted_hash_hex("ctf-probe-ssid-v1:", e.ssid, out.ssid_hash);
    out.decision = static_cast<uint8_t>(e.decision);
    out.ts_s = e.at_s;
    return true;
}

std::size_t probe_corpus_count(uint32_t now_s) {
    return probe_corpus_active(now_s) ? g_probe_count : 0;
}

const ProbeCorpusEntry *probe_corpus_at(std::size_t i) {
    return (g_probe != nullptr && i < g_probe_count) ? &g_probe[i] : nullptr;
}

std::size_t probe_corpus_drain_br_log(uint32_t now_s) {
    if (!probe_corpus_active(now_s)) return 0;
    std::size_t drained = 0;
    while (g_br_drained < br_log_count()) {
        const BrLogEntry *e = br_log_at(g_br_drained++);
        if (e && probe_corpus_record(*e, now_s)) drained++;
    }
    return drained;
}

// ---------------- (3) Wardriving corpus producer ----------------
namespace {
constexpr std::size_t kMaxEmitters = 512;
WardriveEntry g_wardrive[kMaxEmitters];
std::size_t g_wardrive_count = 0;
}  // namespace

void wardrive_reset() {
    for (std::size_t i = 0; i < kMaxEmitters; i++) g_wardrive[i] = WardriveEntry{};
    g_wardrive_count = 0;
}

bool wardrive_observe(const ReconRecord &rec, bool has_pos, double lat, double lon) {
    for (std::size_t i = 0; i < g_wardrive_count; i++) {
        WardriveEntry &e = g_wardrive[i];
        if (e.band != static_cast<uint8_t>(rec.band) ||
            std::strcmp(e.bssid, rec.bssid) != 0)
            continue;
        e.sightings++;
        e.last_seen_s = rec.last_seen_s;
        if (rec.rssi > e.best_rssi) {
            e.best_rssi = rec.rssi;
            e.channel = rec.channel;
            if (rec.ssid[0]) copy_str(e.ssid, sizeof(e.ssid), rec.ssid);
            // Position follows BEST RSSI, and only from a real fix.
            e.has_position = has_pos;
            if (has_pos) {
                e.lat = lat;
                e.lon = lon;
            }
        }
        return false;
    }
    if (g_wardrive_count >= kMaxEmitters) return false;  // full: no fake dedup
    WardriveEntry &e = g_wardrive[g_wardrive_count++];
    e = WardriveEntry{};
    copy_str(e.bssid, sizeof(e.bssid), rec.bssid);
    copy_str(e.ssid, sizeof(e.ssid), rec.ssid);
    e.band = static_cast<uint8_t>(rec.band);
    e.channel = rec.channel;
    e.best_rssi = rec.rssi;
    e.has_position = has_pos;
    if (has_pos) {
        e.lat = lat;
        e.lon = lon;
    }
    e.first_seen_s = rec.first_seen_s;
    e.last_seen_s = rec.last_seen_s;
    e.sightings = 1;
    return true;
}

std::size_t wardrive_count() { return g_wardrive_count; }

const WardriveEntry *wardrive_at(std::size_t i) {
    return i < g_wardrive_count ? &g_wardrive[i] : nullptr;
}

std::size_t wardrive_prune(uint32_t now_s) {
    std::size_t dropped = 0, w = 0;
    for (std::size_t i = 0; i < g_wardrive_count; i++) {
        if (now_s >= g_wardrive[i].last_seen_s &&
            now_s - g_wardrive[i].last_seen_s > kWardriveRetentionS) {
            dropped++;
            continue;
        }
        if (w != i) g_wardrive[w] = g_wardrive[i];
        w++;
    }
    g_wardrive_count = w;
    return dropped;
}

ctf::ObservationRecord obs_from_wardrive(const WardriveEntry &e) {
    ctf::ObservationRecord r;
    r.ts = e.last_seen_s;
    r.corpus = ctf::ObsCorpus::kWardrive;
    r.source_feature = "M630";
    r.peer_id = e.bssid;
    r.has_rssi = true;
    r.rssi_dbm = e.best_rssi;
    r.has_channel = true;
    r.channel = e.channel;
    r.classification = "wifi_ap";
    if (e.has_position) {
        r.has_position = true;
        r.lat = e.lat;
        r.lon = e.lon;
    }
    return r;
}

}  // namespace partl_obs
