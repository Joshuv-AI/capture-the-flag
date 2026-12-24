#pragma once

// Dashboard transport state + service tick.
//
// Requirement 1's mechanism is a USB network gadget (TinyUSB NCM):
// every OS ships an NCM/ECM host driver, so the device shows up as a
// network interface with the dashboard served from the device — zero
// install, no account, offline, identical on Windows/Mac/Linux, at
// most one click (the OS network notification / browser bookmark;
// zero-click auto-open is not achievable on modern OSes and is not
// promised — SPEC-LOCKED requirement 1).
//
// That mechanism needs native USB. Boards without it (board #1, the
// CYD — its USB is a UART bridge) cannot present a network gadget;
// on those boards the transport reports itself unavailable by name
// and the dashboard logic still builds and is host-tested. The IDF
// gadget glue lives in dash_server_idf.cpp behind
// CTF_DASH_IDF_TRANSPORT, enabled per-env when a native-USB board's
// build is wired.

namespace ctf {
namespace dash {

// Starts the transport on first call; later calls are no-ops. Called
// from the module's registry poll — never blocks.
void dash_service_tick();

// "usb-ncm" when the gadget is up, "unavailable:<reason>" otherwise.
const char *dash_transport_state();

} // namespace dash
} // namespace ctf
