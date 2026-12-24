#pragma once

// Dashboard transport state + service tick — MULTI-TRANSPORT
// (Joshua, Dec 24, 2026, 5:08 AM ET; dash_transport.h has the
// selection rule).
//
//   * Native-USB boards: Lane 3's TinyUSB NCM gadget — the device
//     shows up as a network interface, zero install, identical on
//     Windows/Mac/Linux (dash_server_idf.cpp, CTF_DASH_IDF_TRANSPORT).
//   * Boards without native USB (board #1, the CYD): Wi-Fi serving
//     on Lane 7's M253 WebUI socket base — a FreeRTOS TCP listener
//     over the same route layer (dash_server_wifi.cpp,
//     CTF_DASH_WIFI_TRANSPORT); the device screen shows a QR code +
//     the plain local URL (dash_connect_screen.cpp).
//
// Both paths serve the identical transport-independent router
// (dash_api.cpp): same UI/theme, trio, timeline, live view, control
// room, tuning surface. Neither path is dead code; the per-board
// capability flags pick the active one (dash_transport.h).

namespace ctf {
namespace dash {

// Starts the board's active transport on first call; later calls are
// no-ops. Called from the module's registry poll — never blocks.
void dash_service_tick();

// Active transport state: "usb-ncm" / "wifi" when serving, or
// "unavailable:<reason>" naming exactly what is missing.
const char *dash_transport_state();

}  // namespace dash
}  // namespace ctf
