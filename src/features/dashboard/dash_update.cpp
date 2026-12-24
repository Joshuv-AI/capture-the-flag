#include "features/dashboard/dash_update.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

#include "features/tools/ctf_crypto.h"

namespace ctf {
namespace dash {

bool dash_verify_image(const uint8_t *image, std::size_t n,
                       const uint8_t signature[64],
                       const uint8_t pubkey[32]) {
    if (!image || n == 0) return false;
    uint8_t digest[32];
    ctf::sha256(image, n, digest);
    return ctf::ed25519_verify(pubkey, digest, sizeof(digest), signature);
}

UpdateStatus dash_evaluate_updates(
    const std::vector<std::pair<std::string, std::string>> &installed,
    const std::vector<RawCandidate> &candidates,
    const uint8_t pubkey[32]) {
    UpdateStatus out;
    for (const auto &c : candidates) {
        std::string cur;
        for (const auto &kv : installed)
            if (kv.first == c.kind) cur = kv.second;
        if (!cur.empty() &&
            version_compare(c.version.c_str(), cur.c_str()) <= 0)
            continue;  // not newer: not an update, not a rejection
        bool ok = c.has_signature &&
                  dash_verify_image(c.image, c.image_size, c.signature, pubkey);
        // DC-4: notes over the 4 KB manifest cap reject the candidate
        // at intake — it is counted with the rejected candidates and
        // never offered, its notes never shown.
        if (!dash_manifest_notes_acceptable(c.release_notes)) ok = false;
        if (!ok) {
            ++out.unverified_count;
            continue;
        }
        UpdateCandidate u;
        snprintf(u.kind, sizeof(u.kind), "%s", c.kind.c_str());
        snprintf(u.version, sizeof(u.version), "%s", c.version.c_str());
        snprintf(u.notes, sizeof(u.notes), "%s", c.notes.c_str());
        u.release_notes = c.release_notes;  // verified candidates only
        u.size_bytes = static_cast<uint32_t>(c.image_size);
        u.verified = true;
        out.available.push_back(u);
    }
    out.any_available = !out.available.empty();
    return out;
}

bool dash_manifest_notes_acceptable(const std::string &release_notes) {
    return release_notes.size() <= kReleaseNotesMaxBytes;
}

// ---- last-applied record (DC-4 / G7) -----------------------------------

static LastApplied g_last_applied;
static DashClockFn g_clock_fn = nullptr;
static bool g_clock_synced = false;

void dash_set_apply_clock(DashClockFn fn, bool clock_synced) {
    g_clock_fn = fn;
    g_clock_synced = clock_synced;
}
uint32_t dash_apply_now() {
    if (g_clock_fn) return g_clock_fn();
    return static_cast<uint32_t>(std::time(nullptr));
}
bool dash_apply_clock_synced() { return g_clock_synced; }

void dash_record_applied(const std::string &kind, const std::string &version,
                         const std::string &notes, uint32_t applied_at,
                         bool clock_synced) {
    g_last_applied.present = true;
    g_last_applied.kind = kind;
    g_last_applied.version = version;
    g_last_applied.notes = notes;
    g_last_applied.applied_at = applied_at;
    g_last_applied.clock_synced = clock_synced;
}
bool dash_last_applied(LastApplied &out) {
    out = g_last_applied;
    return g_last_applied.present;
}
void dash_clear_last_applied() { g_last_applied = LastApplied{}; }

static void la_jesc(const std::string &in, std::string &out) {
    for (char c : in) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out += c;
                }
        }
    }
}
static std::string la_jstr(const std::string &in) {
    std::string out = "\"";
    la_jesc(in, out);
    out += "\"";
    return out;
}

std::string dash_last_applied_json() {
    if (!g_last_applied.present) return "null";
    std::string out = "{\"kind\":" + la_jstr(g_last_applied.kind);
    out += ",\"version\":" + la_jstr(g_last_applied.version);
    out += ",\"notes\":" + la_jstr(g_last_applied.notes);
    out += ",\"applied_at\":" + std::to_string(g_last_applied.applied_at);
    out += ",\"clock_synced\":";
    out += g_last_applied.clock_synced ? "true" : "false";
    out += "}";
    return out;
}

// Minimal flat-object readers for the state-store form above (the
// record is written by dash_last_applied_json, so the shape is ours).
static bool la_field_str(const std::string &json, const char *key,
                         std::string &out) {
    std::string needle = "\"";
    needle += key;
    needle += "\"";
    std::size_t p = json.find(needle);
    if (p == std::string::npos) return false;
    p = json.find(':', p + needle.size());
    if (p == std::string::npos) return false;
    p = json.find('"', p);
    if (p == std::string::npos) return false;
    out.clear();
    for (std::size_t i = p + 1; i < json.size(); ++i) {
        char c = json[i];
        if (c == '"') return true;
        if (c == '\\' && i + 1 < json.size()) {
            char n = json[++i];
            if (n == 'n') out += '\n';
            else if (n == 'r') out += '\r';
            else if (n == 't') out += '\t';
            else out += n;
            continue;
        }
        out += c;
    }
    return false;
}
static bool la_field_num(const std::string &json, const char *key,
                         uint32_t &out) {
    std::string needle = "\"";
    needle += key;
    needle += "\"";
    std::size_t p = json.find(needle);
    if (p == std::string::npos) return false;
    p = json.find(':', p + needle.size());
    if (p == std::string::npos) return false;
    char *end = nullptr;
    long v = std::strtol(json.c_str() + p + 1, &end, 10);
    if (end == json.c_str() + p + 1 || v < 0) return false;
    out = static_cast<uint32_t>(v);
    return true;
}

bool dash_last_applied_from_json(const std::string &json) {
    LastApplied la;
    if (!la_field_str(json, "kind", la.kind)) return false;
    if (!la_field_str(json, "version", la.version)) return false;
    if (!la_field_str(json, "notes", la.notes)) return false;
    if (!la_field_num(json, "applied_at", la.applied_at)) return false;
    la.clock_synced = json.find("\"clock_synced\":true") != std::string::npos;
    la.present = true;
    g_last_applied = la;
    return true;
}

std::string dash_about_update_line() {
    // Firmware only: definition-pack applies do not change the board's
    // firmware version, and About says what the firmware state is.
    if (!g_last_applied.present || g_last_applied.kind != "firmware")
        return "Firmware: no update applied through the dashboard yet. "
               "Release notes for updates are on the dashboard.";
    return "Last firmware update: " + g_last_applied.version +
           ". Its release notes are on the dashboard.";
}

} // namespace dash
} // namespace ctf
