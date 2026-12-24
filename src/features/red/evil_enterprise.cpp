#include "features/red/evil_enterprise.h"

#include <cstdio>
#include <cstring>

namespace {
constexpr std::size_t kMaxLoot = 32;
EntPolicy g_policy{};
EntLoot g_loot[kMaxLoot];
std::size_t g_loot_n = 0;

bool supports(const EntClient &c, EapMethod m) { return (c.methods_mask >> m) & 1; }
bool cleartext_method(EapMethod m) { return m == EAPM_TTLS_PAP || m == EAPM_GTC; }
}  // namespace

bool ent_cert_valid(const CertSpec &c) {
    return c.common_name[0] != '\0' && c.validity_days > 0;
}

void ent_reset() {
    g_loot_n = 0;
    g_policy = EntPolicy{};
}

void ent_set_policy(const EntPolicy &p) { g_policy = p; }

EntOutcome ent_attempt(const EntClient &client) {
    EntLoot rec{};
    std::snprintf(rec.mac, sizeof(rec.mac), "%s", client.mac);
    std::snprintf(rec.identity, sizeof(rec.identity), "%s", client.identity);

    if (!client.started_eap) {
        rec.outcome = ENT_NEVER_ATTEMPTED;
    } else if (client.validates_cert && client.pins_ca && !g_policy.cert_trusted) {
        // Correctly configured client: validates and pins — yields
        // nothing, and that is the reportable positive finding.
        rec.outcome = ENT_RESISTED_CERT;
    } else {
        rec.outcome = ENT_RESISTED_METHODS;
        for (int i = 0; i < EAPM_COUNT; ++i) {
            const EapMethod m = g_policy.order[i];
            if (!supports(client, m)) continue;
            rec.method = m;
            if (m == EAPM_TLS) {
                rec.outcome = ENT_TLS_NO_PASSWORD;  // certs, not passwords
            } else if (cleartext_method(m) && client.accepts_cleartext) {
                rec.outcome = ENT_CAPTURED_CLEARTEXT;
                std::snprintf(rec.export_line, sizeof(rec.export_line),
                              "%s::::cleartext-inner:%s", client.identity,
                              m == EAPM_GTC ? "gtc" : "ttls-pap");
            } else if (!cleartext_method(m)) {
                rec.outcome = ENT_CAPTURED_CHALLENGE;
                std::snprintf(rec.export_line, sizeof(rec.export_line),
                              "%s::::::challenge:response:%s", client.identity,
                              m == EAPM_PEAP_MSCHAPV2 ? "peap-mschapv2" : "ttls-mschapv2");
            } else {
                continue;  // cleartext offered, client refuses it: keep walking the policy
            }
            break;
        }
        // Downgrade steering: when the client only matched a tunneled
        // method but is known to accept cleartext, the policy order
        // already places cleartext methods after the strong ones; a
        // client that accepted the strong method is NOT re-steered.
        (void)g_policy.downgrade_steer;
    }
    if (g_loot_n < kMaxLoot) g_loot[g_loot_n++] = rec;
    return rec.outcome;
}

const EntLoot *ent_loot_at(std::size_t i) { return i < g_loot_n ? &g_loot[i] : nullptr; }
std::size_t ent_loot_count() { return g_loot_n; }

void ent_report(uint32_t &captured, uint32_t &resisted, uint32_t &never) {
    captured = resisted = never = 0;
    for (std::size_t i = 0; i < g_loot_n; ++i) {
        switch (g_loot[i].outcome) {
            case ENT_CAPTURED_CHALLENGE:
            case ENT_CAPTURED_CLEARTEXT: ++captured; break;
            case ENT_RESISTED_CERT:
            case ENT_RESISTED_METHODS:
            case ENT_TLS_NO_PASSWORD: ++resisted; break;
            case ENT_NEVER_ATTEMPTED: ++never; break;
        }
    }
}

void ent_summary(char *buf, std::size_t n) {
    uint32_t c, r, v;
    ent_report(c, r, v);
    std::snprintf(buf, n, "M633: %u attempts — %u captured, %u resisted, %u never attempted",
                  static_cast<unsigned>(g_loot_n), static_cast<unsigned>(c),
                  static_cast<unsigned>(r), static_cast<unsigned>(v));
}
