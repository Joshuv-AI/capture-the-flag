// Stationary auto-acquisition — implementation (see acquire.h).
#include "features/acquire.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace acquire {

const char *sec_class_name(SecClass s) {
    switch (s) {
        case SecClass::kOpen: return "open";
        case SecClass::kWpa: return "wpa";
        case SecClass::kWpa2: return "wpa2";
        case SecClass::kWpa3: return "wpa3";
        case SecClass::kEnterprise: return "enterprise";
        default: return "unknown";
    }
}

const char *method_name(Method m) {
    switch (m) {
        case Method::kDirectJoin: return "direct-join";
        case Method::kWpsPixie: return "wps-pixie";
        case Method::kPmkidCapture: return "pmkid-capture";
        case Method::kDefaultCreds: return "default-creds";
        case Method::kPortalCatch: return "portal-catch";
    }
    return "?";
}

std::vector<Method> ladder_for(SecClass sec, bool wps_flagged) {
    std::vector<Method> l;
    switch (sec) {
        case SecClass::kOpen:
            l.push_back(Method::kDirectJoin);
            break;
        case SecClass::kWpa:
        case SecClass::kWpa2:
            if (wps_flagged) l.push_back(Method::kWpsPixie);
            l.push_back(Method::kPmkidCapture);
            l.push_back(Method::kDefaultCreds);
            l.push_back(Method::kPortalCatch);
            break;
        case SecClass::kWpa3:
            l.push_back(Method::kPmkidCapture);
            break;
        case SecClass::kEnterprise:
            // M633 enterprise session logic covers the engaged case;
            // auto-ladder stays honest: passive PMKID rarely applies.
            l.push_back(Method::kPmkidCapture);
            break;
        default:
            break;
    }
    return l;
}

// --------------------------------------------------- dwell gate
void DwellGate::on_motion(uint32_t now_ms) {
    moving_ = true;
    have_anchor_ = false;   // dwell clock restarts after movement
    (void)now_ms;
}

void DwellGate::on_stationary_tick(uint32_t now_ms) {
    if (moving_ || !have_anchor_) {
        stationary_since_ = now_ms;
        have_anchor_ = true;
        moving_ = false;
    }
    // Sticky stationary: repeated ticks just confirm.
}

GateState DwellGate::state(uint32_t now_ms) const {
    if (moving_ || !have_anchor_) return GateState::kMoving;
    if (now_ms - stationary_since_ >= cfg_.stationary_needed_ms)
        return GateState::kReady;
    return GateState::kDwelling;
}

uint32_t DwellGate::dwell_elapsed_ms(uint32_t now_ms) const {
    if (moving_ || !have_anchor_) return 0;
    return now_ms - stationary_since_;
}

// ------------------------------------------------ attempt ledger
void Ledger::record(const char *bssid, Method m, AttemptResult r,
                    uint32_t now_ms) {
    Attempt a;
    std::snprintf(a.bssid, sizeof(a.bssid), "%s", bssid ? bssid : "");
    a.method = m;
    a.result = r;
    a.at_ms = now_ms;
    log_.push_back(a);
}

uint8_t Ledger::attempts_of(const char *bssid, Method m) const {
    uint8_t n = 0;
    for (const auto &a : log_)
        if (a.result != AttemptResult::kStarted &&
            std::strcmp(a.bssid, bssid) == 0 && a.method == m)
            ++n;
    return n;
}

bool Ledger::target_exhausted(const char *bssid,
                              const std::vector<Method> &ladder) const {
    if (ladder.empty()) return true;
    for (Method m : ladder)
        if (attempts_of(bssid, m) < kMaxAttemptsPerMethod) return false;
    return true;
}

bool Ledger::joined(const char *bssid) const {
    for (const auto &a : log_)
        if (a.result == AttemptResult::kSucceeded &&
            std::strcmp(a.bssid, bssid) == 0)
            return true;
    return false;
}

// ----------------------------------------------- acquisition queue
void AcquisitionManager::observe_target(const Target &t, uint32_t now_ms) {
    Target copy = t;
    copy.last_seen_ms = now_ms;
    for (auto &e : targets_) {
        if (std::strcmp(e.bssid, t.bssid) == 0) {
            e = copy;   // refresh rssi/security knowledge
            return;
        }
    }
    if (targets_.size() < kMaxTargetsTracked) targets_.push_back(copy);
}

void AcquisitionManager::report_join_success(const char *bssid,
                                             const char *pass_utf8,
                                             uint32_t now_ms) {
    ledger_.record(bssid, inflight_active_ ? inflight_ : Method::kDirectJoin,
                   AttemptResult::kSucceeded, now_ms);
    joined_bssid_ = bssid ? bssid : "";
    inflight_active_ = false;
    // M168 tie-in: saved-networks store keyed by radio lane; here we
    // log the event for the M168 store's saved-networks view.
    (void)pass_utf8;   // device lane persists via settings-store seam
}

void AcquisitionManager::report_failure(const char *bssid, Method m,
                                        uint32_t now_ms) {
    ledger_.record(bssid, m, AttemptResult::kFailed, now_ms);
    if (inflight_active_ && std::strcmp(inflight_bssid_, bssid) == 0)
        inflight_active_ = false;
}

void AcquisitionManager::radio_execute_now(const char *bssid, Method m) {
    std::snprintf(inflight_bssid_, sizeof(inflight_bssid_), "%s",
                  bssid ? bssid : "");
    inflight_active_ = true;
    (void)m;   // lane dispatches per method_name(m)
}

void AcquisitionManager::disconnect_notification(uint32_t now_ms) {
    if (!joined_bssid_.empty()) {
        ledger_.record(joined_bssid_.c_str(), Method::kDirectJoin,
                       AttemptResult::kStarted, now_ms);  // session marker
        joined_bssid_.clear();
    }
}

QueueDecision AcquisitionManager::decide(uint32_t now_ms) {
    QueueDecision d;
    if (connected()) {
        std::snprintf(d.reason, sizeof(d.reason), "already joined (%s)",
                      joined_bssid_.c_str());
        return d;
    }
    if (overrides_ != nullptr && overrides_->manual_overrides_dwell()) {
        for (const auto &t : targets_) {
            if (std::strcmp(t.bssid, overrides_->intent_bssid()) == 0) {
                QueueDecision md;
                md.act = true;
                md.target = t;
                md.method = Method::kDirectJoin;
                std::snprintf(md.reason, sizeof(md.reason),
                              "manual pick - immediate");
                return md;
            }
        }
    }
    if (gate_.state(now_ms) != GateState::kReady) {
        std::snprintf(d.reason, sizeof(d.reason), "gate: %s",
                      gate_.state(now_ms) == GateState::kMoving
                          ? "moving - suspended"
                          : "dwelling - not yet significant");
        return d;
    }
    if (inflight_active_) {
        std::snprintf(d.reason, sizeof(d.reason),
                      "awaiting radio result for %s", inflight_bssid_);
        return d;
    }
    // Rank: strongest RSSI first, skip joined/exhausted/filtered.
    std::vector<const Target *> order;
    for (const auto &t : targets_) {
        // Previously-joined targets re-eligible after disconnect\n        // (joined() bookkeeping is historical; connected() governs).
        const auto ladder = ladder_for(t.sec, t.wps_flagged);
        if (ledger_.target_exhausted(t.bssid, ladder)) continue;
        order.push_back(&t);
    }
    std::sort(order.begin(), order.end(),
              [](const Target *a, const Target *b) {
                  return a->rssi > b->rssi;   // strongest first
              });
    for (const Target *t : order) {
        const auto ladder = ladder_for(t->sec, t->wps_flagged);
        for (Method m : ladder) {
            if (ledger_.attempts_of(t->bssid, m) <
                (cfg_.attempts_per_method ? cfg_.attempts_per_method
                                          : kMaxAttemptsPerMethod)) {
                d.act = true;
                d.target = *t;
                d.method = m;
                std::snprintf(d.reason, sizeof(d.reason),
                              "%s (%s, rssi %d, try %u/%u)",
                              method_name(m), sec_class_name(t->sec),
                              (int)t->rssi,
                              (unsigned)(ledger_.attempts_of(t->bssid, m) +
                                         1),
                              (unsigned)(cfg_.attempts_per_method
                                             ? cfg_.attempts_per_method
                                             : kMaxAttemptsPerMethod));
                return d;
            }
        }
    }
    std::snprintf(d.reason, sizeof(d.reason), "all visible targets exhausted");
    return d;
}


// ------------------------------------------------ manual tier
void ManualOverrides::request_manual(const char *bssid,
                                     const char *pass_or_empty) {
    if (bssid == nullptr || bssid[0] == '\0') return;
    intent_ = JoinIntent::kManual;
    std::snprintf(intent_bssid_, sizeof(intent_bssid_), "%s", bssid);
    std::snprintf(intent_pass_, sizeof(intent_pass_), "%s",
                  pass_or_empty ? pass_or_empty : "");
}

void ManualOverrides::set_home_profile(const char *ssid, const char *key) {
    if (ssid) std::snprintf(home_ssid_, sizeof(home_ssid_), "%s", ssid);
    if (key) std::snprintf(home_key_, sizeof(home_key_), "%s", key);
}

bool ManualOverrides::needs_lock_confirm(const char *bssid) const {
    if (!policy_.confirm_locked_ladders) return false;
    for (uint8_t i = 0; i < confirmed_n_; ++i)
        if (std::strcmp(confirmed_[i], bssid) == 0) return false;
    return true;
}

void ManualOverrides::confirm_locked(const char *bssid) {
    if (bssid == nullptr || confirmed_n_ >= 8) return;
    for (uint8_t i = 0; i < confirmed_n_; ++i)
        if (std::strcmp(confirmed_[i], bssid) == 0) return;
    std::snprintf(confirmed_[confirmed_n_++], 18, "%s", bssid);
}

}  // namespace acquire
