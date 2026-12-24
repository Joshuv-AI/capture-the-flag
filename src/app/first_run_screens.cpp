// First-run wizard screens (DC-5 / G8) — see first_run_screens.h.
// All state lives in the shared record (features/platform/first_run.h);
// these screens only render it and settle steps through its rules, so
// the device and the dashboard mirror can never disagree.

#include "app/first_run_screens.h"

#include <cstdio>
#include <cstring>

#include "app/feature_registry.h"
#include "app/hold_confirm.h"
#include "app/ui_style.h"

namespace {

using namespace ui_style;
namespace fr = ctf::firstrun;

FirstRunHooks g_hooks{};
bool g_prep_done = false;  // card formatted this session (step 1)

uint32_t now_s() { return g_hooks.now_s ? g_hooks.now_s() : 0; }
fr::Record &rec() { return fr::fr_record(); }

void load(lv_obj_t *scr) { lv_scr_load(scr); }
void go_home_cb(lv_event_t *) { load(feature_screen("home")); }
void go_list_cb(lv_event_t *) { shell_show_firstrun(); }

// Scrollable column under the 38px header (shell pattern).
lv_obj_t *content(lv_obj_t *scr) {
    lv_obj_t *col = lv_obj_create(scr);
    lv_obj_set_size(col, lv_pct(100), 276);
    lv_obj_set_y(col, 42);
    lv_obj_set_style_bg_opa(col, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(col, 0, 0);
    lv_obj_set_style_pad_all(col, 8, 0);
    lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(col, 6, 0);
    lv_obj_add_flag(col, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(col, LV_DIR_VER);
    return col;
}

void skip_cb(lv_event_t *e) {
    const auto step = static_cast<fr::Step>(
        reinterpret_cast<uintptr_t>(lv_event_get_user_data(e)));
    fr::fr_skip(rec(), step, now_s());
    shell_show_firstrun();
}

lv_obj_t *add_skip(lv_obj_t *col, fr::Step step) {
    return make_button(col, "Skip this step", skip_cb,
                       reinterpret_cast<void *>(static_cast<uintptr_t>(step)));
}

lv_obj_t *add_step_head(lv_obj_t *scr, fr::Step step) {
    char title[64];
    std::snprintf(title, sizeof(title), "First Run %d of %d",
                  static_cast<int>(step) + 1,
                  static_cast<int>(fr::kStepCount));
    make_header(scr, title, kColBlue, go_list_cb);
    lv_obj_t *col = content(scr);
    make_label(col, fr::fr_step_name(step), kColText, &lv_font_montserrat_14);
    make_label(col, fr::fr_step_blurb(step), kColSub, &lv_font_montserrat_14);
    return col;
}

// ------------------------------------------------------------ checklist
lv_obj_t *scr_list;
lv_obj_t *list_rows[fr::kStepCount];

void step_nav_cb(lv_event_t *e) {
    static const char *kIds[fr::kStepCount] = {"fr_sd", "fr_pack", "fr_sentry",
                                               "fr_dash", "fr_agent"};
    const auto step = static_cast<fr::Step>(
        reinterpret_cast<uintptr_t>(lv_event_get_user_data(e)));
    load(feature_screen(kIds[step]));
}

void list_refresh_cb(lv_event_t *) {
    for (int i = 0; i < fr::kStepCount; ++i) {
        const auto step = static_cast<fr::Step>(i);
        char buf[80];
        std::snprintf(buf, sizeof(buf), "%d. %s — %s", i + 1,
                      fr::fr_step_name(step),
                      fr::fr_state_word(fr::fr_state(rec(), step)));
        lv_label_set_text(lv_obj_get_child(list_rows[i], 0), buf);
    }
}

void build_list() {
    scr_list = lv_obj_create(nullptr);
    style_screen(scr_list);
    make_header(scr_list, "First-Run Checklist", kColBlue, go_home_cb);
    lv_obj_t *col = content(scr_list);
    make_label(col,
               "Five setup steps. None of them block the device, and a "
               "skipped step stays skipped — it is listed as skipped, "
               "never as done.",
               kColSub, &lv_font_montserrat_14);
    for (int i = 0; i < fr::kStepCount; ++i) {
        list_rows[i] = make_button(col, fr::fr_step_name(static_cast<fr::Step>(i)),
                                   step_nav_cb,
                                   reinterpret_cast<void *>(static_cast<uintptr_t>(i)));
    }
    make_button(col, "Done for now", go_home_cb);
    lv_obj_add_event_cb(scr_list, list_refresh_cb, LV_EVENT_SCREEN_LOADED, nullptr);
}

// ------------------------------------------------------------ step 1: SD
lv_obj_t *scr_sd;
lv_obj_t *sd_status;

void sd_refresh() {
    const bool present = g_hooks.sd_present ? g_hooks.sd_present() : false;
    const bool usable = present && g_hooks.sd_usable ? g_hooks.sd_usable() : false;
    const fr::SdPhase ph = fr::fr_sd_phase(present, usable, g_prep_done);
    const char *txt = "";
    switch (ph) {
        case fr::SdPhase::kNoCard:
            txt = "No card inserted. Without a card the device is not "
                  "logging — that state stays visible until a card is in.";
            break;
        case fr::SdPhase::kReady:
            txt = "Card inserted and usable. Tap Use This Card to finish "
                  "this step.";
            break;
        case fr::SdPhase::kNeedsPrep:
            txt = "Card inserted but blank or wrong format. Hold the "
                  "format button for the full hold to prepare it — "
                  "formatting erases the card.";
            break;
        case fr::SdPhase::kFormatted:
            txt = "Card prepared and usable.";
            break;
    }
    lv_label_set_text(sd_status, txt);
    if (ph == fr::SdPhase::kReady || ph == fr::SdPhase::kFormatted)
        fr::fr_sd_try_complete(rec(), present, usable, g_prep_done, now_s());
}

void sd_loaded_cb(lv_event_t *) { sd_refresh(); }

void sd_format_confirmed() {
    // Fires only after the FULL press-and-hold (hold_confirm widget).
    if (g_hooks.sd_format && g_hooks.sd_format()) {
        g_prep_done = true;
    } else {
        lv_label_set_text(sd_status,
                          "Format did not run — no formatter is bound on "
                          "this build, or the format failed. Step stays open.");
        return;
    }
    sd_refresh();
}

void build_sd() {
    scr_sd = lv_obj_create(nullptr);
    style_screen(scr_sd);
    lv_obj_t *col = add_step_head(scr_sd, fr::kStepSdCard);
    sd_status = make_label(col, "", kColText, &lv_font_montserrat_14);
    hold_confirm_create(col, "Hold to format card", fr::kCardPrepHoldMs,
                        sd_format_confirmed);
    make_button(col, "Check card again", sd_loaded_cb);
    add_skip(col, fr::kStepSdCard);
    lv_obj_add_event_cb(scr_sd, sd_loaded_cb, LV_EVENT_SCREEN_LOADED, nullptr);
}

// ------------------------------------------------------------ step 2: pack
lv_obj_t *scr_pack;
lv_obj_t *pack_status;

void pack_load_cb(lv_event_t *) {
    const fr::PackOutcome outcome =
        g_hooks.load_starter_pack ? g_hooks.load_starter_pack()
                                  : fr::PackOutcome::kVerifierUnbound;
    if (fr::fr_pack_attempt(rec(), outcome, now_s())) {
        lv_label_set_text(pack_status, "Pack verified and loaded. Step done.");
        return;
    }
    switch (outcome) {
        case fr::PackOutcome::kUnverified:
            lv_label_set_text(pack_status,
                              "That pack did not verify — nothing loaded. "
                              "Step stays open.");
            break;
        case fr::PackOutcome::kLoadFailed:
            lv_label_set_text(pack_status,
                              "The pack load failed. Step stays open.");
            break;
        case fr::PackOutcome::kVerifierUnbound:
            lv_label_set_text(pack_status,
                              "No pack verifier is bound on this build, so "
                              "nothing can be verified or loaded. Step "
                              "stays open.");
            break;
        case fr::PackOutcome::kVerifiedLoaded:
            break;  // handled above
    }
}

void build_pack() {
    scr_pack = lv_obj_create(nullptr);
    style_screen(scr_pack);
    lv_obj_t *col = add_step_head(scr_pack, fr::kStepFirstPack);
    pack_status = make_label(col,
                             "Detectors run on built-in data until a pack "
                             "verifies and loads.",
                             kColText, &lv_font_montserrat_14);
    make_button(col, "Load starter pack", pack_load_cb);
    add_skip(col, fr::kStepFirstPack);
}

// ------------------------------------------------------------ step 3: Sentry
lv_obj_t *scr_sentry;

void sentry_ack_cb(lv_event_t *) {
    fr::fr_sentry_ack(rec(), now_s());
    shell_show_firstrun();
}

void build_sentry() {
    scr_sentry = lv_obj_create(nullptr);
    style_screen(scr_sentry);
    lv_obj_t *col = add_step_head(scr_sentry, fr::kStepSentryWindow);
    make_button(col, "Got it", sentry_ack_cb);
    add_skip(col, fr::kStepSentryWindow);
}

// ------------------------------------------------------------ step 4: dashboard
lv_obj_t *scr_dash;

void build_dash() {
    scr_dash = lv_obj_create(nullptr);
    style_screen(scr_dash);
    lv_obj_t *col = add_step_head(scr_dash, fr::kStepDashConnect);
    make_label(col,
               "Open the dashboard from your computer or phone (USB "
               "dashboard). This step completes by itself when the first "
               "dashboard session connects — there is nothing to tap here.",
               kColText, &lv_font_montserrat_14);
    add_skip(col, fr::kStepDashConnect);
}

// ------------------------------------------------------------ step 5: agent
lv_obj_t *scr_agent;
lv_obj_t *agent_status;

void agent_pair_cb(lv_event_t *) {
    if (g_hooks.agent_pair && g_hooks.agent_pair()) {
        fr::fr_agent_paired(rec(), now_s());
        lv_label_set_text(agent_status, "Agent paired. Step done.");
    } else {
        lv_label_set_text(agent_status,
                          "No agent client paired. Agent control is off — "
                          "a complete state. Pair later from Settings, or "
                          "skip this step.");
    }
}

void build_agent() {
    scr_agent = lv_obj_create(nullptr);
    style_screen(scr_agent);
    lv_obj_t *col = add_step_head(scr_agent, fr::kStepAgentPair);
    agent_status = make_label(col, "Agent control is off.", kColText,
                              &lv_font_montserrat_14);
    make_button(col, "Pair an agent client", agent_pair_cb);
    make_button(col, "Skip — leave agent control off", skip_cb,
                reinterpret_cast<void *>(
                    static_cast<uintptr_t>(fr::kStepAgentPair)));
}

// ------------------------------------------------------------ module glue
const ScreenDef kFrScreens[] = {
    {"firstrun", &scr_list, build_list},
    {"fr_sd", &scr_sd, build_sd},
    {"fr_pack", &scr_pack, build_pack},
    {"fr_sentry", &scr_sentry, build_sentry},
    {"fr_dash", &scr_dash, build_dash},
    {"fr_agent", &scr_agent, build_agent},
};

const FeatureModule kFirstRunModule = {
    "firstrun", nullptr, 0,
    kFrScreens, CTF_ARRAY_LEN(kFrScreens),
    nullptr, 0, nullptr, 0, nullptr, 0,
};

} // namespace

CTF_REGISTER_MODULE(kFirstRunModule);

void firstrun_set_hooks(const FirstRunHooks &hooks) { g_hooks = hooks; }

void shell_show_firstrun() {
    lv_obj_t *s = feature_screen("firstrun");
    if (s) lv_scr_load(s);
}

const char *shell_firstrun_open_line() {
    static char buf[192];
    const std::string line = ctf::firstrun::fr_open_steps_line(ctf::firstrun::fr_record());
    std::snprintf(buf, sizeof(buf), "%s", line.c_str());
    return buf;
}
