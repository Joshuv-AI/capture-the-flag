#pragma once

#include <cstddef>
#include <cstdint>

#include "sentry_evidence.h"

// Stack integration (SPEC-LOCKED.md, Sentry professional
// requirement #2 — "huge"): alert forwarding via MQTT and webhooks
// through the companion node, so Sentry feeds Home Assistant, SIEMs
// and dashboards instead of being an island.
//
// This is the hook layer (pure, host-tested): it formats one JSON
// payload per alert and hands it to bound transport sinks. The
// actual MQTT client / HTTP POST lives on the companion-node /
// platform lane (the CYD firmware has no standing WAN link of its
// own); sinks are bound via sentry_forward_bind(). Unbound or
// failing transports are counted (sentry_forward_failed()), never
// silently dropped — local-only logging is unaffected either way
// (watcher's-privacy requirement: logs are local-only; forwarding
// is an explicit opt-in the user configures here).

struct SentryForwardSink {
    // MQTT publish: topic, payload. True = accepted by the broker path.
    bool (*mqtt)(const char *topic, const char *payload);
    // Webhook POST: url, payload (JSON body). True = 2xx.
    bool (*webhook)(const char *url, const char *payload);
};

struct SentryForwardConfig {
    bool mqtt_enabled;
    bool webhook_enabled;
    char mqtt_topic_prefix[32];  // alert topic = <prefix>/alert
    char webhook_url[96];
};

void sentry_forward_bind(const SentryForwardSink *sink);
void sentry_forward_configure(const SentryForwardConfig &cfg);
const SentryForwardConfig &sentry_forward_config();

// Forward one alert bundle. Builds the JSON payload, publishes /
// posts through each enabled+bound transport. Returns the number
// of transports that accepted it.
uint8_t sentry_forward_alert(const EvidenceBundle &b, const char *place);

uint32_t sentry_forward_sent();    // transport-accepts since reset
uint32_t sentry_forward_failed();  // enabled-but-unbound/failing attempts
void sentry_forward_reset();

// Payload builder, exposed for tests and the dashboard live view.
bool sentry_forward_payload(const EvidenceBundle &b, const char *place,
                            char *buf, std::size_t n);
