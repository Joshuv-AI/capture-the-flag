#pragma once

#include <cstddef>
#include <cstdint>

// M633 — Evil Enterprise: WPA-Enterprise rogue AP credential capture
// (clean-room brief CR-4; evidence basis: code-read of hostapd-mana +
// eaphammer as recorded in the brief). The EAP/RADIUS termination
// stack itself is a Linux-class workload and runs on the M626 node
// (CR-7); this file is the device-side session logic the brief assigns
// to CTF firmware: method policy + downgrade steering model,
// certificate-wizard validation, the credential loot store with
// offline-format export, and the three-outcome session report.
//
// Standing flag (kept from the brief): Evil Enterprise is documented
// for the Pineapple line; it is NOT confirmed as a named Pager panel.
// Adopted as a line capability on Joshua's order; the flag stays.
//
// A client that validates the server certificate and yields nothing
// is a POSITIVE finding (RESISTED), reported as such — never an error.

enum EapMethod : uint8_t {
    EAPM_TLS = 0,        // certificate auth: no password material exists
    EAPM_PEAP_MSCHAPV2,  // challenge/response
    EAPM_TTLS_MSCHAPV2,  // challenge/response
    EAPM_TTLS_PAP,       // cleartext inner
    EAPM_GTC,            // cleartext one-time/token prompt (downgrade target)
    EAPM_COUNT
};

enum EntOutcome : uint8_t {
    ENT_CAPTURED_CHALLENGE = 0,  // challenge/response pair captured
    ENT_CAPTURED_CLEARTEXT,      // steered to a cleartext inner method
    ENT_RESISTED_CERT,           // client validated the server certificate
    ENT_RESISTED_METHODS,        // client refused every offered method
    ENT_TLS_NO_PASSWORD,         // EAP-TLS: attempt recorded, no password material
    ENT_NEVER_ATTEMPTED,         // associated but never started EAP
};

// Certificate wizard: subject fields + validity + CA/self-signed.
struct CertSpec {
    char common_name[64] = {};
    char org[64] = {};
    uint16_t validity_days = 0;
    bool is_ca = false;
};
bool ent_cert_valid(const CertSpec &c);  // wizard refuses incomplete certs

struct EntPolicy {
    EapMethod order[EAPM_COUNT] = {EAPM_PEAP_MSCHAPV2, EAPM_TTLS_MSCHAPV2, EAPM_TTLS_PAP,
                                   EAPM_GTC, EAPM_TLS};
    bool downgrade_steer = true;  // test weaker inner methods after strong ones
    bool cert_trusted = false;    // presented cert chains to the CA/name the client pins
};

// What a client supplicant will do (bench-settled per OS in reality;
// here it is the input the node stack reports per attempt).
struct EntClient {
    char mac[18] = {};
    char identity[64] = {};       // outer identity (inner where disclosed)
    bool validates_cert = false;  // properly validates the server certificate
    bool pins_ca = false;         // pins a specific CA / server name
    uint8_t methods_mask = 0;     // bit per EapMethod the client supports
    bool accepts_cleartext = false;  // will fall to PAP/GTC inner auth
    bool started_eap = true;
};

struct EntLoot {
    char mac[18] = {};
    char identity[64] = {};
    EapMethod method = EAPM_PEAP_MSCHAPV2;
    EntOutcome outcome = ENT_NEVER_ATTEMPTED;
    char export_line[128] = {};  // hashcat-ready form; empty unless captured
};

void ent_reset();
void ent_set_policy(const EntPolicy &p);
// Run one client's negotiation against the policy; stores the loot /
// transcript record and returns the outcome.
EntOutcome ent_attempt(const EntClient &client);
const EntLoot *ent_loot_at(std::size_t i);
std::size_t ent_loot_count();
// Three-outcome session report (captured / resisted / never attempted).
void ent_report(uint32_t &captured, uint32_t &resisted, uint32_t &never);
void ent_summary(char *buf, std::size_t n);
