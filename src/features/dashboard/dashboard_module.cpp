// Dashboard module adapter: the dashboard is a service, not a grid
// feature — it registers no tiles or screens. Its one registry hook is
// a poll whose first tick starts the USB transport (see
// dash_server.h); starting it from a poll keeps main.cpp and ui.cpp
// untouched, per the feature-module contract.

#include <lvgl.h>

#include "app/feature_registry.h"
#include "features/dashboard/dash_server.h"

namespace {

void dash_poll(lv_timer_t *) { ctf::dash::dash_service_tick(); }

const PollDef kDashPolls[] = {
    {"dashboard.transport", dash_poll, 1000},
};

const FeatureModule kDashboardModule = {
    "dashboard",
    nullptr, 0,  // tiles
    nullptr, 0,  // screens
    kDashPolls, CTF_ARRAY_LEN(kDashPolls),
    nullptr, 0,  // feed sources
    nullptr, 0,  // settings
};

} // namespace

CTF_REGISTER_MODULE(kDashboardModule);
