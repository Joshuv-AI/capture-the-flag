#pragma once

// Dashboard transport selection — MULTI-TRANSPORT by board capability
// (Joshua, Dec 24, 2026, 5:08 AM ET correction; SPEC-LOCKED dashboard
// requirement 1 as rewritten on lane/four-additions-spec @ 847e2dc).
//
//   board HAS native USB  -> USB gadget (TinyUSB NCM, Lane 3's route;
//                            dashboard at the fixed gadget address)
//   board has NO native USB -> Wi-Fi serving (board #1, the CYD: the
//                            M253 WebUI socket base carries the same
//                            dashboard router; the device screen shows
//                            a QR code + the plain local URL)
//
// NEITHER path is dead code and neither is removed: the selection is
// a capability decision made per board from BOARD_HAS_NATIVE_USB,
// and both transports serve the identical transport-independent
// router (dash_api.cpp) — same UI, theme, trio, timeline, live view,
// control room and tuning surface on either route.

#include <cstdint>
#include <string>

namespace ctf {
namespace dash {

enum class DashTransport : uint8_t { kUsbNcm = 0, kWifi = 1 };

// The one selection rule, pure so host tests pin it: native USB wins
// where the board has it; every other board uses Wi-Fi.
DashTransport dash_select_transport(bool board_has_native_usb);

// "usb-ncm" / "wifi" — the names /api/state and the build log use.
const char *dash_transport_name(DashTransport t);

// The selection for THIS build (BOARD_HAS_NATIVE_USB from the board
// header), resolved at compile time by the board capability flags.
DashTransport dash_active_transport();

// Fixed dashboard address on the USB gadget link (Lane 3's static
// 192.168.7.1/24 — the same on every OS, no DHCP dependency).
extern const char *const kUsbDashboardUrl;  // "http://192.168.7.1/"

// Builds the dashboard URL for a dotted-quad IPv4 address as served
// on the local network ("http://192.168.1.40/"). Port 80 is omitted;
// any other port is appended. Returns "" for anything that is not a
// strict dotted quad (four decimal octets 0-255, nothing else) — the
// connect screen must never print or encode a malformed address.
std::string dash_build_url(const std::string &ipv4, uint16_t port = 80);

// The URL the connect screen currently shows/encodes. Device glue
// sets it when the active transport has an address (Wi-Fi association
// gives the local IP; the USB route sets the fixed gadget URL at
// transport start). Empty until then — the screen says so honestly.
const std::string &dash_dashboard_url();
void dash_set_dashboard_url(const std::string &url);

}  // namespace dash
}  // namespace ctf
