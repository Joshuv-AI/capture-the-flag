// M259-M262 ESP-NOW radio glue — device side. See tools_espnow_device.h.
// Not part of any host build (host suites exercise the framing layer).
#include "tools_espnow_device.h"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include <cstring>

namespace ctf {
namespace {

constexpr std::size_t kQueueDepth = 8;
EspNowFrame g_queue[kQueueDepth];
std::size_t g_q_head = 0, g_q_tail = 0;
uint32_t g_dropped = 0;
bool g_running = false;
SemaphoreHandle_t g_mutex = nullptr;
const uint8_t kBroadcast[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

void on_recv(const esp_now_recv_info_t *, const uint8_t *data, int len) {
    if (data == nullptr || len <= 0) return;
    EspNowFrame f;
    if (!espnow_frame_decode(data, static_cast<std::size_t>(len), f)) {
        ++g_dropped;
        return;
    }
    if (xSemaphoreTake(g_mutex, 0) != pdTRUE) { ++g_dropped; return; }
    std::size_t next = (g_q_tail + 1) % kQueueDepth;
    if (next == g_q_head) { ++g_dropped; }
    else { g_queue[g_q_tail] = f; g_q_tail = next; }
    xSemaphoreGive(g_mutex);
}

} // namespace

bool espnow_device_start() {
    if (g_running) return true;
    if (g_mutex == nullptr) g_mutex = xSemaphoreCreateMutex();
    WiFi.mode(WIFI_STA);
    if (esp_now_init() != ESP_OK) return false;
    esp_now_peer_info_t peer = {};
    std::memcpy(peer.peer_addr, kBroadcast, 6);
    peer.channel = 0;
    peer.encrypt = false;
    if (esp_now_add_peer(&peer) != ESP_OK && !esp_now_is_peer_exist(kBroadcast)) {
        esp_now_deinit();
        return false;
    }
    esp_now_register_recv_cb(on_recv);
    g_running = true;
    return true;
}

void espnow_device_stop() {
    if (!g_running) return;
    esp_now_unregister_recv_cb();
    esp_now_deinit();
    g_running = false;
}

bool espnow_device_running() { return g_running; }

bool espnow_device_send(const EspNowFrame &frame) {
    if (!g_running) return false;
    std::vector<uint8_t> wire = espnow_frame_encode(frame);
    if (wire.empty() || wire.size() > 250) return false;
    return esp_now_send(kBroadcast, wire.data(), wire.size()) == ESP_OK;
}

bool espnow_device_poll(EspNowFrame &out) {
    if (g_mutex == nullptr) return false;
    xSemaphoreTake(g_mutex, portMAX_DELAY);
    bool have = g_q_head != g_q_tail;
    if (have) { out = g_queue[g_q_head]; g_q_head = (g_q_head + 1) % kQueueDepth; }
    xSemaphoreGive(g_mutex);
    return have;
}

uint32_t espnow_device_dropped() { return g_dropped; }

} // namespace ctf
