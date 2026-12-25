#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Portal credential-capture backend (M101 extension, F1 lane) —
// Konan lane, Dec 24, 2026. Completes the integrated collection
// story the matrix already spec'd: Karma/EvilTwin DELIVER devices
// to our portal; this backend RECEIVES what joined devices submit.
//
// DESIGN (honest, majority):
//  - generic FORM-POST capture: any POST body to the portal with
//    urlencoded key=value pairs is parsed into records. Template
//    authors define which fields mean username/password via field
//    HINTS (name-based heuristics: user/email/login/pass/pwd/...).
//  - record trail: timestamp, portal-template id, all captured
//    fields, redaction-preserving export via LogStore (Safe Export
//    honors redact-on-export: strip field VALUES per dashboard).
//  - landlord honesty: captures are tagged with the portal SSID +
//    template, so the OPERATOR context is always on record.
//  - deletion + retention caps ride the existing evidence-bundle
//    retention hooks (no infinite stash).
// Capture state surfaces on the portal screen as plain status (ACTIVE
// indicator is a usability feature, not a reminder).

namespace portalcapture {

struct CaptureRecord {
    uint32_t ts_ms = 0;
    char portal_template[32] = {};   // which login page caught it
    char ssid[33] = {};              // our AP's SSID at capture time
    char client_mac[18] = {};
    std::vector<std::pair<std::string, std::string>> fields;  // k=v
    // Derived classifications (heuristics, recorded for filtering):
    bool has_user_field = false;
    bool has_secret_field = false;
};

constexpr std::size_t kMaxRecords = 64;   // retention cap

// Parse a urlencoded POST body (a=1&b=2..., '+'->space, %XX解码).
bool parse_urlencoded(const std::string &body,
                      std::vector<std::pair<std::string, std::string>> &out);

// Field classification heuristics (majority template vocabulary):
bool looks_like_username(const std::string &key);
bool looks_like_secret(const std::string &key);

// Store API (host-testable; device lane mirrors to LogStore).
void store_reset();
bool store_add(const CaptureRecord &r);      // cap-enforced, FIFO drop
std::size_t store_count();
const CaptureRecord *store_at(std::size_t i);
bool store_erase(std::size_t idx);
std::size_t store_count_with_credentials();  // has_user+has_secret

// Exporters (feed LogStore/dashboard JSON + plain text triage).
std::string record_to_json(const CaptureRecord &r);
std::string store_to_json();                 // array image
std::string store_to_triage_text();          // grep-friendly lines

// Pack-template integration: a template line declares hints, e.g.
//   "portal-fields|tpl_hotel1|user:user,email pass:password,pwd"
// letting SPACK-borne templates teach the classifier without
// firmware changes (the pipeline pattern of M694).
struct TemplateHints {
    char tpl[32] = {};
    std::vector<std::string> user_keys;
    std::vector<std::string> secret_keys;
};
bool parse_portal_fields_pack_line(const std::string &line,
                                   TemplateHints &out);
void template_hints_apply(const TemplateHints &h);
std::size_t template_hints_count();

}  // namespace portalcapture
