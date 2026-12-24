// Wi-Fi transport for the companion dashboard — board #1's route
// (Wave 2-A, Dec 24, 2026). Built on Lane 7's M253 WebUI socket base
// (tools_webui_device.cpp): the same FreeRTOS task owning a TCP
// listener on port 80, the same honest kNoWifi state when the device
// has no association. The difference is the route layer: where M253
// dispatches to webui_route, this task dispatches the FULL request
// (headers + body) through the dashboard's wire layer
// (dash_parse_request) into the transport-independent router
// (dash_handle_request), so the Wi-Fi dashboard is byte-for-byte the
// same dashboard the USB route serves — same page, same API.
//
// Compiled only when an env defines CTF_DASH_WIFI_TRANSPORT (a
// no-native-USB board env, board #1 first). NOT compile-verified in
// this lane: no PlatformIO/Arduino toolchain was available on the
// build VM — the router, wire layer, URL/QR/clock logic are all
// host-tested, and this file is the thin socket glue that remains
// bench-owed, exactly like the M253 base it follows (its own header
// already lists real-socket behavior as bench-owed).
//
// Wi-Fi association itself is the caller's job (the platform Wi-Fi
// state owns credentials/joining); this task starts once, and if the
// device has no IP yet it reports kNoWifi honestly instead of
// pretending to serve. The dashboard URL is published via
// dash_set_dashboard_url() the moment the listener is up — that is
// what the connect screen renders as QR + printed address.

#ifdef CTF_DASH_WIFI_TRANSPORT

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiServer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <string>

#include "features/dashboard/dash_api.h"
#include "features/dashboard/dash_http.h"
#include "features/dashboard/dash_server.h"
#include "features/dashboard/dash_transport.h"

namespace ctf {
namespace dash {
namespace {

enum class WifiState : uint8_t { kStopped, kNoWifi, kServing };
WifiState g_state = WifiState::kStopped;
TaskHandle_t g_task = nullptr;

void dash_wifi_task(void *) {
    if (WiFi.status() != WL_CONNECTED) {
        g_state = WifiState::kNoWifi;
        g_task = nullptr;
        vTaskDelete(nullptr);
        return;
    }
    WiFiServer server(80);
    server.begin();
    g_state = WifiState::kServing;
    dash_set_dashboard_url(dash_build_url(WiFi.localIP().toString().c_str()));
    for (;;) {
        WiFiClient client = server.available();
        if (!client) {
            vTaskDelay(pdMS_TO_TICKS(10));
            continue;
        }
        uint32_t deadline = millis() + 3000;
        std::string raw;
        // Read the head, then exactly Content-Length body bytes —
        // dash_parse_request wants the whole request in one buffer.
        std::size_t body_at = std::string::npos;
        std::size_t need = 0;
        while (millis() < deadline) {
            while (client.available()) {
                char c = static_cast<char>(client.read());
                raw += c;
                if (body_at == std::string::npos &&
                    raw.size() >= 4 &&
                    raw.compare(raw.size() - 4, 4, "\r\n\r\n") == 0) {
                    body_at = raw.size();
                    // Find Content-Length (case-insensitive enough for
                    // the browsers/agent clients this serves).
                    std::string head = raw.substr(0, body_at);
                    std::size_t cl = head.find("Content-Length:");
                    if (cl == std::string::npos)
                        cl = head.find("content-length:");
                    need = cl == std::string::npos
                               ? 0
                               : static_cast<std::size_t>(std::atoi(
                                     head.c_str() + cl + 15));
                }
                if (body_at != std::string::npos &&
                    raw.size() >= body_at + need)
                    break;
            }
            if (body_at != std::string::npos && raw.size() >= body_at + need)
                break;
            vTaskDelay(pdMS_TO_TICKS(5));
        }
        HttpRequest req;
        HttpResponse resp;
        if (dash_parse_request(raw.data(), raw.size(), req)) {
            resp = dash_handle_request(req);
        } else {
            resp.status = 400;
            resp.content_type = "application/json";
            resp.body = "{\"error\":\"malformed request\"}";
        }
        std::string wire = dash_serialize_response(resp);
        client.write(reinterpret_cast<const uint8_t *>(wire.data()),
                     wire.size());
        client.stop();
    }
}

}  // namespace

void dash_wifi_transport_start() {
    if (g_task != nullptr) return;
    g_state = WifiState::kServing;
    xTaskCreatePinnedToCore(dash_wifi_task, "dashwifi", 8192, nullptr, 1,
                            &g_task, 0);
}

const char *dash_wifi_transport_state() {
    switch (g_state) {
        case WifiState::kServing: return "wifi";
        case WifiState::kNoWifi: return "unavailable:no-wifi-association";
        default: return "unavailable:wifi-transport-not-started";
    }
}

}  // namespace dash
}  // namespace ctf

#endif  // CTF_DASH_WIFI_TRANSPORT
