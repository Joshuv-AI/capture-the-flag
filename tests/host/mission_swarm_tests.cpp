// Mission + Swarm combined suite (Part S, BUILD-NOW cores).
#include "features/mission.h"
#include "features/swarm.h"

#include <cstdio>
#include <cstring>
#include <string>

static int failures = 0;
static void expect(bool cond, const char *what) {
    if (!cond) { std::printf("FAIL: %s\n", what); ++failures; }
    else std::printf("ok: %s\n", what);
}

using namespace mission;
using namespace swarm;

int main() {
    // ================= MISSION
    {
        expect(builtin_count() == 4, "four built-in recipes");
        auto arr = builtin_at(0);
        expect(std::string(arr.name) == "arrival-probe", "recipe 0 name");
        expect(arr.steps.size() == 5, "arrival has 5 steps");
        expect(arr.steps[0].kind == StepKind::kWifiCensus, "step1 wifi");

        // Runner full pass with hold gates + timeouts.
        Runner r;
        r.begin(arr, false);
        expect(r.state() == RunState::kRunning, "running after begin");
        r.tick(1000);          // census step: starts the clock
        r.tick(1000 + 45000);  // timeout elapses -> advance
        expect(r.current_step() == 1, "advanced to banner-recon");
        r.tick(107000);        // banner starts
        r.tick(107000 + 60000);// banner timeout -> advance
        expect(r.current_step() == 2, "banner done");
        r.tick(168000);
        r.tick(168000 + 30000);
        expect(r.current_step() == 3, "ble done");
        r.tick(199000);
        r.tick(199000 + 10000);
        expect(r.current_step() == 4, "at log-export");
        r.tick(210000);
        r.tick(210000 + 15000);
        expect(r.state() == RunState::kDone, "mission complete");
        expect(std::string(r.last_result_note()).find("complete") !=
                   std::string::npos,
               "completion note");

        // Hold-gated party mission.
        auto party = builtin_at(2);
        Runner p;
        p.begin(party, false);
        p.tick(1000);
        expect(p.state() == RunState::kAwaitingHold, "awaits user hold");
        // timeout alone must NOT pass a hold gate:
        p.tick(999999);
        expect(p.state() == RunState::kAwaitingHold,
               "hold gate ignores timeout (ethics)");
        p.user_hold_confirmed();
        expect(p.state() == RunState::kRunning, "hold released");
        p.tick(2000);
        p.tick(2000 + 30000);  // beacon list done
        expect(p.current_step() == 2, "into karma step");

        // Abort.
        p.abort();
        expect(p.state() == RunState::kAborted, "abort honored");
    }
    {
        // Agent gate + serialization round trip.
        Mission custom{};
        std::snprintf(custom.name, sizeof(custom.name), "my-own");
        custom.steps.push_back(Step{StepKind::kAgentGate, 0, ""});
        custom.steps.push_back(Step{StepKind::kWifiCensus, 5000, ""});
        auto txt = mission_serialize(custom);
        expect(txt.find("MISSION my-own") != std::string::npos &&
                   txt.find("STEP agent-gate 0") != std::string::npos,
               "serialize shape");
        Mission back{};
        expect(mission_parse(txt, back), "parse back");
        expect(back.steps.size() == 2 &&
                   back.steps[0].kind == StepKind::kAgentGate,
               "round trip preserves steps");
        // Refusals: unknown kind, garbage line.
        expect(!mission_parse("MISSION x\nSTEP banana 5\n", back),
               "unknown step kind refused");
        expect(!mission_parse("HELLO WORLD\n", back),
               "foreign format refused");
        expect(!mission_parse("MISSION only\n", back),
               "mission without steps refused");

        // Agent gate running semantics.
        Runner a;
        a.begin(builtin_at(3), true);   // bench-selftest, agent-driven
        a.tick(10);
        a.tick(11);            // selftest starts
        a.tick(11 + 60000);
        a.tick(60011 + 15000 + 1);   // init tick consumed by log step; +1 crosses boundary
        a.tick(60011 + 15000);
        expect(a.state() == RunState::kDone, "simple mission done");
    }

    // ================= SWARM
    {
        peers_reset();
        Hello h{};
        std::snprintf(h.nick, sizeof(h.nick), "ghost-1");
        h.caps = 0xFF;
        h.battery_pct = 77;
        auto hb = encode_hello(h);
        expect(hb.size() > 8 && hb[0] == 0, "hello encoded");
        Hello hin{};
        expect(decode_hello(hb.data(), hb.size(), hin), "hello decodes");
        expect(std::string(hin.nick) == "ghost-1" && hin.caps == 0xFF,
               "hello fields survive");
        peer_observe(hin, 1000);
        expect(peer_count(2000) == 1, "one peer fresh");

        SitRep s{};
        std::snprintf(s.nick, sizeof(s.nick), "ghost-1");
        s.wifi_seen = 12;
        s.ble_seen = 3;
        s.rf_signals = 1;
        std::snprintf(s.top_ssid, sizeof(s.top_ssid), "CoffeeShop");
        std::snprintf(s.note, sizeof(s.note), "south entrance busy");
        auto sb = encode_sitrep(s);
        SitRep sin{};
        expect(decode_sitrep(sb.data(), sb.size(), sin) && sin.wifi_seen == 12,
               "sitrep round trip");
        expect(std::string(sin.note) == "south entrance busy", "note intact");

        // staleness
        expect(peer_count(1000 + 120001) == 0, "stale peer expires (past window)");
        expect(peer_count(1000 + 120000) == 1, "boundary still fresh");

        // decoy split determinism (no negotiation needed)
        std::vector<std::string> list{"a", "b", "c", "d", "e"};
        auto plan = plan_decoy_split(list, 2);
        expect(plan.size() == 5, "all ssids planned");
        expect(plan[0].claimed_by_slot == 0 && plan[1].claimed_by_slot == 1,
               "round robin deterministic");
        auto plan2 = plan_decoy_split(list, 2);
        bool same = true;
        for (std::size_t i = 0; i < plan.size(); ++i)
            if (plan[i].claimed_by_slot != plan2[i].claimed_by_slot) same = false;
        expect(same, "split reproducible on every device");
        expect(plan_decoy_split({}, 3).empty(), "empty list empty plan");

        expect(summary(2000).find("swarm of 2") != std::string::npos,
               "summary counts peer+self");
        peers_reset();
        expect(summary(5000).find("solo") != std::string::npos,
               "lone device says solo (honesty)");
    }

    if (failures == 0) std::printf("MISSION_SWARM: ALL OK\n");
    else std::printf("MISSION_SWARM: %d CHECK(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
