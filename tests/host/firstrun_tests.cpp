// Host tests for the first-run checklist (DC-5 / G8).
//
// The four named test additions from SPEC-LOCKED DC-5:
//   T1 fresh-device checklist shows all five steps open
//   T2 format requires the full hold
//   T3 pack step does not complete on an unverified pack
//   T4 dashboard and device never disagree on a step's state
// Plus the honesty rules around them: skipped is never done, settled
// steps are terminal, persistence round-trips, corrupt blobs refused.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "features/dashboard/dash_firstrun.h"
#include "features/platform/first_run.h"

namespace fr = ctf::firstrun;
namespace dash = ctf::dash;

static int g_fail = 0;
static int g_pass = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (cond) { ++g_pass; } else {                                  \
            ++g_fail;                                                   \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        }                                                               \
    } while (0)

static uint32_t g_now = 1000;
static uint32_t test_now() { return g_now; }

// T1: fresh-device checklist shows all five steps open.
static void t1_fresh_all_open() {
    fr::Record r;
    fr::fr_reset_fresh(r);
    CHECK(fr::fr_open_count(r) == 5);
    for (int i = 0; i < fr::kStepCount; ++i) {
        const auto s = static_cast<fr::Step>(i);
        CHECK(fr::fr_state(r, s) == fr::StepState::kOpen);
        CHECK(r.at[i] == 0);
    }
    const std::string line = fr::fr_open_steps_line(r);
    CHECK(line.find("SD card") != std::string::npos);
    CHECK(line.find("Agent pairing") != std::string::npos);
}

// T2: format requires the full hold — early release drains and never
// fires; only a continuous full hold fires, exactly once.
static void t2_format_requires_full_hold() {
    fr::HoldGate gate(fr::kCardPrepHoldMs);
    gate.press();
    bool fired = false;
    for (int i = 0; i < 50; ++i) fired |= gate.tick(30);  // 1500ms < 3000ms
    CHECK(!fired);
    CHECK(gate.fill_pct() == 50);
    gate.release();
    for (int i = 0; i < 40; ++i) fired |= gate.tick(30);  // drains at 2x
    CHECK(!fired);
    CHECK(gate.fill_pct() == 0);
    // A fresh, full, continuous hold fires exactly once.
    gate.press();
    int fires = 0;
    for (int i = 0; i < 120; ++i)
        if (gate.tick(30)) ++fires;
    CHECK(fires == 1);
    CHECK(gate.fired());
    // And the step completes only with a usable card after prep.
    fr::Record r;
    fr::fr_reset_fresh(r);
    CHECK(!fr::fr_sd_try_complete(r, false, false, false, 10));  // no card
    CHECK(!fr::fr_sd_try_complete(r, true, false, false, 10));   // needs prep
    CHECK(fr::fr_state(r, fr::kStepSdCard) == fr::StepState::kOpen);
    CHECK(fr::fr_sd_try_complete(r, true, false, true, 10));     // prepped
    CHECK(fr::fr_state(r, fr::kStepSdCard) == fr::StepState::kCompleted);
    // A card that arrives already usable completes without any format.
    fr::Record r2;
    fr::fr_reset_fresh(r2);
    CHECK(fr::fr_sd_try_complete(r2, true, true, false, 10));
}

// T3: pack step does not complete on an unverified pack — nor on a
// failed load, nor with an unbound verifier. Only verified+loaded.
static void t3_pack_verified_only() {
    fr::Record r;
    fr::fr_reset_fresh(r);
    CHECK(!fr::fr_pack_attempt(r, fr::PackOutcome::kUnverified, 10));
    CHECK(!fr::fr_pack_attempt(r, fr::PackOutcome::kLoadFailed, 10));
    CHECK(!fr::fr_pack_attempt(r, fr::PackOutcome::kVerifierUnbound, 10));
    CHECK(fr::fr_state(r, fr::kStepFirstPack) == fr::StepState::kOpen);
    CHECK(fr::fr_pack_attempt(r, fr::PackOutcome::kVerifiedLoaded, 11));
    CHECK(fr::fr_state(r, fr::kStepFirstPack) == fr::StepState::kCompleted);
    CHECK(r.at[fr::kStepFirstPack] == 11);
}

// T4: dashboard and device never disagree on a step's state. The
// dashboard route serves the shared record; every state the device
// holds must read back identically through the route's JSON, and a
// skip made through the dashboard must be the device's state too.
static void t4_dashboard_agrees() {
    fr::fr_reset_fresh(fr::fr_record());
    dash::dash_firstrun_set_clock(test_now);

    auto get = []() {
        dash::HttpRequest req;
        req.method = "GET";
        req.path = "/api/firstrun";
        return dash::dash_firstrun_handle(req);
    };
    auto agree = [&]() {
        const dash::HttpResponse resp = get();
        CHECK(resp.status == 200);
        for (int i = 0; i < fr::kStepCount; ++i) {
            fr::StepState via_dash;
            CHECK(fr::fr_json_step_state(resp.body, static_cast<fr::Step>(i),
                                         via_dash));
            CHECK(via_dash == fr::fr_state(fr::fr_record(),
                                           static_cast<fr::Step>(i)));
        }
    };

    agree();  // all open on both surfaces
    // The GET itself is a dashboard session connecting: step 4 done on
    // BOTH surfaces (same record), with the dashboard clock's stamp.
    CHECK(fr::fr_state(fr::fr_record(), fr::kStepDashConnect) ==
          fr::StepState::kCompleted);
    CHECK(fr::fr_record().at[fr::kStepDashConnect] == g_now);
    agree();

    // Device-side settlements show up identically on the dashboard.
    fr::fr_sentry_ack(fr::fr_record(), 2000);
    fr::fr_skip(fr::fr_record(), fr::kStepSdCard, 2001);
    agree();
    // Skipped reads as skipped through the dashboard — never as done.
    fr::StepState sd;
    CHECK(fr::fr_json_step_state(get().body, fr::kStepSdCard, sd));
    CHECK(sd == fr::StepState::kSkipped);

    // A skip made FROM the dashboard is the device's state.
    dash::HttpRequest post;
    post.method = "POST";
    post.path = "/api/firstrun/skip";
    post.body = "{\"step\":4}";
    const dash::HttpResponse pr = dash::dash_firstrun_handle(post);
    CHECK(pr.status == 200);
    CHECK(fr::fr_state(fr::fr_record(), fr::kStepAgentPair) ==
          fr::StepState::kSkipped);
    agree();

    // Settled steps refuse further writes from the dashboard (409).
    dash::HttpRequest post2 = post;
    post2.body = "{\"step\":2}";  // sentry step already completed
    CHECK(dash::dash_firstrun_handle(post2).status == 409);
    dash::HttpRequest post3;
    post3.method = "POST";
    post3.path = "/api/firstrun/skip";
    post3.body = "{}";
    CHECK(dash::dash_firstrun_handle(post3).status == 400);
    dash::HttpRequest bad;
    bad.method = "GET";
    bad.path = "/api/firstrun/nope";
    CHECK(dash::dash_firstrun_handle(bad).status == 404);
}

// Honesty rules: skipped != done, settled is terminal, no re-nag line
// once everything is settled, agent skip is a final state.
static void t5_honesty_rules() {
    fr::Record r;
    fr::fr_reset_fresh(r);
    CHECK(fr::fr_skip(r, fr::kStepAgentPair, 50));
    CHECK(fr::fr_state(r, fr::kStepAgentPair) == fr::StepState::kSkipped);
    // A skipped step cannot later be "completed" over the skip.
    CHECK(!fr::fr_agent_paired(r, 60));
    CHECK(fr::fr_state(r, fr::kStepAgentPair) == fr::StepState::kSkipped);
    CHECK(r.at[fr::kStepAgentPair] == 50);
    // Skipped steps are not named in the open-steps line (no re-nag),
    // and the JSON word is "skipped", never "done".
    const std::string line = fr::fr_open_steps_line(r);
    CHECK(line.find("Agent pairing") == std::string::npos);
    fr::StepState s;
    CHECK(fr::fr_json_step_state(fr::fr_to_json(r), fr::kStepAgentPair, s));
    CHECK(s == fr::StepState::kSkipped);
    // Completed is terminal too.
    CHECK(fr::fr_sentry_ack(r, 70));
    CHECK(!fr::fr_skip(r, fr::kStepSentryWindow, 80));
    CHECK(fr::fr_state(r, fr::kStepSentryWindow) == fr::StepState::kCompleted);
    // Settle everything: the surfacing line disappears entirely.
    fr::fr_complete(r, fr::kStepSdCard, 90);
    fr::fr_complete(r, fr::kStepFirstPack, 90);
    fr::fr_skip(r, fr::kStepDashConnect, 90);
    CHECK(fr::fr_open_count(r) == 0);
    CHECK(fr::fr_open_steps_line(r).empty());
}

// Persistence: the settings-store blob round-trips and refuses junk.
static void t6_persistence() {
    fr::Record r;
    fr::fr_reset_fresh(r);
    fr::fr_complete(r, fr::kStepSdCard, 12345);
    fr::fr_skip(r, fr::kStepAgentPair, 999);
    uint8_t blob[fr::kBlobSize];
    CHECK(fr::fr_serialize(r, blob, sizeof(blob)) == fr::kBlobSize);
    fr::Record back;
    fr::fr_reset_fresh(back);
    CHECK(fr::fr_deserialize(back, blob, sizeof(blob)));
    CHECK(std::memcmp(&r, &back, sizeof(r)) == 0);
    // Corrupt magic / bad state byte / short buffer: refused whole.
    blob[0] = 'X';
    CHECK(!fr::fr_deserialize(back, blob, sizeof(blob)));
    uint8_t blob2[fr::kBlobSize];
    fr::fr_serialize(r, blob2, sizeof(blob2));
    blob2[4] = 7;  // invalid state value
    CHECK(!fr::fr_deserialize(back, blob2, sizeof(blob2)));
    CHECK(!fr::fr_deserialize(back, blob2, fr::kBlobSize - 1));
    // The live record's save/load path (device glue's blob).
    fr::fr_reset_fresh(fr::fr_record());
    fr::fr_dashboard_connected(fr::fr_record(), 4242);
    CHECK(fr::fr_record_save());
    fr::fr_reset_fresh(fr::fr_record());
    CHECK(fr::fr_record_load());
    CHECK(fr::fr_state(fr::fr_record(), fr::kStepDashConnect) ==
          fr::StepState::kCompleted);
    CHECK(fr::fr_record().at[fr::kStepDashConnect] == 4242);
}

int main() {
    t1_fresh_all_open();
    t2_format_requires_full_hold();
    t3_pack_verified_only();
    t4_dashboard_agrees();
    t5_honesty_rules();
    t6_persistence();
    std::printf("firstrun_tests: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
