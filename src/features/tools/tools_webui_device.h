#pragma once

// M253 WebUI HTTP socket task — device glue (Lane 7, Dec 24, 2026).
//
// tools_residual.cpp shipped the serving/route layer (webui_route);
// this is the missing socket half: a FreeRTOS task owning a TCP
// listener on port 80 that parses the request line, dispatches to
// webui_route, and writes the HTTP response. Wi-Fi association itself
// is the caller's job (the WebUI screen starts this only once the
// device has an IP); the task reports kNoWifi honestly instead of
// pretending to serve. Real-socket behavior is bench-owed (it was
// already listed bench-owed in COMPLETION-2026-12-23.md).

#include <cstdint>

namespace ctf {

enum class WebUiDeviceState : uint8_t { kStopped, kNoWifi, kServing, kError };

bool webui_device_start(bool mirroring);  // false if already running
void webui_device_stop();
WebUiDeviceState webui_device_state();
uint32_t webui_device_requests_served();

} // namespace ctf
