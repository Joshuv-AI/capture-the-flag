#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Camera Census — ONVIF discovery core (Red Team camera lane).
// Builds WS-Discovery Probe messages and parses ProbeMatches responses.
// The probe is the same multicast every ONVIF client (including the camera
// vendors' own apps) sends: devices answer with their service address and
// self-described scopes (name / hardware / location). Parsing is pure and
// host-testable; the network runner lives in src/features/red/camera_net.*.
//
// Lane 3 additions (Dec 23, 2026): the census collector (collection window
// + dedupe per the Lane 6 DECIDED spec in docs/FUNCTIONAL-TEST-CASES.md
// FT-31 block), the RTSP prober message logic, ONVIF GetDeviceInformation
// + GetStreamUri message logic, and the posture grader (rubric DECIDED in
// docs/CAMERA-CENSUS.md, "Posture grade rubric"). All pure and host-tested
// in tests/host/census_logic.cpp. Camera Census is a genuine original
// (docs/FEATURE-MODULE-INTERFACE.md §6) — no upstream winner; this code is
// ours, written against the public ONVIF / WS-Discovery / RTSP specs.
struct OnvifDevice {
    std::string xaddr;     // device service URL from XAddrs
    std::string name;      // scope onvif://www.onvif.org/name/
    std::string hardware;  // scope onvif://www.onvif.org/hardware/
    std::string location;  // scope onvif://www.onvif.org/location/
    std::string endpoint_uuid;  // WS-Addressing EndpointReference address
                                // (urn:uuid:...) — fallback dedupe key
};

// Build a WS-Discovery Probe for ONVIF NetworkVideoTransmitter devices.
// message_id must be a urn:uuid string; the caller supplies entropy.
std::string build_onvif_probe(const std::string &message_id);

// Parse one ProbeMatches (or Hello) message. Returns false when the XML
// carries no XAddrs (i.e. it is not a device announcement we can use).
bool parse_onvif_response(const std::string &xml, OnvifDevice &out);

// ---------------------------------------------------------------------
// Census collector — DECIDED window/dedupe (FT-31 block, gap #12):
// probes are sent at t = 0, 1, 2 s; responses collect until t = 10 s,
// when the list is final. If a NEW device (dedupe key not yet seen)
// answers in the final 2 s, the window extends ONCE by 5 s (15 s hard
// cap). Dedupe key = MAC address; if no MAC is obtainable, the ONVIF
// endpoint reference UUID. One record per key, carrying every observed
// IP. The runner owns the clock and the sockets; this class owns the
// window arithmetic and the dedupe, so both are host-testable.
// ---------------------------------------------------------------------

struct CensusCamera {
    OnvifDevice device;                 // first-seen announcement fields
    std::string mac;                    // dedupe key when non-empty
    std::vector<std::string> ips;       // every observed IP (from XAddrs)
    std::vector<std::string> stream_uris;  // exactly as the device reports
    bool rtsp_auth_required = false;    // from the RTSP OPTIONS probe
    bool rtsp_probed = false;
    uint32_t first_seen_ms = 0;
    uint32_t last_seen_ms = 0;
    unsigned announcements = 0;
};

// Extract the host (IP literal) from an http://host[:port]/path URL.
std::string url_host(const std::string &url);

// The dedupe key for an announcement: MAC when known, else the endpoint
// UUID. Empty when neither exists (such announcements are not deduped
// against anything and are dropped — an announcement we cannot key is
// not a record).
std::string census_dedupe_key(const OnvifDevice &dev, const std::string &mac);

class CensusCollector {
public:
    static constexpr uint32_t kWindowMs = 10000;      // base window
    static constexpr uint32_t kExtensionMs = 5000;    // one extension
    static constexpr uint32_t kHardCapMs = 15000;     // never past this
    static constexpr uint32_t kLateNewMs = 8000;      // "final 2 s" starts

    void begin(uint32_t now_ms);
    // Feed one parsed announcement. `mac` is the sender's MAC when the
    // runner could learn it (ARP), else "". Returns true when the
    // announcement created a NEW record.
    bool add(const OnvifDevice &dev, const std::string &mac, uint32_t now_ms);
    // Probe send times are 0/1/2 s after begin; the runner asks.
    bool probe_due(uint32_t now_ms) const;
    void probe_sent();
    bool done(uint32_t now_ms) const;
    uint32_t deadline_ms() const { return deadline_; }
    const std::vector<CensusCamera> &cameras() const { return cameras_; }

private:
    uint32_t start_ = 0;
    uint32_t deadline_ = 0;
    bool extended_ = false;
    unsigned probes_sent_ = 0;
    std::vector<CensusCamera> cameras_;
    std::vector<std::string> keys_;  // parallel to cameras_
};

// ---------------------------------------------------------------------
// RTSP prober message logic (RFC 2326). The runner opens the TCP
// connection; building/parsing lives here so it is host-testable.
// ---------------------------------------------------------------------

std::string build_rtsp_options(const std::string &uri, unsigned cseq);
std::string build_rtsp_describe(const std::string &uri, unsigned cseq);

struct RtspResponse {
    int status = 0;              // 0 = unparseable
    bool auth_required = false;  // WWW-Authenticate present
    std::string server;          // Server: header, "" when absent
};
bool parse_rtsp_response(const std::string &raw, RtspResponse &out);

// ---------------------------------------------------------------------
// ONVIF device-service message logic (SOAP). Same split: runner does
// HTTP, these build/parse. GetStreamUri answers are listed exactly as
// the device reports them — a path the device does not report is never
// guessed (DECIDED, FT-31 block).
// ---------------------------------------------------------------------

std::string build_onvif_get_device_information();
std::string build_onvif_get_profiles();
std::string build_onvif_get_stream_uri(const std::string &profile_token);
std::string build_onvif_get_system_datetime();

// Parse a GetSystemDateAndTimeResponse UTCDateTime into a Unix epoch
// (UTC). False when absent/unparseable. Used by the clock-skew posture
// check (skew > 60 s vs. device time is a Minor FAIL).
bool parse_onvif_system_datetime(const std::string &xml, int64_t &epoch_out);

struct OnvifDeviceInfo {
    std::string manufacturer;
    std::string model;
    std::string firmware;
    std::string serial;
};
// True when the response carries a GetDeviceInformationResponse with at
// least a manufacturer or model — i.e. the device answered with NO
// credentials (the caller sends it unauthenticated on purpose; a 401 /
// auth fault parses false and is NOT an exposure).
bool parse_onvif_device_information(const std::string &xml, OnvifDeviceInfo &out);

// Extract every <tt:Uri> inside GetStreamUriResponse blocks, verbatim.
std::vector<std::string> parse_onvif_stream_uris(const std::string &xml);

// ---------------------------------------------------------------------
// Posture checks + grade — rubric DECIDED in docs/CAMERA-CENSUS.md.
// Every check outcome is PASS / FAIL / NOTE / NOT_CHECKED; severities
// are fixed per check. Grade ladder: F if C>=2, or C=1&J>=1, or J>=3;
// D if C=1 or J=2; C if J=1 or N>=3; B if N=1..2; A if C=J=N=0. Any
// NOT CHECKED Critical-severity check caps the grade at B, displayed
// with the suffix "(partial — N checks not run)".
// ---------------------------------------------------------------------

enum class PostureCheck : uint8_t {
    kUnauthRtsp = 0,       // Critical
    kDefaultCreds,         // Critical
    kOnvifAnon,            // Critical
    kUpnpExposure,         // Major
    kUnauthDeviceInfo,     // Major
    kStaleFirmware,        // Major (>=2 behind) / Minor (exactly 1)
    kClockSkew,            // Minor (> 60 s)
    kCloudRelay,           // Minor (P2P enabled)
    kCount
};

enum class CheckOutcome : uint8_t { kPass, kFail, kNote, kNotChecked };

struct PostureInput {
    CheckOutcome outcome[static_cast<std::size_t>(PostureCheck::kCount)] = {};
    // Firmware versions behind the definition pack (only consulted when
    // the stale-firmware outcome is kFail): >=2 -> Major, 1 -> Minor.
    int firmware_versions_behind = 0;
    PostureInput() {
        for (auto &o : outcome) o = CheckOutcome::kNotChecked;
    }
};

struct PostureGrade {
    char grade = '?';        // 'A'..'F', '?' when nothing was checked
    bool partial = false;    // a Critical check was NOT CHECKED
    unsigned not_checked = 0;
    unsigned critical_fails = 0, major_fails = 0, minor_fails = 0;
    // Display form, e.g. "F" or "B (partial — 2 checks not run)".
    std::string display() const;
};

PostureGrade grade_camera_posture(const PostureInput &in);

// Compare dotted firmware versions ("5.4.3" vs pack "5.5.0"): returns
// how many version STEPS behind `have` is, per the definition pack's
// ordered version list — the caller passes the pack list; this helper
// counts list positions between the two (0 = current or newer, -1 =
// either version not in the pack list, i.e. unknown -> NOT CHECKED).
int firmware_versions_behind(const std::string &have,
                             const std::vector<std::string> &pack_versions);
