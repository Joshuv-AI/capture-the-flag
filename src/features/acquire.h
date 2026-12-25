#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Stationary auto-acquisition (M695, Part T) — Konan lane, Dec 24,
// 2026. The dwell-gated, strongest-first Wi-Fi acquisition ladder.
//
// CONTRACT (pure logic core; radio execution = device lane seam, the
// same bench-owed pattern as every sendy feature):
//
//  DWELL GATE: the manager hunts only after the operator has been
//  stationary for a significant stretch (fed by the Sentry posture
//  engine's stationary/motion events — M14/M30 reuse, no new motion
//  sensing). Moving suspends EVERYTHING: no scans-triggered joins,
//  no partial ladders; suspend clears in-flight attempt clocks.
//
//  TARGET QUEUE: strongest-RSSI-first among NETWORKS SEEN while
//  stationary. Locked or not — the ladder decides per class.
//
//  METHOD LADDER per security class (serial; 2-3 tries per method
//  per target, then next method; exhausted target → next-strongest):
//    open   : [direct join]
//    wpax   : [wps-pixie (if target WPS-flagged),
//              pmkid-capture (collect -> Hashcat export M581),
//              default-creds (pack-supplied list),
//              portal-catch (evil portal, only when AP-mode already
//              active — never auto-raises RF)]
//    sae/wpa3 : [join-if-keyed; else honest 'wpa3 limited' + fallthrough]
//
//  HONESTY: attempt ledger records exactly what was tried per target
//  (method + result). No phantom joins. Credentials only enter
//  saved-networks (M168) after the radio lane CONFIRMS association;
//  the core never claims a join the driver didn't report.

namespace acquire {

constexpr std::size_t kMaxTargetsTracked = 24;
constexpr uint8_t kMaxAttemptsPerMethod = 3;

// --------------------------------------------------- dwell gate
struct DwellConfig {
    uint32_t stationary_needed_ms = 180000;  // "significant time"
    uint32_t rescan_period_ms = 20000;       // while dwelling
    uint8_t attempts_per_method = 2;         // 2-3 per matrix
};

enum class GateState : uint8_t {
    kMoving = 0,     // operator in motion: everything suspended
    kDwelling,       // stationary but dwell threshold not yet met
    kReady,          // hunting authorized by dwell
};

class DwellGate {
public:
    explicit DwellGate(const DwellConfig &cfg = {}) : cfg_(cfg) {}
    // Sentry posture feed: motion event resets the dwell clock.
    void on_motion(uint32_t now_ms);
    void on_stationary_tick(uint32_t now_ms);  // called while stationary
    GateState state(uint32_t now_ms) const;
    uint32_t dwell_elapsed_ms(uint32_t now_ms) const;
    void set_config(const DwellConfig &c) { cfg_ = c; }

private:
    DwellConfig cfg_;
    uint32_t stationary_since_ = 0;
    bool have_anchor_ = false;
    bool moving_ = true;   // pessimistic until first stationary tick
};

// -------------------------------------------------------- targets
enum class SecClass : uint8_t {
    kOpen = 0, kWpa, kWpa2, kWpa3, kEnterprise, kUnknown,
};

const char *sec_class_name(SecClass s);

struct Target {
    char ssid[33] = {};
    char bssid[18] = {};
    SecClass sec = SecClass::kUnknown;
    int8_t rssi = -128;          // stronger = higher (closer to 0)
    bool wps_flagged = false;    // from M285 WPS detection
    uint8_t channel = 0;
    uint32_t last_seen_ms = 0;
};

// Method ladder per class (data, ordered; WPS steps require flag).
enum class Method : uint8_t {
    kDirectJoin = 0,
    kWpsPixie,
    kPmkidCapture,     // feeds M581 Hashcat export
    kDefaultCreds,     // pack-supplied list
    kPortalCatch,      // evil-portal catch (M101 backend ready)
};

const char *method_name(Method m);
std::vector<Method> ladder_for(SecClass sec, bool wps_flagged);

// ------------------------------------------------ attempt ledger
enum class AttemptResult : uint8_t {
    kStarted = 0, kSucceeded, kFailed, kUnsupported,
};

struct Attempt {
    char bssid[18] = {};
    Method method = Method::kDirectJoin;
    AttemptResult result = AttemptResult::kStarted;
    uint32_t at_ms = 0;
};

class Ledger {
public:
    void record(const char *bssid, Method m, AttemptResult r,
                uint32_t now_ms);
    // Attempts made of ONE method on ONE target:
    uint8_t attempts_of(const char *bssid, Method m) const;
    bool target_exhausted(const char *bssid,
                          const std::vector<Method> &ladder) const;
    bool joined(const char *bssid) const;   // radio-confirmed success
    std::size_t size() const { return log_.size(); }
    const Attempt *at(std::size_t i) const { return &log_[i]; }
    void reset() { log_.clear(); }

private:
    std::vector<Attempt> log_;
};

// ----------------------------------------------- acquisition queue
struct QueueDecision {
    bool act = false;                // an action is warranted now
    Target target{};                 // which target
    Method method = Method::kDirectJoin;
    char reason[96] = {};            // plain why (UI/log honesty)
};

class ManualOverrides;

class AcquisitionManager {
public:
    void attach_overrides(ManualOverrides *o) { overrides_ = o; }
    AcquisitionManager(DwellGate &gate, Ledger &ledger,
                       const DwellConfig &cfg = {})
        : gate_(gate), ledger_(ledger), cfg_(cfg) {}

    void observe_target(const Target &t, uint32_t now_ms);
    // Radio lane calls these (truth from the driver, never assumed):
    void report_join_success(const char *bssid, const char *pass_utf8,
                             uint32_t now_ms);
    void report_failure(const char *bssid, Method m, uint32_t now_ms);
    void radio_execute_now(const char *bssid, Method m);  // marker for lane

    // Decision pump (UI-core cadence): returns what to do now.
    QueueDecision decide(uint32_t now_ms);

    bool connected() const { return !joined_bssid_.empty(); }
    const char *connected_bssid() const { return joined_bssid_.c_str(); }
    void disconnect_notification(uint32_t now_ms);  // drop → resume hunt

private:
    ManualOverrides *overrides_ = nullptr;   // optional tier
    DwellGate &gate_;
    Ledger &ledger_;
    DwellConfig cfg_;
    std::vector<Target> targets_;
    std::string joined_bssid_;
    Method inflight_ = Method::kDirectJoin;
    char inflight_bssid_[18] = {};
    bool inflight_active_ = false;
};


// ---- Manual control tier + normal-life connect (M695 amendment) --
struct AutopilotPolicy {
    bool auto_join_open = true;       // open nets join w/o asking
    bool confirm_locked_ladders = true; // locked ladders need one-time
                                       // per-network confirm when auto
    bool respect_manual_pick_above_all = true;
};

enum class JoinIntent : uint8_t {
    kAuto = 0,      // ladder-driven
    kManual,        // explicit user pick (overrides gate/ranking)
    kHomeProfile,   // normal-life connect; beats auto hunting
};

class ManualOverrides {
public:
    // User picked a network on the UI: immediate intent, no dwell.
    void request_manual(const char *bssid, const char *pass_or_empty);
    // Home profile (settings-store backed on device).
    void set_home_profile(const char *ssid, const char *key);
    const char *home_ssid() const { return home_ssid_; }
    const char *home_key() const { return home_key_[0] ? "<stored>" : ""; }
    void set_autopilot(const AutopilotPolicy &p) { policy_ = p; }
    const AutopilotPolicy &policy() const { return policy_; }

    JoinIntent intent() const { return intent_; }
    const char *intent_bssid() const { return intent_bssid_; }
    const char *intent_pass() const { return intent_pass_; }
    // Decide override rules for the manager:
    bool manual_overrides_dwell() const {
        return intent_ == JoinIntent::kManual &&
               policy_.respect_manual_pick_above_all;
    }
    bool may_auto_join_open() const { return policy_.auto_join_open; }
    bool needs_lock_confirm(const char *bssid) const;  // one-time set
    void confirm_locked(const char *bssid);

private:
    JoinIntent intent_ = JoinIntent::kAuto;
    char intent_bssid_[18] = {};
    char intent_pass_[65] = {};
    char home_ssid_[33] = {};
    char home_key_[65] = {};
    char confirmed_[8][18] = {};   // one-time lock confirms
    uint8_t confirmed_n_ = 0;
    AutopilotPolicy policy_{};
};
}  // namespace acquire
