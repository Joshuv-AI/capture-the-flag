#include "features/blue/cellular_detect.h"

#include <cstdio>
#include <cstring>

namespace {

constexpr std::size_t kMaxTowers = 32;
constexpr uint32_t kImsiChainWindowS = 120;  // identity->(no auth)->drop chain window
constexpr int kSignalShiftDb = 10;           // baseline "changed character" threshold

struct Tower {
    bool used = false;
    uint16_t pci = 0;
    char plmn[8] = {};
    uint32_t tac = 0;
    uint32_t cell_id = 0;
    uint8_t band = 0;
    int8_t signal_db = 0;
    CellCheckStatus status[CELLCHK_COUNT];
};

Tower g_towers[kMaxTowers];
bool g_enabled[CELLCHK_COUNT];
bool g_init = false;

// Pair-lane chain state for the IMSI-Requested analyzer (per tower).
struct Chain {
    bool used = false;
    uint16_t pci = 0;
    char plmn[8] = {};
    bool connected = false;
    bool identity_seen = false;
    bool auth_done = false;
    uint32_t identity_s = 0;
    uint32_t last_nas_s = 0;
    bool nas_seen = false;
};
Chain g_chain;

void init_defaults() {
    if (g_init) return;
    g_init = true;
    for (int i = 0; i < CELLCHK_COUNT; ++i) g_enabled[i] = true;
    g_enabled[CELLCHK_NO_NAS] = false;         // experimental upstream, off
    g_enabled[CELLCHK_TEST_ANALYZER] = false;  // bench proof mode, off
}

Tower *find_tower(uint16_t pci, const char *plmn, bool create) {
    for (auto &t : g_towers)
        if (t.used && t.pci == pci && std::strncmp(t.plmn, plmn, sizeof(t.plmn)) == 0) return &t;
    if (!create) return nullptr;
    for (auto &t : g_towers) {
        if (t.used) continue;
        t = Tower{};
        t.used = true;
        t.pci = pci;
        std::snprintf(t.plmn, sizeof(t.plmn), "%s", plmn);
        for (int i = 0; i < CELLCHK_COUNT; ++i) t.status[i] = CELLSTAT_NO_DATA;
        return &t;
    }
    return nullptr;
}

std::size_t emit(CellAlert *out, std::size_t cap, std::size_t n, CellCheck chk,
                 CellCheckStatus st, uint16_t pci, const char *plmn, const char *evidence) {
    if (out && n < cap) {
        CellAlert &a = out[n];
        a.check = chk;
        a.status = st;
        a.pci = pci;
        std::snprintf(a.plmn, sizeof(a.plmn), "%s", plmn);
        std::snprintf(a.evidence, sizeof(a.evidence), "%s", evidence);
    }
    return n + 1;
}

}  // namespace

void cell_detect_reset() {
    for (auto &t : g_towers) t = Tower{};
    g_chain = Chain{};
    g_init = false;
    init_defaults();
}

void cell_detect_set_enabled(CellCheck check, bool enabled) {
    init_defaults();
    if (check < CELLCHK_COUNT) g_enabled[check] = enabled;
}

bool cell_detect_enabled(CellCheck check) {
    init_defaults();
    return check < CELLCHK_COUNT && g_enabled[check];
}

std::size_t cell_detect_observe(const CellObs &obs, CellAlert *out, std::size_t cap) {
    init_defaults();
    std::size_t n = 0;
    const bool is_new = !cell_detect_tower_known(obs.pci, obs.plmn, obs.tac, obs.cell_id);
    Tower *t = find_tower(obs.pci, obs.plmn, true);
    if (!t) return 0;

    // Tower baseline: first sighting is diagnostic; a known tower whose
    // band or signal character changed materially is a warning input.
    if (g_enabled[CELLCHK_TOWER_BASELINE]) {
        if (is_new) {
            t->status[CELLCHK_TOWER_BASELINE] = CELLSTAT_INFO;
            n = emit(out, cap, n, CELLCHK_TOWER_BASELINE, CELLSTAT_INFO, obs.pci, obs.plmn,
                     "new tower (PCI/PLMN/TAC/cell ID not in baseline)");
        } else if (t->band != 0 && (t->band != obs.band ||
                                   (obs.signal_db - t->signal_db > kSignalShiftDb ||
                                    t->signal_db - obs.signal_db > kSignalShiftDb))) {
            t->status[CELLCHK_TOWER_BASELINE] = CELLSTAT_FLAGGED;
            n = emit(out, cap, n, CELLCHK_TOWER_BASELINE, CELLSTAT_FLAGGED, obs.pci, obs.plmn,
                     "known tower changed band or signal character vs baseline");
        } else {
            t->status[CELLCHK_TOWER_BASELINE] = CELLSTAT_CLEAR;
        }
    }
    t->tac = obs.tac;
    t->cell_id = obs.cell_id;
    t->band = obs.band;
    t->signal_db = obs.signal_db;

    // Incomplete SIB: a legitimate SIB1 schedules at least ~2 further
    // SIBs; fake base stations often schedule only one extra.
    if (g_enabled[CELLCHK_INCOMPLETE_SIB]) {
        if (!obs.sib1_present) {
            t->status[CELLCHK_INCOMPLETE_SIB] = CELLSTAT_NO_DATA;  // weak cell, nothing decoded
        } else if (obs.sib_extra_scheduled < 2) {
            t->status[CELLCHK_INCOMPLETE_SIB] = CELLSTAT_FLAGGED;
            n = emit(out, cap, n, CELLCHK_INCOMPLETE_SIB, CELLSTAT_FLAGGED, obs.pci, obs.plmn,
                     "SIB1 schedules fewer than 2 additional SIBs");
        } else {
            t->status[CELLCHK_INCOMPLETE_SIB] = CELLSTAT_CLEAR;
        }
    }

    // SIB6/7 downgrade: only fed when the companion decoded SIB6/7.
    if (g_enabled[CELLCHK_SIB67_DOWNGRADE]) {
        if (!obs.sib67_decoded) {
            t->status[CELLCHK_SIB67_DOWNGRADE] = CELLSTAT_NO_DATA;
        } else if (obs.prio_2g > obs.prio_4g_peer) {
            t->status[CELLCHK_SIB67_DOWNGRADE] = CELLSTAT_FLAGGED;
            n = emit(out, cap, n, CELLCHK_SIB67_DOWNGRADE, CELLSTAT_FLAGGED, obs.pci, obs.plmn,
                     "SIB6/7 ranks 2G/3G reselection above 4G neighbours");
        } else {
            t->status[CELLCHK_SIB67_DOWNGRADE] = CELLSTAT_CLEAR;
        }
    }

    // Test Analyzer (bench proof, off by default): alert on every new
    // tower's SIB1 so an install can be proven end to end.
    if (g_enabled[CELLCHK_TEST_ANALYZER] && is_new && obs.sib1_present) {
        n = emit(out, cap, n, CELLCHK_TEST_ANALYZER, CELLSTAT_INFO, obs.pci, obs.plmn,
                 "test analyzer: new tower SIB1 seen (install proof only)");
    }
    return n;
}

CellCheckStatus cell_detect_status(CellCheck check, uint16_t pci, const char *plmn) {
    Tower *t = find_tower(pci, plmn, false);
    if (!t || check >= CELLCHK_COUNT) return CELLSTAT_NO_DATA;
    return t->status[check];
}

std::size_t cell_detect_tower_count() {
    std::size_t n = 0;
    for (const auto &t : g_towers)
        if (t.used) ++n;
    return n;
}

bool cell_detect_tower_known(uint16_t pci, const char *plmn, uint32_t tac, uint32_t cell_id) {
    for (const auto &t : g_towers)
        if (t.used && t.pci == pci && std::strncmp(t.plmn, plmn, sizeof(t.plmn)) == 0 &&
            t.tac == tac && t.cell_id == cell_id)
            return true;
    return false;
}

std::size_t cell_detect_pair_event(const PairEvent &ev, CellAlert *out, std::size_t cap) {
    init_defaults();
    std::size_t n = 0;
    Tower *t = find_tower(ev.pci, ev.plmn, true);
    if (!t) return 0;
    Chain &c = g_chain;
    if (!c.used || c.pci != ev.pci || std::strncmp(c.plmn, ev.plmn, sizeof(c.plmn)) != 0) {
        c = Chain{};
        c.used = true;
        c.pci = ev.pci;
        std::snprintf(c.plmn, sizeof(c.plmn), "%s", ev.plmn);
    }
    switch (ev.kind) {
        case PAIR_CONNECT:
            c.connected = true;
            c.identity_seen = false;
            c.auth_done = false;
            break;
        case PAIR_IDENTITY_REQ:
            // Chain-based, per Rayhunter: identity after authentication,
            // or with no connection at all, is suspicious on its own.
            if (g_enabled[CELLCHK_IMSI_REQUESTED]) {
                if (c.auth_done) {
                    t->status[CELLCHK_IMSI_REQUESTED] = CELLSTAT_FLAGGED;
                    n = emit(out, cap, n, CELLCHK_IMSI_REQUESTED, CELLSTAT_FLAGGED, ev.pci, ev.plmn,
                             "identity requested after authentication completed");
                } else if (!c.connected) {
                    t->status[CELLCHK_IMSI_REQUESTED] = CELLSTAT_FLAGGED;
                    n = emit(out, cap, n, CELLCHK_IMSI_REQUESTED, CELLSTAT_FLAGGED, ev.pci, ev.plmn,
                             "identity requested with no connection in progress");
                }
            }
            c.identity_seen = true;
            c.identity_s = ev.at_s;
            break;
        case PAIR_AUTH_DONE:
            c.auth_done = true;
            if (t->status[CELLCHK_IMSI_REQUESTED] == CELLSTAT_NO_DATA)
                t->status[CELLCHK_IMSI_REQUESTED] = CELLSTAT_CLEAR;
            break;
        case PAIR_DISCONNECT:
            // The full catcher chain: new tower -> identity request ->
            // NO authentication -> disconnect, inside the window.
            if (g_enabled[CELLCHK_IMSI_REQUESTED] && c.connected && c.identity_seen &&
                !c.auth_done && ev.at_s - c.identity_s <= kImsiChainWindowS) {
                t->status[CELLCHK_IMSI_REQUESTED] = CELLSTAT_FLAGGED;
                n = emit(out, cap, n, CELLCHK_IMSI_REQUESTED, CELLSTAT_FLAGGED, ev.pci, ev.plmn,
                         "connect -> identity request -> no authentication -> disconnect");
            }
            c.connected = false;
            c.identity_seen = false;
            break;
        case PAIR_REDIRECT_2G:
            if (g_enabled[CELLCHK_REDIRECT_DOWNGRADE]) {
                t->status[CELLCHK_REDIRECT_DOWNGRADE] = CELLSTAT_FLAGGED;
                n = emit(out, cap, n, CELLCHK_REDIRECT_DOWNGRADE, CELLSTAT_FLAGGED, ev.pci, ev.plmn,
                         "connection released with redirect to a 2G cell");
            }
            break;
        case PAIR_SEC_MODE_RRC:
            if (g_enabled[CELLCHK_NULL_CIPHER_RRC]) {
                if (ev.cipher == 0) {
                    t->status[CELLCHK_NULL_CIPHER_RRC] = CELLSTAT_FLAGGED;
                    n = emit(out, cap, n, CELLCHK_NULL_CIPHER_RRC, CELLSTAT_FLAGGED, ev.pci, ev.plmn,
                             "EEA0 null cipher proposed at the RRC layer");
                } else if (ev.cipher != 0xFF) {
                    t->status[CELLCHK_NULL_CIPHER_RRC] = CELLSTAT_CLEAR;
                }
            }
            break;
        case PAIR_SEC_MODE_NAS:
            if (g_enabled[CELLCHK_NULL_CIPHER_NAS]) {
                if (ev.cipher == 0) {
                    t->status[CELLCHK_NULL_CIPHER_NAS] = CELLSTAT_FLAGGED;
                    n = emit(out, cap, n, CELLCHK_NULL_CIPHER_NAS, CELLSTAT_FLAGGED, ev.pci, ev.plmn,
                             "EEA0 null cipher in NAS security mode command");
                } else if (ev.cipher != 0xFF) {
                    t->status[CELLCHK_NULL_CIPHER_NAS] = CELLSTAT_CLEAR;
                }
            }
            break;
        case PAIR_NAS_MESSAGE:
            c.nas_seen = true;
            c.last_nas_s = ev.at_s;
            break;
    }
    // No-NAS (experimental): >=5 min of pair traffic, zero NAS messages.
    if (g_enabled[CELLCHK_NO_NAS] && c.connected && !c.nas_seen &&
        ev.at_s > 0 && ev.at_s % 300 == 0) {
        t->status[CELLCHK_NO_NAS] = CELLSTAT_INFO;
        n = emit(out, cap, n, CELLCHK_NO_NAS, CELLSTAT_INFO, ev.pci, ev.plmn,
                 "5+ minutes of signalling with no NAS messages (SIM suspicion, experimental)");
    }
    return n;
}

void cell_detect_summary(char *buf, std::size_t n) {
    std::size_t towers = 0, flagged = 0;
    for (const auto &t : g_towers) {
        if (!t.used) continue;
        ++towers;
        for (int i = 0; i < CELLCHK_COUNT; ++i)
            if (t.status[i] == CELLSTAT_FLAGGED) { ++flagged; break; }
    }
    std::snprintf(buf, n, "M625: %u towers tracked, %u with a flagged check",
                  static_cast<unsigned>(towers), static_cast<unsigned>(flagged));
}
