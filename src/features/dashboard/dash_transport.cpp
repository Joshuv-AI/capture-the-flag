#include "features/dashboard/dash_transport.h"

#include "boards/board_config.h"

namespace ctf {
namespace dash {

const char *const kUsbDashboardUrl = "http://192.168.7.1/";

DashTransport dash_select_transport(bool board_has_native_usb) {
    return board_has_native_usb ? DashTransport::kUsbNcm
                                : DashTransport::kWifi;
}

const char *dash_transport_name(DashTransport t) {
    return t == DashTransport::kUsbNcm ? "usb-ncm" : "wifi";
}

DashTransport dash_active_transport() {
    return dash_select_transport(BOARD_HAS_NATIVE_USB != 0);
}

std::string dash_build_url(const std::string &ipv4, uint16_t port) {
    // Strict dotted quad: exactly four decimal octets, digits only,
    // each 0-255, no empty octet, no leading '+'/' ' tricks.
    int octets = 0;
    std::size_t i = 0;
    while (i <= ipv4.size()) {
        std::size_t dot = ipv4.find('.', i);
        std::string part = ipv4.substr(
            i, dot == std::string::npos ? std::string::npos : dot - i);
        if (part.empty() || part.size() > 3) return "";
        int value = 0;
        for (char c : part) {
            if (c < '0' || c > '9') return "";
            value = value * 10 + (c - '0');
        }
        if (value > 255) return "";
        // Reject leading zeros ("010") — ambiguous (octal in some
        // parsers) and never what WiFi.localIP() prints.
        if (part.size() > 1 && part[0] == '0') return "";
        ++octets;
        if (dot == std::string::npos) break;
        i = dot + 1;
    }
    if (octets != 4) return "";
    std::string url = "http://" + ipv4;
    if (port != 80) {
        url += ":";
        url += std::to_string(port);
    }
    url += "/";
    return url;
}

namespace {
std::string g_url;
}  // namespace

const std::string &dash_dashboard_url() { return g_url; }
void dash_set_dashboard_url(const std::string &url) { g_url = url; }

}  // namespace dash
}  // namespace ctf
