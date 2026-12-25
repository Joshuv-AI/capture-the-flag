// Stationary auto-acquisition tests (M695 core): dwell gate, ladder
// selection, ledger exhaustion, strongest-first queue, motion
// suspension, success bookkeeping.
#include "features/acquire.h"

#include <cstdio>
#include <cstring>
#include <string>

static int failures = 0;
static void expect(bool cond, const char *what) {
    if (!cond) { std::printf("FAIL: %s\n", what); ++failures; }
    else std::printf("ok: %s\n", what);
}

using namespace acquire;

int main() {
    // ---- dwell gate lifecycle
    {
        DwellGate g;
        expect(g.state(1000) == GateState::kMoving,
               "starts pessimistic (moving)");
        g.on_stationary_tick(2000);
        expect(g.state(3000) == GateState::kDwelling, "dwelling begins");
        g.on_motion(4000);   // operator walks
        expect(g.state(5000) == GateState::kMoving, "motion suspends");
        g.on_stationary_tick(6000);
        // default: 180 s significant
        expect(g.state(6000 + 179999) == GateState::kDwelling,
               "179 s still dwelling");
        expect(g.state(6000 + 180000) == GateState::kReady,
               "180 s dwell = ready");
        g.on_motion(6000 + 200000);
        expect(g.state(6000 + 200001) == GateState::kMoving,
               "motion after ready resets gate");
        // custom shorter config
        DwellConfig c;
        c.stationary_needed_ms = 5000;
        g.set_config(c);
        g.on_stationary_tick(6000 + 210000);
        expect(g.state(6000 + 215000) == GateState::kReady,
               "custom dwell honored");
    }

    // ---- ladder composition (majority classes)
    {
        auto open = ladder_for(SecClass::kOpen, false);
        expect(open.size() == 1 && open[0] == Method::kDirectJoin,
               "open ladder = direct join");
        auto w2 = ladder_for(SecClass::kWpa2, true);
        expect(w2.size() == 4 && w2[0] == Method::kWpsPixie &&
                   w2[1] == Method::kPmkidCapture &&
                   w2[2] == Method::kDefaultCreds &&
                   w2[3] == Method::kPortalCatch,
               "wpa2+wps full ladder order");
        auto w2n = ladder_for(SecClass::kWpa2, false);
        expect(w2n.size() == 3 && w2n[0] == Method::kPmkidCapture,
               "no WPS flag = pixie skipped");
        auto w3 = ladder_for(SecClass::kWpa3, false);
        expect(w3.size() == 1 && w3[0] == Method::kPmkidCapture,
               "wpa3 honest limited ladder");
    }

    // ---- full manager scenario
    {
        DwellConfig cfg;
        cfg.stationary_needed_ms = 10000;
        cfg.attempts_per_method = 2;
        DwellGate gate(cfg);
        Ledger ledger;
        AcquisitionManager mgr(gate, ledger, cfg);

        // While moving: no action.
        mgr.observe_target({"HomeNet", "aa:bb:cc:00:00:01",
                            SecClass::kWpa2, -40, true, 6, 0},
                           1000);
        auto d0 = mgr.decide(1000);
        expect(!d0.act && std::string(d0.reason).find("moving") !=
                              std::string::npos,
               "moving = suspended (no hunt)");

        // Dwelling (not yet significant).
        gate.on_stationary_tick(2000);
        auto d1 = mgr.decide(5000);
        expect(!d1.act && std::string(d1.reason).find("dwelling") !=
                              std::string::npos,
               "dwell not yet significant");

        // Dwell satisfied -> strongest first: HomeNet (-40) over Cafe (-60).
        mgr.observe_target({"Cafe_Guest", "aa:bb:cc:00:00:02",
                            SecClass::kOpen, -60, false, 11, 0},
                           6000);
        gate.on_stationary_tick(6000);
        auto d2 = mgr.decide(12000);
        expect(d2.act && std::string(d2.target.ssid) == "HomeNet",
               "strongest target first");
        expect(d2.method == Method::kWpsPixie, "wps-flagged -> pixie first");
        mgr.radio_execute_now(d2.target.bssid, d2.method);
        mgr.report_failure("aa:bb:cc:00:00:01", Method::kWpsPixie, 13000);
        mgr.report_failure("aa:bb:cc:00:00:01", Method::kWpsPixie, 14000);
        // 2 pixie tries burned -> next method pmkid:
        auto d3 = mgr.decide(15000);
        expect(d3.act && d3.method == Method::kPmkidCapture,
               "ladder advances to pmkid after pixie exhausted");
        mgr.radio_execute_now(d3.target.bssid, d3.method);
        mgr.report_failure("aa:bb:cc:00:00:01", Method::kPmkidCapture, 16000);
        mgr.report_failure("aa:bb:cc:00:00:01", Method::kPmkidCapture, 17000);
        auto d4 = mgr.decide(18000);
        expect(d4.act && d4.method == Method::kDefaultCreds,
               "next: default creds");
        mgr.radio_execute_now(d4.target.bssid, d4.method);
        mgr.report_failure("aa:bb:cc:00:00:01", Method::kDefaultCreds, 19000);
        mgr.report_failure("aa:bb:cc:00:00:01", Method::kDefaultCreds, 20000);
        auto d5 = mgr.decide(21000);
        expect(d5.act && d5.method == Method::kPortalCatch,
               "next: portal catch");
        mgr.radio_execute_now(d5.target.bssid, d5.method);
        mgr.report_failure("aa:bb:cc:00:00:01", Method::kPortalCatch, 22000);
        mgr.report_failure("aa:bb:cc:00:00:01", Method::kPortalCatch, 23000);
        // HomeNet exhausted (4 methods x 2 tries) -> falls to next
        // strongest: Cafe_Guest (open).
        auto d6 = mgr.decide(24000);
        expect(d6.act && std::string(d6.target.ssid) == "Cafe_Guest" &&
                   d6.method == Method::kDirectJoin,
               "exhausted target -> next strongest (open join)");
        mgr.radio_execute_now(d6.target.bssid, d6.method);
        mgr.report_join_success("aa:bb:cc:00:00:02", "open-net", 25000);
        expect(mgr.connected() &&
                   mgr.connected_bssid() ==
                       std::string("aa:bb:cc:00:00:02"),
               "join success recorded");
        auto d7 = mgr.decide(26000);
        expect(!d7.act, "connected = idle");
        // Disconnect -> resumes hunting HomeNet ladder remainder? All
        // HomeNet exhausted: cafe rejoins directly.
        mgr.disconnect_notification(27000);
        auto d8 = mgr.decide(28000);
        expect(d8.act && std::string(d8.target.ssid) == "Cafe_Guest",
               "post-disconnect resumes open target");
    }

    // ---- ledger independence: per-target exhaustion isolation
    {
        Ledger l;
        l.record("AA", Method::kPmkidCapture, AttemptResult::kFailed, 1);
        l.record("AA", Method::kPmkidCapture, AttemptResult::kFailed, 2);
        expect(l.attempts_of("AA", Method::kPmkidCapture) == 2, "AA=2");
        expect(l.attempts_of("BB", Method::kPmkidCapture) == 0,
               "BB untouched (per-target isolation)");
        expect(l.joined("AA") == false, "failures are not joins");
        l.record("AA", Method::kPmkidCapture, AttemptResult::kSucceeded, 3);
        expect(l.joined("AA"), "success marks join");
    }



    // ---- manual tier + home profile (M695 amendment)
    {
        DwellConfig cfg;
        cfg.stationary_needed_ms = 100000;
        DwellGate gate(cfg);
        Ledger ledger;
        AcquisitionManager mgr(gate, ledger, cfg);
        ManualOverrides ov;
        mgr.attach_overrides(&ov);

        mgr.observe_target({"FarShop", "aa:bb:cc:00:00:09",
                            SecClass::kWpa2, -35, false, 6, 0},
                           1000);
        auto d0 = mgr.decide(2000);
        expect(!d0.act, "auto respects dwell (fixture)");
        ov.request_manual("aa:bb:cc:00:00:09", "");
        auto d1 = mgr.decide(2500);
        expect(d1.act && std::string(d1.target.ssid) == "FarShop",
               "manual pick bypasses dwell");
        expect(std::string(d1.reason).find("manual pick") !=
                   std::string::npos,
               "reason names manual pick");
        AutopilotPolicy pol;
        pol.auto_join_open = false;
        ov.set_autopilot(pol);
        expect(!ov.policy().auto_join_open, "autopilot switch stored");
        ov.set_autopilot(AutopilotPolicy{});
        expect(ov.needs_lock_confirm("aa:bb:cc:00:00:09"),
               "locked ladder wants one-time confirm");
        ov.confirm_locked("aa:bb:cc:00:00:09");
        expect(!ov.needs_lock_confirm("aa:bb:cc:00:00:09"),
               "confirm remembered");
        ov.set_home_profile("Castle_Home", "correct-horse");
        expect(std::string(ov.home_ssid()) == "Castle_Home",
               "home profile stored");
        expect(std::string(ov.home_key()) == "<stored>",
               "key never surfaces in plaintext getters");
    }
    if (failures == 0) std::printf("ACQUIRE: ALL OK\n");
    else std::printf("ACQUIRE: %d CHECK(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
