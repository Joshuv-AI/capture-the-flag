// Dashboard module adapter: the dashboard is a service, not a grid
// feature — it registers no tiles. Its registry hooks are polls
// (the first tick starts the board's active transport — see
// dash_server.h; the connect screen refreshes beside it) plus the
// one connect screen (QR + printed URL, dash_connect_screen.h).
// Starting from a poll keeps main.cpp and ui.cpp untouched, per the
// feature-module contract.

#include <lvgl.h>

#include "app/feature_registry.h"
#include "features/dashboard/dash_connect_screen.h"
#include "features/dashboard/dash_server.h"

namespace {

void dash_poll(lv_timer_t *) { ctf::dash::dash_service_tick(); }

const PollDef kDashPolls[] = {
    {"dashboard.transport", dash_poll, 1000},
    {"dashboard.connect_screen", ctf::dash::dash_connect_poll, 1000},
};

const ScreenDef kDashScreens[] = {
    {"dash_connect", &ctf::dash::scr_dash_connect,
     ctf::dash::dash_connect_build},
};

const FeatureModule kDashboardModule = {
    "dashboard",
    nullptr, 0,  // tiles
    kDashScreens, CTF_ARRAY_LEN(kDashScreens),  // screens
    kDashPolls, CTF_ARRAY_LEN(kDashPolls),
    nullptr, 0,  // feed sources
    nullptr, 0,  // settings
};

} // namespace

CTF_REGISTER_MODULE(kDashboardModule);
