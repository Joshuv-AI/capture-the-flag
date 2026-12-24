#pragma once

// On-device dashboard connect screen (Wave 2-A, Dec 24, 2026).
// Registered by dashboard_module.cpp as screen "dash_connect".
//
// What it shows (SPEC-LOCKED dashboard requirement 1, Dec 24
// 5:07-5:08 AM ET — the Bitcoin-miner model: the address is ON the
// device):
//   * a QR code encoding the dashboard URL (dash_qr.cpp), and
//   * the plain local URL printed under it, big enough to type.
// Scan or type -> dashboard opens -> configure everything there.
//
// The screen renders whatever dash_dashboard_url() currently holds
// and re-renders when the URL changes (the module poll calls
// dash_connect_poll). Before the transport has an address the screen
// says so in plain words instead of showing a stale or invented URL.

#include <lvgl.h>

namespace ctf {
namespace dash {

extern lv_obj_t *scr_dash_connect;

void dash_connect_build();
void dash_connect_poll(lv_timer_t *timer);

}  // namespace dash
}  // namespace ctf
