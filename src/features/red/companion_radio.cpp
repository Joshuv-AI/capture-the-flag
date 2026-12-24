#include "features/red/companion_radio.h"

#include <cstdio>
#include <cstring>

namespace {
RadioCaps g_caps[3];
BandPlan g_plan[BAND_COUNT];
char g_domain[8] = "US";
bool g_visited[BAND_COUNT][256] = {};
RadioRole g_role[3] = {ROLE_IDLE, ROLE_IDLE, ROLE_IDLE};
bool g_backend_down[3] = {};
uint8_t g_lock_ch[3] = {0, 0, 0};
uint8_t g_ap_channel = 0;

constexpr std::size_t kMaxRecon = 64;
ReconRecord g_recon[kMaxRecon];
std::size_t g_recon_n = 0;
constexpr std::size_t kMaxEvents = 32;
RadioEvent g_events[kMaxEvents];
std::size_t g_event_n = 0;

// Channel sets per band (US-domain defaults; the domain is a setting,
// and 6 GHz sets shrink in domains that do not allow the full band).
const uint8_t kCh24[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
const uint8_t kCh5[] = {36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124,
                        128, 132, 136, 140, 144, 149, 153, 157, 161, 165};
const uint8_t kCh6[] = {1, 5, 9, 13, 17, 21, 25, 29, 33, 37, 41, 45, 49, 53, 57, 61,
                        65, 69, 73, 77, 81, 85, 89, 93};  // PSC set

const uint8_t *band_channels(WifiBand b, std::size_t &n) {
    switch (b) {
        case BAND_24: n = sizeof(kCh24); return kCh24;
        case BAND_5: n = sizeof(kCh5); return kCh5;
        default: n = sizeof(kCh6); return kCh6;
    }
}
}  // namespace

void radio_set_caps(uint8_t backend, const RadioCaps &caps) {
    if (backend < 3) g_caps[backend] = caps;
}

bool radio_band_available(WifiBand band) {
    for (const auto &c : g_caps)
        if (c.fitted && !g_backend_down[&c - &g_caps[0]] && c.band[band]) return true;
    return false;
}

bool radio_band_gated(WifiBand band) {
    return g_plan[band].enabled && !radio_band_available(band);
}

bool radio_channel_is_dfs(uint8_t channel) {
    return channel >= 52 && channel <= 144;  // 5 GHz DFS range
}

void radio_plan_set(WifiBand band, const BandPlan &plan) { g_plan[band] = plan; }
void radio_plan_set_domain(const char *domain) {
    if (domain) std::snprintf(g_domain, sizeof(g_domain), "%s", domain);
}
const char *radio_plan_domain() { return g_domain; }

std::size_t radio_schedule(ChannelVisit *out, std::size_t cap) {
    std::size_t n = 0;
    // Round-robin merge of the per-band plans into one visit order.
    std::size_t idx[BAND_COUNT] = {};
    bool progress = true;
    while (progress && n < cap) {
        progress = false;
        for (int b = 0; b < BAND_COUNT; ++b) {
            if (!g_plan[b].enabled || !radio_band_available(static_cast<WifiBand>(b))) continue;
            std::size_t cnt = 0;
            const uint8_t *chs = band_channels(static_cast<WifiBand>(b), cnt);
            if (idx[b] >= cnt) continue;
            progress = true;
            const uint8_t ch = chs[idx[b]++];
            out[n++] = ChannelVisit{static_cast<WifiBand>(b), ch,
                                    b == BAND_5 && radio_channel_is_dfs(ch)};
            if (n >= cap) break;
        }
    }
    return n;
}

void radio_coverage_reset() { std::memset(g_visited, 0, sizeof(g_visited)); }
void radio_coverage_mark(WifiBand band, uint8_t channel) { g_visited[band][channel] = true; }
bool radio_coverage_visited(WifiBand band, uint8_t channel) { return g_visited[band][channel]; }

void radio_coverage_summary(char *buf, std::size_t n) {
    char *p = buf;
    std::size_t left = n;
    for (int b = 0; b < BAND_COUNT && left > 1; ++b) {
        if (!g_plan[b].enabled) continue;
        std::size_t cnt = 0, vis = 0;
        band_channels(static_cast<WifiBand>(b), cnt);
        for (int ch = 0; ch < 256; ++ch)
            if (g_visited[b][ch]) ++vis;
        const int w = std::snprintf(p, left, "%s%u GHz: %u/%u channels visited",
                                    p == buf ? "" : "; ", b == 0 ? 2u : (b == 1 ? 5u : 6u),
                                    static_cast<unsigned>(vis), static_cast<unsigned>(cnt));
        if (w < 0) break;
        p += w < static_cast<int>(left) ? w : static_cast<int>(left) - 1;
        left = static_cast<std::size_t>(buf + n - p);
    }
    if (p == buf) std::snprintf(buf, n, "no bands selected");
}

// --- Recon merge ---
void recon_reset() { g_recon_n = 0; }

bool recon_merge(const ReconRecord &rec) {
    for (std::size_t i = 0; i < g_recon_n; ++i) {
        if (std::strncmp(g_recon[i].bssid, rec.bssid, sizeof(rec.bssid)) == 0) {
            ReconRecord &r = g_recon[i];
            r.last_seen_s = rec.last_seen_s;
            r.rssi = rec.rssi;
            r.clients = rec.clients;
            r.channel = rec.channel;
            r.width_mhz = rec.width_mhz;
            return false;
        }
    }
    if (g_recon_n >= kMaxRecon) return false;
    g_recon[g_recon_n++] = rec;
    return true;
}

const ReconRecord *recon_at(std::size_t i) { return i < g_recon_n ? &g_recon[i] : nullptr; }
std::size_t recon_count() { return g_recon_n; }

void recon_band_counts(std::size_t per_band[BAND_COUNT]) {
    for (int b = 0; b < BAND_COUNT; ++b) per_band[b] = 0;
    for (std::size_t i = 0; i < g_recon_n; ++i) ++per_band[g_recon[i].band];
}

// --- CR-2 roles / coordinator ---
void radio_roles_reset() {
    for (int i = 0; i < 3; ++i) {
        g_role[i] = ROLE_IDLE;
        g_backend_down[i] = false;
        g_lock_ch[i] = 0;
    }
    g_ap_channel = 0;
    g_event_n = 0;
}

bool radio_assign_role(uint8_t backend, RadioRole role) {
    if (backend >= 3 || !g_caps[backend].fitted || g_backend_down[backend]) return false;
    g_role[backend] = role;
    return true;
}

RadioRole radio_role(uint8_t backend) { return backend < 3 ? g_role[backend] : ROLE_IDLE; }

bool radio_dual_active() {
    bool recon = false, ap = false;
    for (int i = 0; i < 3; ++i) {
        if (g_backend_down[i]) continue;
        if (g_role[i] == ROLE_RECON) recon = true;
        if (g_role[i] == ROLE_AP || g_role[i] == ROLE_UPLINK) ap = true;
    }
    return recon && ap;
}

bool radio_degraded() {
    // Degraded = an AP/recon pair was split across two radios and one
    // is now down, so the survivor must time-slice. Labelled, always.
    bool any_down_with_role = false;
    for (int i = 0; i < 3; ++i)
        if (g_backend_down[i] && g_role[i] != ROLE_IDLE) any_down_with_role = true;
    return any_down_with_role;
}

void radio_backend_lost(uint8_t backend) {
    if (backend < 3) g_backend_down[backend] = true;
}
void radio_backend_back(uint8_t backend) {
    if (backend < 3) g_backend_down[backend] = false;
}

void radio_set_ap_channel(uint8_t channel) { g_ap_channel = channel; }

bool radio_channel_costly(uint8_t channel) {
    if (g_ap_channel == 0) return false;
    const int d = channel > g_ap_channel ? channel - g_ap_channel : g_ap_channel - channel;
    return d <= 1;
}

bool radio_lock_target(uint8_t backend, uint8_t channel) {
    if (backend >= 3) return false;
    bool merged = false;
    for (int i = 0; i < 3; ++i)
        if (i != backend && g_lock_ch[i] == channel && channel != 0) merged = true;
    g_lock_ch[backend] = channel;
    return merged;
}

void radio_unlock_target(uint8_t backend) {
    if (backend < 3) g_lock_ch[backend] = 0;
}

void radio_event_push(const RadioEvent &ev) {
    // Keep the timeline timestamp-ordered (insertion sort on arrival;
    // backends stamp against the one session clock at the link layer).
    std::size_t pos = g_event_n;
    if (pos >= kMaxEvents) pos = kMaxEvents - 1;
    while (pos > 0 && g_events[pos - 1].at_s > ev.at_s) {
        if (pos < kMaxEvents) g_events[pos] = g_events[pos - 1];
        --pos;
    }
    g_events[pos] = ev;
    if (g_event_n < kMaxEvents) ++g_event_n;
}

const RadioEvent *radio_event_at(std::size_t i) { return i < g_event_n ? &g_events[i] : nullptr; }
std::size_t radio_event_count() { return g_event_n; }

void radio_summary(char *buf, std::size_t n) {
    std::snprintf(buf, n, "M630/M631: %u APs merged, dual-radio %s, degraded %s",
                  static_cast<unsigned>(g_recon_n), radio_dual_active() ? "active" : "off",
                  radio_degraded() ? "YES (single-radio time-slicing)" : "no");
}
