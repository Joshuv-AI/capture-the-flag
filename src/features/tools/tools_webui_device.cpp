// M253 WebUI socket task — device glue. See tools_webui_device.h.
// Not part of any host build (host suites exercise webui_route only).
#include "tools_webui_device.h"

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiServer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <cstring>

#include "tools_residual.h"

namespace ctf {
namespace {

WebUiDeviceState g_state = WebUiDeviceState::kStopped;
bool g_mirroring = false;
uint32_t g_served = 0;
TaskHandle_t g_task = nullptr;

void webui_task(void *) {
    if (WiFi.status() != WL_CONNECTED) {
        g_state = WebUiDeviceState::kNoWifi;
        g_task = nullptr;
        vTaskDelete(nullptr);
        return;
    }
    WiFiServer server(80);
    server.begin();
    g_state = WebUiDeviceState::kServing;
    for (;;) {
        WiFiClient client = server.available();
        if (!client) { vTaskDelay(pdMS_TO_TICKS(10)); continue; }
        uint32_t deadline = millis() + 2000;
        while (!client.available() && millis() < deadline) vTaskDelay(pdMS_TO_TICKS(5));
        String line = client.readStringUntil('\n');
        // Drain remaining headers (we route on the request line only).
        while (client.available()) {
            String h = client.readStringUntil('\n');
            if (h.length() <= 1) break;
        }
        char method[8] = {0};
        char path[128] = {0};
        std::sscanf(line.c_str(), "%7s %127s", method, path);
        WebResponse r = webui_route(method, path, g_mirroring);
        client.printf("HTTP/1.1 %d\r\nContent-Type: %s\r\nContent-Length: %u\r\nConnection: close\r\n\r\n",
                      r.status, r.content_type.c_str(),
                      static_cast<unsigned>(r.body.size()));
        client.print(r.body.c_str());
        client.stop();
        ++g_served;
    }
}

} // namespace

bool webui_device_start(bool mirroring) {
    if (g_task != nullptr) return false;
    g_mirroring = mirroring;
    g_state = WebUiDeviceState::kServing;
    return xTaskCreatePinnedToCore(webui_task, "webui", 6144, nullptr, 1,
                                   &g_task, 0) == pdPASS;
}
void webui_device_stop() {
    if (g_task != nullptr) { vTaskDelete(g_task); g_task = nullptr; }
    g_state = WebUiDeviceState::kStopped;
}
WebUiDeviceState webui_device_state() { return g_state; }
uint32_t webui_device_requests_served() { return g_served; }

} // namespace ctf
