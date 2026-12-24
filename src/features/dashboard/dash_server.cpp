#include "features/dashboard/dash_server.h"

#include "boards/board_config.h"
#include "features/dashboard/dash_transport.h"

namespace ctf {
namespace dash {

#if defined(CTF_DASH_IDF_TRANSPORT)
// Implemented in dash_server_idf.cpp (TinyUSB NCM gadget).
void dash_idf_transport_start();
const char *dash_idf_transport_state();
#endif

#if defined(CTF_DASH_WIFI_TRANSPORT)
// Implemented in dash_server_wifi.cpp (M253 WebUI socket base).
void dash_wifi_transport_start();
const char *dash_wifi_transport_state();
#endif

void dash_service_tick() {
    static bool started = false;
    if (started) return;
    started = true;
    // Multi-transport selection by board capability (5:08 AM
    // correction): only the board's own route starts; the other
    // route stays in the tree for the boards that use it.
    switch (dash_active_transport()) {
        case DashTransport::kUsbNcm:
#if defined(CTF_DASH_IDF_TRANSPORT)
            dash_idf_transport_start();
            dash_set_dashboard_url(kUsbDashboardUrl);
#endif
            break;
        case DashTransport::kWifi:
#if defined(CTF_DASH_WIFI_TRANSPORT)
            dash_wifi_transport_start();
#endif
            break;
    }
    // Without the active transport's glue enabled for this env there
    // is nothing to start: dash_transport_state() below is the honest
    // answer, surfaced in /api/state and the build log.
}

const char *dash_transport_state() {
    switch (dash_active_transport()) {
        case DashTransport::kUsbNcm:
#if defined(CTF_DASH_IDF_TRANSPORT)
            return dash_idf_transport_state();
#else
            return "unavailable:idf-transport-not-enabled-for-this-env";
#endif
        case DashTransport::kWifi:
#if defined(CTF_DASH_WIFI_TRANSPORT)
            return dash_wifi_transport_state();
#else
            return "unavailable:wifi-socket-not-enabled-for-this-env";
#endif
    }
    return "unavailable:unknown-transport";
}

}  // namespace dash
}  // namespace ctf
