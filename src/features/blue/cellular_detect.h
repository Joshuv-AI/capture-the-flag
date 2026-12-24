#pragma once

#include <cstddef>
#include <cstdint>

// M625 — Cellular anomaly detection (IMSI-catcher detector), Blue pair
// of M442 (NoModem receive-only cellular scan). Detection MODEL adopted
// from Rayhunter (EFForg, GPL-3.0) at spec level only: heuristic
// definitions, thresholds, severity / false-positive discipline and the
// analyzer-per-check structure come from Rayhunter's published
// doc/heuristics.md as recorded in docs/ADOPTION-BRIEFS-2026-12-24.md.
// No Rayhunter code is copied; this engine is CTF-original.
//
// Two vantage points, kept honest per brief:
//  - scanner lane (broadcast-only, no SIM, no attach): Incomplete-SIB,
//    SIB6/7 downgrade (only when the companion decodes SIB6/7), and
//    tower-baseline checks run on NoModem cell records.
//  - rayhunter-pair lane (attached device signalling, ingested from a
//    paired Rayhunter install's output): IMSI-Requested chain,
//    Connection-Release/Redirect downgrade, Null Cipher at RRC and at
//    NAS. Checks a lane cannot feed report NO_DATA — never CLEAR.

enum CellSource : uint8_t { CELL_SRC_SCANNER = 0, CELL_SRC_PAIR = 1 };

// One observed cell, mirroring the NoModem cell_scan JSON contract
// (mhz, band, pci, duplex, signal_db, snr_db, plmn, tac, cell_id,
// barred) plus the SIB observables the brief names.
struct CellObs {
    uint16_t freq_mhz_x10 = 0;
    uint8_t band = 0;
    uint16_t pci = 0;
    char plmn[8] = {};
    uint32_t tac = 0;
    uint32_t cell_id = 0;
    bool barred = false;
    int8_t signal_db = 0;
    int8_t snr_db = 0;
    bool sib1_present = false;
    uint8_t sib_extra_scheduled = 0;  // SIBs beyond SIB1 that SIB1 schedules
    // SIB6/7 reselection priorities; only meaningful when sib67_decoded.
    bool sib67_decoded = false;
    uint8_t prio_2g = 0;      // SIB6/7-advertised 2G/3G reselection priority
    uint8_t prio_4g_peer = 0; // highest 4G-neighbour priority in the same SIBs
    uint32_t seen_s = 0;
};

enum CellCheck : uint8_t {
    CELLCHK_INCOMPLETE_SIB = 0,
    CELLCHK_SIB67_DOWNGRADE,
    CELLCHK_TOWER_BASELINE,
    CELLCHK_IMSI_REQUESTED,
    CELLCHK_REDIRECT_DOWNGRADE,
    CELLCHK_NULL_CIPHER_RRC,
    CELLCHK_NULL_CIPHER_NAS,
    CELLCHK_NO_NAS,        // experimental, OFF by default (Rayhunter parity)
    CELLCHK_TEST_ANALYZER, // bench proof mode, OFF by default
    CELLCHK_COUNT
};

enum CellCheckStatus : uint8_t {
    CELLSTAT_NO_DATA = 0,  // this lane cannot feed the check (shown, not hidden)
    CELLSTAT_CLEAR,
    CELLSTAT_INFO,     // diagnostic-grade event (new tower, test analyzer)
    CELLSTAT_FLAGGED,  // warning-grade: heuristic chain matched
};

struct CellAlert {
    CellCheck check;
    CellCheckStatus status;
    uint16_t pci;
    char plmn[8];
    char evidence[96];  // names the heuristic + its evidence chain
};

void cell_detect_reset();
void cell_detect_set_enabled(CellCheck check, bool enabled);
bool cell_detect_enabled(CellCheck check);

// Scanner lane: feed one NoModem cell record. Returns alerts written.
std::size_t cell_detect_observe(const CellObs &obs, CellAlert *out, std::size_t cap);

// Per-check status for one tower (by PCI+PLMN) — the Blue Cellular
// screen's per-check list (flagged / clear / no data from this lane).
CellCheckStatus cell_detect_status(CellCheck check, uint16_t pci, const char *plmn);

// Tower baseline bookkeeping.
std::size_t cell_detect_tower_count();
bool cell_detect_tower_known(uint16_t pci, const char *plmn, uint32_t tac, uint32_t cell_id);

// --- Rayhunter-pair lane: attached-device signalling events ---
enum PairEventKind : uint8_t {
    PAIR_CONNECT = 0,      // attached device connected to a (new) tower
    PAIR_IDENTITY_REQ,     // tower requested IMSI/IMEI identity
    PAIR_AUTH_DONE,        // authentication completed
    PAIR_DISCONNECT,       // tower disconnected the device
    PAIR_REDIRECT_2G,      // connection release redirecting to a 2G cell
    PAIR_SEC_MODE_RRC,     // RRC security mode; cipher field applies
    PAIR_SEC_MODE_NAS,     // NAS security mode; cipher field applies
    PAIR_NAS_MESSAGE,      // any NAS message seen (feeds No-NAS check)
};
struct PairEvent {
    PairEventKind kind;
    uint16_t pci = 0;
    char plmn[8] = {};
    uint8_t cipher = 0xFF;  // 0 = EEA0 null cipher; 0xFF = n/a
    uint32_t at_s = 0;
};
std::size_t cell_detect_pair_event(const PairEvent &ev, CellAlert *out, std::size_t cap);

// Summary line for the M442 view's M625 detail element.
void cell_detect_summary(char *buf, std::size_t n);
