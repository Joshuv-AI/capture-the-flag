#include "features/scan/ble_scan.h"

#include <Arduino.h>
#include <BLE.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

#include <cstdio>
#include <cstring>

#include "core/baseline.h"
#include "core/scan_schedule.h"
#include "features/scan/fingerprints.h"

// Device BLE producer. Scan model ported from ESP32Marauder's
// Bluetooth Sniffer (M135 winner, MIT): passive scan, per-advert
// callback, results accumulated in a list the UI drains — here a
// FreeRTOS queue of ScanResult, mirroring scan_core.cpp so the feed
// treats every radio identically. Classification is ours/GhostESP's
// table (fingerprints.cpp), not Marauder's display code.

namespace {

QueueHandle_t g_results = nullptr;
BleObserveStats g_stats{};
bool g_seen[256];  // first-sighting set, hashed by MAC (session scope)

// Extract a 16-bit UUID from a BLEUUID in the Bluetooth base-UUID
// short form ("0000XXXX-0000-1000-8000-00805f9b34fb"); 0 otherwise.
// Pack v1 matches 16-bit UUIDs only.
uint16_t uuid16_of(const BLEUUID &u) {
    const String s = u.toString();
    if (s.length() != 36) return 0;
    if (s.substring(0, 4) != "0000") return 0;
    if (s.substring(8) != "-0000-1000-8000-00805f9b34fb") return 0;
    unsigned v = 0;
    std::sscanf(s.c_str() + 4, "%4x", &v);
    return static_cast<uint16_t>(v);
}

uint8_t mac_hash(const uint8_t mac[6]) {
    uint8_t h = 0;
    for (int i = 0; i < 6; ++i) h = static_cast<uint8_t>(h * 31 + mac[i]);
    return h;
}

void on_advert(BLEAdvertisedDevice dev) {
    ++g_stats.adverts_seen;
    BleAdvert adv{};
    const String addr = dev.getAddress().toString();
    // BTAddress string is MSB-first "AA:BB:CC:DD:EE:FF".
    unsigned b[6];
    if (std::sscanf(addr.c_str(), "%x:%x:%x:%x:%x:%x", &b[0], &b[1], &b[2],
                    &b[3], &b[4], &b[5]) == 6) {
        for (int i = 0; i < 6; ++i) adv.mac[i] = static_cast<uint8_t>(b[i]);
    }
    adv.random_addr = (adv.mac[0] & 0xC0) == 0x40;
    const String name = dev.getName();
    std::strncpy(adv.name, name.c_str(), sizeof(adv.name) - 1);
    adv.rssi = dev.getRSSI();
    if (dev.haveManufacturerData()) {
        std::size_t len = 0;
        const uint8_t *mfr = dev.getManufacturerData(&len);
        adv.has_company = true;
        adv.company_id = dev.getManufacturerCompanyId();
        if (mfr != nullptr && len >= 2) {
            adv.mfr = mfr + 2;
            adv.mfr_len = len - 2;
        }
    }
    const std::size_t nu = dev.getServiceUUIDCount();
    for (std::size_t i = 0; i < nu && adv.service_uuid_count < 8; ++i) {
        const BLEUUID u = dev.getServiceUUID(i);
        // 16-bit UUIDs only in the pack v1; 128-bit service UUIDs are
        // counted in the detail summary, not matched.
        const uint16_t u16 = uuid16_of(u);
        if (u16 != 0) adv.service_uuids[adv.service_uuid_count++] = u16;
    }
    for (std::size_t i = 0; i < dev.getServiceDataCount(); ++i) {
        const uint16_t u16 = uuid16_of(dev.getServiceDataUUID(i));
        if (u16 != 0) adv.service_data_uuid = u16;
    }

    uint8_t uuid[16];
    uint16_t major = 0, minor = 0;
    if (ble_parse_ibeacon(adv, uuid, &major, &minor)) {
        ++g_stats.ibeacon_seen;
        g_stats.last_ibeacon_major = major;
        g_stats.last_ibeacon_minor = minor;
    }

    uint8_t confidence = 0;
    const Fingerprint *fp = fingerprint_match_ble(adv, &confidence);
    const int verdict = fingerprint_verdict(fp, confidence);

    ScanResult r{};
    r.radio = SCAN_RADIO_BLE;
    r.rssi = adv.rssi;
    r.channel = 0;
    r.last_seen_ms = millis();
    std::snprintf(r.bssid, sizeof(r.bssid), "%02X:%02X:%02X:%02X:%02X:%02X",
                  adv.mac[0], adv.mac[1], adv.mac[2], adv.mac[3], adv.mac[4],
                  adv.mac[5]);
    const uint8_t h = mac_hash(adv.mac);
    const bool first = !g_seen[h];
    g_seen[h] = true;
    if (first) ++g_stats.distinct_devices;
    if (fp != nullptr && verdict > 0) {
        ++g_stats.classified;
        std::strncpy(r.ssid, fp->display, sizeof(r.ssid) - 1);
        r.confidence = confidence;
        r.badge = verdict == 2 ? FEED_BADGE_ALERT
                               : (first ? FEED_BADGE_NEW : FEED_BADGE_KNOWN);
        std::snprintf(r.detail, sizeof(r.detail), "BLE - %s",
                      fp_category_name(fp->category));
    } else {
        std::strncpy(r.ssid, adv.name[0] != '\0' ? adv.name : "(unknown BLE)",
                     sizeof(r.ssid) - 1);
        r.badge = first ? FEED_BADGE_NEW : FEED_BADGE_KNOWN;
        if (adv.random_addr) {
            std::snprintf(r.detail, sizeof(r.detail), "BLE - randomized MAC");
        } else if (adv.service_uuid_count > 0) {
            std::snprintf(r.detail, sizeof(r.detail), "BLE - %u services",
                          static_cast<unsigned>(adv.service_uuid_count));
        } else {
            std::snprintf(r.detail, sizeof(r.detail), "BLE - no signature");
        }
    }
    if (g_results != nullptr) xQueueSend(g_results, &r, 0);
}

void ble_task(void *) {
    BLE.begin("ctf-ble-scan");
    BLEScan scan = BLE.getScan();
    scan.setActiveScan(false);  // passive: Blue detection transmits nothing
    scan.setInterval(100);      // 62.5 ms
    scan.setWindow(99);         // near-continuous within the window
    scan.setFilterDuplicates(false);
    scan.onResult(on_advert);
    const ScanSchedule &sched = scan_schedule_for(SCAN_MODE_NORMAL);
    for (;;) {
        scan.startBlocking(sched.ble_window_ms);
        scan.clearResults();
        vTaskDelay(pdMS_TO_TICKS(sched.ble_cycle_ms - sched.ble_window_ms));
    }
}

}  // namespace

void ble_scan_start() {
    g_results = xQueueCreate(32, sizeof(ScanResult));
    xTaskCreatePinnedToCore(ble_task, "ble_scan", 8192, nullptr, 1, nullptr, 0);
}

bool ble_scan_poll(ScanResult &out) {
    // Lazy start: the registry has no start hook and main.cpp (platform
    // lane) starts only the Wi-Fi core, so the first feed drain starts
    // the BLE producer task. Polls run on the UI core; task creation
    // from here is one-shot and non-blocking.
    if (g_results == nullptr) ble_scan_start();
    if (g_results == nullptr) return false;
    return xQueueReceive(g_results, &out, 0) == pdTRUE;
}

void ble_observe_stats(BleObserveStats &out) { out = g_stats; }
