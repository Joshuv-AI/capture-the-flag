#include <lvgl.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "app/feature_registry.h"
#include "app/hold_confirm.h"
#include "features/camera_census.h"
#include "features/red/camera_net.h"

// Camera Census module (Lane 3) — registry adapter for the census hub
// screen (S20) and the Camera Posture screen (S21). Replaces the
// kCoreModule planned tile {"Camera Census", "planned", ..., order 20}
// in ui.cpp — Lane 5 removes that line; this module's tile carries the
// same name/grid/order so the slot is unchanged.
//
// Screens are built with plain LVGL calls (the shared ui_style helpers
// were still being extracted by Lane 5 when this landed). Back from
// the hub returns to the screen the tile was tapped on, captured in
// the tile callback — module screens own their back target per
// docs/FEATURE-MODULE-INTERFACE.md §2.
//
// Safety lines wired here: running the census is a hold-to-confirm
// Red action; posture's active checks sit behind a second
// hold-to-confirm that IS the inventory confirmation ("confirm mine"),
// and the default-credential step is a third, separate hold — and the
// runner enforces credentials-tried-once underneath it (FT-35/FT-36).

namespace {

lv_obj_t *scr_camera = nullptr;
lv_obj_t *scr_posture = nullptr;
lv_obj_t *g_return_scr = nullptr;
lv_obj_t *census_status = nullptr;
lv_obj_t *census_list = nullptr;
lv_obj_t *posture_title = nullptr;
lv_obj_t *posture_body = nullptr;

std::size_t g_selected = 0;
std::vector<std::string> g_inventory;  // dedupe keys the user confirmed
bool g_creds_ran = false;
bool g_creds_pending = false;
CheckOutcome g_creds_outcome = CheckOutcome::kNotChecked;
CameraNetState g_last_state = CameraNetState::kIdle;
bool g_posture_dirty = false;
bool g_census_dirty = false;

lv_color_t C(uint32_t hex) { return lv_color_hex(hex); }

void style_screen(lv_obj_t *scr) {
    lv_obj_set_style_bg_color(scr, C(0x10141B), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(scr, C(0xE8ECF1), 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
}

lv_obj_t *make_back(lv_obj_t *scr, lv_event_cb_t cb) {
    lv_obj_t *btn = lv_btn_create(scr);
    lv_obj_set_size(btn, 64, 30);
    lv_obj_set_pos(btn, 8, 8);
    lv_obj_set_style_bg_color(btn, C(0x232A36), 0);
    lv_obj_set_style_radius(btn, 7, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *l = lv_label_create(btn);
    lv_label_set_text(l, "Back");
    lv_obj_set_style_text_color(l, C(0xE8ECF1), 0);
    lv_obj_center(l);
    return btn;
}

lv_obj_t *make_title(lv_obj_t *scr, const char *text) {
    lv_obj_t *t = lv_label_create(scr);
    lv_label_set_text(t, text);
    lv_obj_set_style_text_font(t, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(t, C(0xEF4444), 0);
    lv_obj_set_pos(t, 84, 12);
    return t;
}

bool inventoried(const CensusCamera &cam) {
    const std::string key = census_dedupe_key(cam.device, cam.mac);
    for (const auto &k : g_inventory)
        if (k == key) return true;
    return false;
}

void refresh_census_list() {
    if (census_list == nullptr) return;
    lv_obj_clean(census_list);
    auto cams = camera_net_cameras();
    char buf[128];
    for (std::size_t i = 0; i < cams.size() && i < 32; ++i) {
        const CensusCamera &c = cams[i];
        const std::string ip = c.ips.empty() ? url_host(c.device.xaddr) : c.ips[0];
        std::snprintf(buf, sizeof(buf), "%s\n%s",
                      c.device.name.empty() ? "ONVIF camera" : c.device.name.c_str(),
                      ip.c_str());
        lv_obj_t *btn = lv_list_add_btn(census_list, nullptr, buf);
        lv_obj_set_style_text_font(btn, &lv_font_montserrat_14, 0);
        lv_obj_add_event_cb(
            btn,
            [](lv_event_t *e) {
                g_selected = reinterpret_cast<std::size_t>(
                    lv_event_get_user_data(e));
                g_posture_dirty = true;
                lv_scr_load(scr_posture);
            },
            LV_EVENT_CLICKED, reinterpret_cast<void *>(i));
    }
    if (census_status != nullptr) {
        switch (camera_net_state()) {
            case CameraNetState::kRunning:
                lv_label_set_text(census_status, "collecting (10 s window)...");
                break;
            case CameraNetState::kNoWifi:
                lv_label_set_text(census_status,
                                  "not joined to a network - join Wi-Fi first");
                break;
            case CameraNetState::kDone:
                std::snprintf(buf, sizeof(buf), "%u camera(s) found",
                              static_cast<unsigned>(cams.size()));
                lv_label_set_text(census_status, buf);
                break;
            case CameraNetState::kIdle:
                lv_label_set_text(census_status, "hold the button to run a census");
                break;
        }
    }
}

const char *outcome_word(CheckOutcome o) {
    switch (o) {
        case CheckOutcome::kPass: return "PASS";
        case CheckOutcome::kFail: return "FAIL";
        case CheckOutcome::kNote: return "note";
        case CheckOutcome::kNotChecked: return "not checked";
    }
    return "?";
}

void refresh_posture() {
    if (posture_body == nullptr) return;
    auto cams = camera_net_cameras();
    if (g_selected >= cams.size()) {
        lv_label_set_text(posture_body, "camera no longer in the census");
        return;
    }
    const CensusCamera &cam = cams[g_selected];
    if (posture_title != nullptr) {
        lv_label_set_text(posture_title,
                          cam.device.name.empty() ? "Camera Posture"
                                                  : cam.device.name.c_str());
    }
    std::string body;
    const std::string ip = cam.ips.empty() ? url_host(cam.device.xaddr) : cam.ips[0];
    body += ip + "\n";
    if (!inventoried(cam)) {
        body += "Not confirmed as yours.\nHold the confirm button to\n"
                "confirm it is yours and run\nthe posture checks.";
        lv_label_set_text(posture_body, body.c_str());
        return;
    }
    if (camera_net_state() == CameraNetState::kRunning) {
        body += "posture checks running...";
        lv_label_set_text(posture_body, body.c_str());
        return;
    }
    PostureInput in = camera_net_posture_input();
    if (g_creds_ran) {
        in.outcome[static_cast<std::size_t>(PostureCheck::kDefaultCreds)] =
            g_creds_outcome;
    }
    static const char *kNames[] = {
        "Unauthenticated RTSP", "Default credentials", "ONVIF anonymous",
        "UPnP exposure", "Device info exposed", "Stale firmware",
        "Clock skew", "Cloud relay (P2P)",
    };
    for (std::size_t i = 0; i < static_cast<std::size_t>(PostureCheck::kCount); ++i) {
        body += kNames[i];
        body += ": ";
        body += outcome_word(in.outcome[i]);
        body += "\n";
    }
    PostureGrade g = grade_camera_posture(in);
    body += "Grade: " + g.display();
    OnvifDeviceInfo info = camera_net_posture_info();
    if (!info.manufacturer.empty() || !info.model.empty()) {
        body += "\nExposed: " + info.manufacturer + " " + info.model +
                " fw " + info.firmware;
    }
    if (!cam.stream_uris.empty()) {
        body += "\nStream: " + cam.stream_uris.front();
    }
    lv_label_set_text(posture_body, body.c_str());
}

void back_to_grid_cb(lv_event_t *) {
    if (g_return_scr != nullptr) lv_scr_load(g_return_scr);
}
void back_to_census_cb(lv_event_t *) { lv_scr_load(scr_camera); }

void run_census_confirmed() {
    camera_net_start_census();
    g_census_dirty = true;
}

void run_posture_confirmed() {
    auto cams = camera_net_cameras();
    if (g_selected >= cams.size()) return;
    const std::string key =
        census_dedupe_key(cams[g_selected].device, cams[g_selected].mac);
    bool known = false;
    for (const auto &k : g_inventory) known = known || k == key;
    if (!known && !key.empty()) g_inventory.push_back(key);
    g_creds_ran = false;
    g_creds_pending = false;
    camera_net_start_posture(g_selected);
    g_posture_dirty = true;
}

void run_creds_confirmed() {
    auto cams = camera_net_cameras();
    if (g_selected >= cams.size()) return;
    // FT-36: the credential step is unreachable for a camera the user
    // has not confirmed as theirs.
    if (!inventoried(cams[g_selected])) return;
    if (camera_net_start_creds(g_selected)) g_creds_pending = true;
}

void camera_poll_cb(lv_timer_t *) {
    const CameraNetState now = camera_net_state();
    if (g_creds_pending && now == CameraNetState::kDone) {
        // A creds run just finished; fold its outcome into the grade.
        g_creds_outcome = camera_net_creds_outcome();
        g_creds_ran = true;
        g_creds_pending = false;
        g_posture_dirty = true;
    }
    if (lv_scr_act() == scr_camera) {
        if (g_census_dirty || now != g_last_state ||
            now == CameraNetState::kRunning) {
            g_census_dirty = false;
            refresh_census_list();
        }
    } else if (lv_scr_act() == scr_posture) {
        if (g_posture_dirty || now != g_last_state) {
            g_posture_dirty = false;
            refresh_posture();
        }
    }
    g_last_state = now;
}

void camera_tile_cb(lv_event_t *) {
    g_return_scr = lv_scr_act();
    lv_scr_load(scr_camera);
    refresh_census_list();
}

void build_camera_screen() {
    scr_camera = lv_obj_create(nullptr);
    style_screen(scr_camera);
    make_back(scr_camera, back_to_grid_cb);
    make_title(scr_camera, "Camera Census");

    census_status = lv_label_create(scr_camera);
    lv_label_set_text(census_status, "hold the button to run a census");
    lv_obj_set_style_text_color(census_status, C(0x8B94A3), 0);
    lv_obj_set_style_text_font(census_status, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(census_status, 10, 50);
    lv_obj_set_width(census_status, 220);
    lv_label_set_long_mode(census_status, LV_LABEL_LONG_WRAP);

    lv_obj_t *hold = hold_confirm_create(scr_camera, "HOLD: Run Census", 1200,
                                         run_census_confirmed);
    lv_obj_set_size(hold, 220, 52);
    lv_obj_set_pos(hold, 10, 78);

    census_list = lv_list_create(scr_camera);
    lv_obj_set_size(census_list, lv_pct(100), 178);
    lv_obj_set_y(census_list, 138);
    lv_obj_set_style_bg_opa(census_list, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(census_list, 0, 0);
}

void build_posture_screen() {
    scr_posture = lv_obj_create(nullptr);
    style_screen(scr_posture);
    make_back(scr_posture, back_to_census_cb);
    posture_title = make_title(scr_posture, "Camera Posture");

    posture_body = lv_label_create(scr_posture);
    lv_label_set_text(posture_body, "");
    lv_obj_set_style_text_font(posture_body, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(posture_body, C(0xE8ECF1), 0);
    lv_obj_set_pos(posture_body, 10, 48);
    lv_obj_set_width(posture_body, 220);
    lv_label_set_long_mode(posture_body, LV_LABEL_LONG_WRAP);

    lv_obj_t *hold = hold_confirm_create(
        scr_posture, "HOLD: confirm mine + run posture", 1200,
        run_posture_confirmed);
    lv_obj_set_size(hold, 220, 48);
    lv_obj_set_pos(hold, 10, 216);

    lv_obj_t *creds = hold_confirm_create(
        scr_posture, "HOLD: default credentials (once each)", 1200,
        run_creds_confirmed);
    lv_obj_set_size(creds, 220, 48);
    lv_obj_set_pos(creds, 10, 268);
}

const FeatureTile kTiles[] = {
    {"Camera Census", "working", camera_tile_cb, false, FEATURE_GRID_RED, 20},
};
const ScreenDef kScreens[] = {
    {"camera_census", &scr_camera, build_camera_screen},
    {"camera_posture", &scr_posture, build_posture_screen},
};
const PollDef kPolls[] = {
    {"camera_census", camera_poll_cb, 500},
};
const FeatureModule kCameraCensusModule = {
    "camera_census", kTiles, CTF_ARRAY_LEN(kTiles),
    kScreens, CTF_ARRAY_LEN(kScreens),
    kPolls, CTF_ARRAY_LEN(kPolls),
    nullptr, 0, nullptr, 0,
};
CTF_REGISTER_MODULE(kCameraCensusModule);

} // namespace
