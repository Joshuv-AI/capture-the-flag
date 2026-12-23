#include "attack.h"

#include <cstdio>
#include <cstring>

namespace {

constexpr std::size_t kAlertCap = 16;
constexpr std::size_t kSsidCap = 16;
constexpr std::size_t kDeauthCap = 8;

AttackAlert g_alerts[kAlertCap];
std::size_t g_head = 0, g_tail = 0;
uint32_t g_alert_count = 0;
uint8_t g_last_type = 0xFF;

struct DeauthTrack {
    char bssid[18];
    uint16_t count;
    uint32_t window_start_s;
    bool alerted;
};
DeauthTrack g_deauth[kDeauthCap];

struct SsidTrack {
    char ssid[33];
    char first_bssid[18];
    bool first_open;
    bool twin_alerted;
};
SsidTrack g_ssids[kSsidCap];
std::size_t g_ssid_count = 0;

uint16_t g_spam_count = 0;
uint32_t g_spam_window_s = 0;
bool g_spam_alerted = false;

struct PineTrack {
    char bssid[18];
    char ssids[4][33];
    std::size_t ssid_count;
    bool alerted;
};
PineTrack g_pine{};

void push_alert(uint8_t type, const char *subject, uint32_t now_s) {
    AttackAlert a{};
    a.type = type;
    std::snprintf(a.subject, sizeof(a.subject), "%s", subject);
    a.now_s = now_s;
    const std::size_t next = (g_head + 1) % kAlertCap;
    if (next != g_tail) {
        g_alerts[g_head] = a;
        g_head = next;
    }
    ++g_alert_count;
    g_last_type = type;
}

}  // namespace

void attack_reset() {
    g_head = g_tail = 0;
    g_alert_count = 0;
    g_last_type = 0xFF;
    std::memset(g_deauth, 0, sizeof(g_deauth));
    g_ssid_count = 0;
    g_spam_count = 0;
    g_spam_alerted = false;
    g_pine = PineTrack{};
}

void attack_observe_deauth(const char *bssid, uint32_t now_s) {
    DeauthTrack *slot = nullptr;
    for (auto &t : g_deauth) {
        if (std::strcmp(t.bssid, bssid) == 0) slot = &t;
        if (slot == nullptr && t.bssid[0] == '\0') slot = &t;
        if (slot != nullptr && std::strcmp(slot->bssid, bssid) == 0) break;
    }
    if (slot == nullptr) slot = &g_deauth[0];
    if (std::strcmp(slot->bssid, bssid) != 0) {
        std::snprintf(slot->bssid, sizeof(slot->bssid), "%s", bssid);
        slot->count = 0;
        slot->window_start_s = now_s;
        slot->alerted = false;
    }
    if (now_s - slot->window_start_s > kDeauthFloodWindowS) {
        slot->count = 0;
        slot->window_start_s = now_s;
        slot->alerted = false;
    }
    ++slot->count;
    if (slot->count >= kDeauthFloodCount && !slot->alerted) {
        slot->alerted = true;
        push_alert(ATK_DEAUTH_FLOOD, bssid, now_s);
    }
}

void attack_observe_beacon(const char *ssid, const char *bssid, bool open_network,
                           bool wps_enabled, uint32_t now_s) {
    if (wps_enabled) push_alert(ATK_WPS_ENABLED, ssid, now_s);
    for (std::size_t i = 0; i < g_ssid_count; ++i) {
        if (std::strcmp(g_ssids[i].ssid, ssid) == 0) {
            SsidTrack &t = g_ssids[i];
            // Evil twin: same SSID, different BSSID, different
            // security posture (the classic clone signature).
            if (std::strcmp(t.first_bssid, bssid) != 0 && t.first_open != open_network &&
                !t.twin_alerted) {
                t.twin_alerted = true;
                push_alert(ATK_EVIL_TWIN, ssid, now_s);
            }
            return;
        }
    }
    if (g_ssid_count < kSsidCap) {
        SsidTrack &t = g_ssids[g_ssid_count++];
        std::snprintf(t.ssid, sizeof(t.ssid), "%s", ssid);
        std::snprintf(t.first_bssid, sizeof(t.first_bssid), "%s", bssid);
        t.first_open = open_network;
        t.twin_alerted = false;
    }
}

void attack_observe_ble_spam(uint32_t now_s) {
    if (now_s - g_spam_window_s > kBleSpamWindowS) {
        g_spam_count = 0;
        g_spam_window_s = now_s;
        g_spam_alerted = false;
    }
    ++g_spam_count;
    if (g_spam_count >= kBleSpamFloodCount && !g_spam_alerted) {
        g_spam_alerted = true;
        push_alert(ATK_BLE_SPAM_FLOOD, "BLE spam storm", now_s);
    }
}

void attack_observe_noise(uint8_t busy_pct, uint16_t decodable_frames, uint32_t now_s) {
    if (busy_pct >= kJamBusyPct && decodable_frames == 0) {
        push_alert(ATK_RF_JAM, "2.4 GHz band", now_s);
    }
}

void attack_observe_probe_response(const char *bssid, const char *ssid, uint32_t now_s) {
    if (std::strcmp(g_pine.bssid, bssid) != 0) {
        g_pine = PineTrack{};
        std::snprintf(g_pine.bssid, sizeof(g_pine.bssid), "%s", bssid);
    }
    for (std::size_t i = 0; i < g_pine.ssid_count; ++i) {
        if (std::strcmp(g_pine.ssids[i], ssid) == 0) return;
    }
    if (g_pine.ssid_count < 4) {
        std::snprintf(g_pine.ssids[g_pine.ssid_count], 33, "%s", ssid);
        ++g_pine.ssid_count;
    }
    if (g_pine.ssid_count >= kPineApSsids && !g_pine.alerted) {
        g_pine.alerted = true;
        push_alert(ATK_PINEAP, bssid, now_s);
    }
}

uint32_t attack_alert_total() { return g_alert_count; }

bool attack_poll_alert(AttackAlert &out) {
    if (g_tail == g_head) return false;
    out = g_alerts[g_tail];
    g_tail = (g_tail + 1) % kAlertCap;
    return true;
}

const char *attack_type_name(uint8_t type) {
    switch (type) {
        case ATK_DEAUTH_FLOOD: return "Deauth flood";
        case ATK_EVIL_TWIN: return "Evil twin";
        case ATK_BLE_SPAM_FLOOD: return "BLE spam flood";
        case ATK_RF_JAM: return "RF jam suspected";
        case ATK_PINEAP: return "PineAP-style responder";
        case ATK_WPS_ENABLED: return "WPS enabled";
        default: return "Unknown";
    }
}

void attack_summary(char *buf, std::size_t n) {
    if (g_alert_count == 0) {
        std::snprintf(buf, n, "No attacks detected.\nWatching for deauth floods,\nevil twins, BLE spam,\nRF jam, PineAP, WPS.");
        return;
    }
    std::snprintf(buf, n, "Alerts raised: %u\nLatest: %s",
                  static_cast<unsigned>(g_alert_count),
                  attack_type_name(g_last_type));
}
