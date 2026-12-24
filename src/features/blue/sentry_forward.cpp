#include "sentry_forward.h"

#include <cstdio>
#include <cstring>

namespace {
SentryForwardSink g_sink{};
bool g_sink_bound = false;
SentryForwardConfig g_cfg{};
uint32_t g_sent = 0, g_failed = 0;
}  // namespace

void sentry_forward_bind(const SentryForwardSink *sink) {
    if (sink != nullptr) {
        g_sink = *sink;
        g_sink_bound = true;
    } else {
        g_sink = SentryForwardSink{};
        g_sink_bound = false;
    }
}

void sentry_forward_configure(const SentryForwardConfig &cfg) { g_cfg = cfg; }
const SentryForwardConfig &sentry_forward_config() { return g_cfg; }

bool sentry_forward_payload(const EvidenceBundle &b, const char *place,
                            char *buf, std::size_t n) {
    const int w = std::snprintf(
        buf, n,
        "{\"alert_id\":%u,\"ts\":%u,\"class\":\"%s\",\"subject\":\"%s\","
        "\"channels\":%u,\"score\":%u,\"corroborated\":%s,\"rssi\":%d,"
        "\"place\":\"%s\",\"source\":\"sentry\"}",
        static_cast<unsigned>(b.alert_id), static_cast<unsigned>(b.now_s),
        sentry_det_name(b.det_class), b.subject,
        static_cast<unsigned>(b.channels), static_cast<unsigned>(b.score),
        b.corroborated ? "true" : "false", static_cast<int>(b.rssi),
        place ? place : "");
    return w > 0 && static_cast<std::size_t>(w) < n;
}

uint8_t sentry_forward_alert(const EvidenceBundle &b, const char *place) {
    char payload[256];
    if (!sentry_forward_payload(b, place, payload, sizeof(payload))) {
        ++g_failed;
        return 0;
    }
    uint8_t accepted = 0;
    if (g_cfg.mqtt_enabled) {
        char topic[48];
        std::snprintf(topic, sizeof(topic), "%s/alert",
                      g_cfg.mqtt_topic_prefix[0] ? g_cfg.mqtt_topic_prefix : "ctf/sentry");
        if (g_sink_bound && g_sink.mqtt != nullptr && g_sink.mqtt(topic, payload)) {
            ++accepted;
            ++g_sent;
        } else {
            ++g_failed;  // enabled but unbound/failing: stated, not hidden
        }
    }
    if (g_cfg.webhook_enabled) {
        if (g_sink_bound && g_sink.webhook != nullptr &&
            g_sink.webhook(g_cfg.webhook_url, payload)) {
            ++accepted;
            ++g_sent;
        } else {
            ++g_failed;
        }
    }
    return accepted;
}

uint32_t sentry_forward_sent() { return g_sent; }
uint32_t sentry_forward_failed() { return g_failed; }
void sentry_forward_reset() { g_sent = g_failed = 0; }
