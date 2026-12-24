#include "features/dashboard/dash_server.h"

#include "boards/board_config.h"

namespace ctf {
namespace dash {

#if defined(CTF_DASH_IDF_TRANSPORT)
// Implemented in dash_server_idf.cpp.
void dash_idf_transport_start();
const char *dash_idf_transport_state();
#endif

void dash_service_tick() {
#if defined(CTF_DASH_IDF_TRANSPORT)
    static bool started = false;
    if (!started) {
        started = true;
        dash_idf_transport_start();
    }
#endif
    // Without the IDF transport there is nothing to start: the state
    // string below is the honest answer, surfaced in build logs.
}

const char *dash_transport_state() {
#if defined(CTF_DASH_IDF_TRANSPORT)
    return dash_idf_transport_state();
#elif BOARD_HAS_NATIVE_USB
    return "unavailable:idf-transport-not-enabled-for-this-env";
#else
    return "unavailable:board-has-no-native-usb";
#endif
}

} // namespace dash
} // namespace ctf
