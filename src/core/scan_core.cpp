#include "scan_core.h"

#include <WiFi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

static QueueHandle_t g_results = nullptr;
static constexpr uint32_t kScanIntervalMs = 8000;

static void scan_task(void *param) {
    (void)param;
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    for (;;) {
        const int count = WiFi.scanNetworks(/*async=*/false, /*show_hidden=*/true);
        if (count > 0 && g_results != nullptr) {
            for (int i = 0; i < count; ++i) {
                ScanResult r{};
                strlcpy(r.ssid, WiFi.SSID(i).c_str(), sizeof(r.ssid));
                if (r.ssid[0] == '\0') strlcpy(r.ssid, "(hidden)", sizeof(r.ssid));
                strlcpy(r.bssid, WiFi.BSSIDstr(i).c_str(), sizeof(r.bssid));
                r.rssi = static_cast<int8_t>(WiFi.RSSI(i));
                r.channel = static_cast<uint8_t>(WiFi.channel(i));
                r.open_network = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN);
                // Drop results rather than block if the UI is behind; the
                // next sweep re-reports everything still in range.
                xQueueSend(g_results, &r, 0);
            }
        }
        WiFi.scanDelete();
        vTaskDelay(pdMS_TO_TICKS(kScanIntervalMs));
    }
}

void scan_core_start() {
    g_results = xQueueCreate(32, sizeof(ScanResult));
    xTaskCreatePinnedToCore(scan_task, "scan", 6144, nullptr, 1, nullptr, 0);
}

bool scan_core_poll(ScanResult &out) {
    if (g_results == nullptr) return false;
    return xQueueReceive(g_results, &out, 0) == pdTRUE;
}
