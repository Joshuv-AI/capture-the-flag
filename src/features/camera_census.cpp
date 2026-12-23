#include "camera_census.h"

namespace {

// Extract the text between the first ">tag" element's content markers.
// WS-Discovery responses use prefixed tags (d:XAddrs, wsdd:Scopes, ...),
// so we search for the local name and take the enclosing element's text.
bool element_text(const std::string &xml, const char *local, std::string &out) {
    std::string needle = std::string(":") + local + ">";
    auto pos = xml.find(needle);
    if (pos == std::string::npos) {
        needle = std::string("<") + local + ">";
        pos = xml.find(needle);
        if (pos == std::string::npos) return false;
    }
    auto start = xml.find('>', pos);
    if (start == std::string::npos) return false;
    ++start;
    auto end = xml.find('<', start);
    if (end == std::string::npos) return false;
    out = xml.substr(start, end - start);
    return !out.empty();
}

std::string scope_value(const std::string &scopes, const char *key) {
    std::string needle = std::string("onvif://www.onvif.org/") + key + "/";
    auto pos = scopes.find(needle);
    if (pos == std::string::npos) return "";
    pos += needle.size();
    auto end = scopes.find_first_of(" \t\r\n", pos);
    std::string v = scopes.substr(pos, end == std::string::npos ? std::string::npos : end - pos);
    // Scopes are URI-escaped; handle the common space encoding.
    std::string decoded;
    for (std::size_t i = 0; i < v.size(); ++i) {
        if (v[i] == '%' && i + 2 < v.size() && v.compare(i, 3, "%20") == 0) {
            decoded += ' ';
            i += 2;
        } else {
            decoded += v[i];
        }
    }
    return decoded;
}

} // namespace

std::string build_onvif_probe(const std::string &message_id) {
    return "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
           "<e:Envelope xmlns:e=\"http://www.w3.org/2003/05/soap-envelope\""
           " xmlns:w=\"http://schemas.xmlsoap.org/ws/2004/08/addressing\""
           " xmlns:d=\"http://schemas.xmlsoap.org/ws/2005/04/discovery\""
           " xmlns:dn=\"http://www.onvif.org/ver10/network/wsdl\">"
           "<e:Header><w:MessageID>" +
           message_id +
           "</w:MessageID>"
           "<w:To>urn:schemas-xmlsoap-org:ws:2005:04:discovery</w:To>"
           "<w:Action>http://schemas.xmlsoap.org/ws/2005/04/discovery/Probe</w:Action>"
           "</e:Header><e:Body><d:Probe><d:Types>dn:NetworkVideoTransmitter</d:Types>"
           "</d:Probe></e:Body></e:Envelope>";
}

bool parse_onvif_response(const std::string &xml, OnvifDevice &out) {
    std::string xaddrs;
    if (!element_text(xml, "XAddrs", xaddrs)) return false;
    // XAddrs may list several URLs; the first is the device service.
    auto sp = xaddrs.find(' ');
    out.xaddr = sp == std::string::npos ? xaddrs : xaddrs.substr(0, sp);
    std::string scopes;
    if (element_text(xml, "Scopes", scopes)) {
        out.name = scope_value(scopes, "name");
        out.hardware = scope_value(scopes, "hardware");
        out.location = scope_value(scopes, "location");
    }
    // EndpointReference address (wsa:Address inside wsa:EndpointReference)
    // is the fallback dedupe key. Take the Address that follows the
    // EndpointReference open tag; fall back to any Address element.
    std::string addr;
    auto epr = xml.find("EndpointReference");
    if (epr != std::string::npos &&
        element_text(xml.substr(epr), "Address", addr)) {
        out.endpoint_uuid = addr;
    } else if (element_text(xml, "Address", addr)) {
        out.endpoint_uuid = addr;
    }
    return true;
}

// ---------------------------------------------------------------------
// Census collector (DECIDED window/dedupe — see header).

std::string url_host(const std::string &url) {
    auto scheme = url.find("://");
    if (scheme == std::string::npos) return "";
    std::size_t begin = scheme + 3;
    auto end = url.find_first_of(":/", begin);
    return url.substr(begin, end == std::string::npos ? std::string::npos
                                                      : end - begin);
}

std::string census_dedupe_key(const OnvifDevice &dev, const std::string &mac) {
    if (!mac.empty()) return "mac:" + mac;
    if (!dev.endpoint_uuid.empty()) return "uuid:" + dev.endpoint_uuid;
    return "";
}

void CensusCollector::begin(uint32_t now_ms) {
    start_ = now_ms;
    deadline_ = now_ms + kWindowMs;
    extended_ = false;
    probes_sent_ = 0;
    cameras_.clear();
    keys_.clear();
}

bool CensusCollector::probe_due(uint32_t now_ms) const {
    if (probes_sent_ >= 3) return false;
    return now_ms - start_ >= probes_sent_ * 1000;
}

void CensusCollector::probe_sent() { ++probes_sent_; }

bool CensusCollector::done(uint32_t now_ms) const {
    return now_ms - start_ >= deadline_ - start_ && now_ms >= deadline_;
}

bool CensusCollector::add(const OnvifDevice &dev, const std::string &mac,
                          uint32_t now_ms) {
    const std::string key = census_dedupe_key(dev, mac);
    if (key.empty()) return false;
    const std::string ip = url_host(dev.xaddr);
    for (std::size_t i = 0; i < keys_.size(); ++i) {
        if (keys_[i] == key) {
            CensusCamera &c = cameras_[i];
            ++c.announcements;
            c.last_seen_ms = now_ms;
            if (!ip.empty()) {
                bool known = false;
                for (const auto &seen : c.ips) known = known || seen == ip;
                if (!known) c.ips.push_back(ip);
            }
            return false;
        }
    }
    // New device. DECIDED: a new key answering in the final 2 s extends
    // the window once by 5 s (hard cap 15 s from begin).
    const uint32_t elapsed = now_ms - start_;
    if (!extended_ && elapsed >= kLateNewMs && elapsed < kWindowMs) {
        extended_ = true;
        deadline_ = start_ + kHardCapMs;
        (void)kExtensionMs;  // 10 s + 5 s == the 15 s hard cap
    }
    CensusCamera c;
    c.device = dev;
    c.mac = mac;
    if (!ip.empty()) c.ips.push_back(ip);
    c.first_seen_ms = now_ms;
    c.last_seen_ms = now_ms;
    c.announcements = 1;
    cameras_.push_back(c);
    keys_.push_back(key);
    return true;
}

// ---------------------------------------------------------------------
// RTSP prober message logic.

std::string build_rtsp_options(const std::string &uri, unsigned cseq) {
    return "OPTIONS " + uri + " RTSP/1.0\r\nCSeq: " + std::to_string(cseq) +
           "\r\nUser-Agent: CaptureTheFlag-Census\r\n\r\n";
}

std::string build_rtsp_describe(const std::string &uri, unsigned cseq) {
    return "DESCRIBE " + uri + " RTSP/1.0\r\nCSeq: " + std::to_string(cseq) +
           "\r\nAccept: application/sdp\r\nUser-Agent: CaptureTheFlag-Census\r\n\r\n";
}

namespace {
std::string header_value(const std::string &raw, const char *name) {
    // Case-insensitive "Name:" scan at line starts.
    const std::string needle = std::string(name) + ":";
    for (std::size_t pos = 0; pos + needle.size() <= raw.size();) {
        auto nl = raw.find('\n', pos);
        std::size_t line_end = nl == std::string::npos ? raw.size() : nl;
        std::size_t len = line_end - pos;
        if (len > needle.size() &&
            raw.compare(pos, needle.size(), needle) == 0) {
            std::string v = raw.substr(pos + needle.size(),
                                       len - needle.size());
            while (!v.empty() && (v.front() == ' ' || v.front() == '\t')) v.erase(v.begin());
            while (!v.empty() && (v.back() == '\r' || v.back() == ' ')) v.pop_back();
            return v;
        }
        // Case-insensitive retry for this line.
        bool match = len > needle.size();
        for (std::size_t i = 0; match && i < needle.size(); ++i) {
            char a = raw[pos + i], b = needle[i];
            if (a >= 'A' && a <= 'Z') a += 'a' - 'A';
            if (b >= 'A' && b <= 'Z') b += 'a' - 'A';
            match = a == b;
        }
        if (match) {
            std::string v = raw.substr(pos + needle.size(), len - needle.size());
            while (!v.empty() && (v.front() == ' ' || v.front() == '\t')) v.erase(v.begin());
            while (!v.empty() && (v.back() == '\r' || v.back() == ' ')) v.pop_back();
            return v;
        }
        if (nl == std::string::npos) break;
        pos = nl + 1;
    }
    return "";
}
} // namespace

bool parse_rtsp_response(const std::string &raw, RtspResponse &out) {
    out = RtspResponse{};
    if (raw.rfind("RTSP/", 0) != 0) return false;
    auto sp = raw.find(' ');
    if (sp == std::string::npos) return false;
    int status = 0;
    for (std::size_t i = sp + 1; i < raw.size() && raw[i] >= '0' && raw[i] <= '9'; ++i)
        status = status * 10 + (raw[i] - '0');
    if (status == 0) return false;
    out.status = status;
    out.auth_required = status == 401 || !header_value(raw, "WWW-Authenticate").empty();
    out.server = header_value(raw, "Server");
    return true;
}

// ---------------------------------------------------------------------
// ONVIF device-service message logic.

namespace {
std::string soap_wrap(const std::string &body) {
    return "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
           "<s:Envelope xmlns:s=\"http://www.w3.org/2003/05/soap-envelope\""
           " xmlns:tds=\"http://www.onvif.org/ver10/device/wsdl\""
           " xmlns:trt=\"http://www.onvif.org/ver10/media/wsdl\""
           " xmlns:tt=\"http://www.onvif.org/ver10/schema\">"
           "<s:Body>" +
           body + "</s:Body></s:Envelope>";
}
} // namespace

std::string build_onvif_get_device_information() {
    return soap_wrap("<tds:GetDeviceInformation/>");
}

std::string build_onvif_get_profiles() {
    return soap_wrap("<trt:GetProfiles/>");
}

std::string build_onvif_get_stream_uri(const std::string &profile_token) {
    return soap_wrap(
        "<trt:GetStreamUri><trt:StreamSetup>"
        "<tt:Stream>RTP-Unicast</tt:Stream>"
        "<tt:Transport><tt:Protocol>RTSP</tt:Protocol></tt:Transport>"
        "</trt:StreamSetup><trt:ProfileToken>" +
        profile_token + "</trt:ProfileToken></trt:GetStreamUri>");
}

std::string build_onvif_get_system_datetime() {
    return soap_wrap("<tds:GetSystemDateAndTime/>");
}

bool parse_onvif_system_datetime(const std::string &xml, int64_t &epoch_out) {
    if (xml.find("GetSystemDateAndTimeResponse") == std::string::npos) return false;
    auto utc = xml.find("UTCDateTime");
    if (utc == std::string::npos) return false;
    const std::string part = xml.substr(utc);
    std::string ys, mos, ds, hs, mis, ss;
    if (!element_text(part, "Year", ys) || !element_text(part, "Month", mos) ||
        !element_text(part, "Day", ds) || !element_text(part, "Hour", hs) ||
        !element_text(part, "Minute", mis) || !element_text(part, "Second", ss))
        return false;
    auto num = [](const std::string &s, long &v) {
        if (s.empty() || s.size() > 5) return false;
        v = 0;
        for (char ch : s) {
            if (ch < '0' || ch > '9') return false;
            v = v * 10 + (ch - '0');
        }
        return true;
    };
    long y, mo, d, h, mi, se;
    if (!num(ys, y) || !num(mos, mo) || !num(ds, d) || !num(hs, h) ||
        !num(mis, mi) || !num(ss, se))
        return false;
    if (mo < 1 || mo > 12 || d < 1 || d > 31 || h > 23 || mi > 59 || se > 60)
        return false;
    // Days-from-civil (Howard Hinnant's algorithm), proleptic Gregorian.
    long yy = y - (mo <= 2 ? 1 : 0);
    long era = (yy >= 0 ? yy : yy - 399) / 400;
    long yoe = yy - era * 400;
    long mp = (mo + 9) % 12;
    long doy = (153 * mp + 2) / 5 + d - 1;
    long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    int64_t days = static_cast<int64_t>(era) * 146097 + doe - 719468;
    epoch_out = days * 86400 + h * 3600 + mi * 60 + se;
    return true;
}

bool parse_onvif_device_information(const std::string &xml, OnvifDeviceInfo &out) {
    out = OnvifDeviceInfo{};
    if (xml.find("GetDeviceInformationResponse") == std::string::npos) return false;
    element_text(xml, "Manufacturer", out.manufacturer);
    element_text(xml, "Model", out.model);
    element_text(xml, "FirmwareVersion", out.firmware);
    element_text(xml, "SerialNumber", out.serial);
    return !out.manufacturer.empty() || !out.model.empty();
}

std::vector<std::string> parse_onvif_stream_uris(const std::string &xml) {
    std::vector<std::string> uris;
    std::size_t pos = 0;
    while (true) {
        std::string uri;
        auto sub = xml.find("GetStreamUriResponse", pos);
        if (sub == std::string::npos) break;
        if (!element_text(xml.substr(sub), "Uri", uri)) break;
        uris.push_back(uri);
        pos = sub + uri.size();
    }
    return uris;
}

// ---------------------------------------------------------------------
// Posture grader (rubric in docs/CAMERA-CENSUS.md).

namespace {
enum class Severity : uint8_t { kCritical, kMajor, kMinor, kNone };

Severity severity_of(const PostureInput &in, PostureCheck c) {
    switch (c) {
        case PostureCheck::kUnauthRtsp:
        case PostureCheck::kDefaultCreds:
        case PostureCheck::kOnvifAnon:
            return Severity::kCritical;
        case PostureCheck::kUpnpExposure:
        case PostureCheck::kUnauthDeviceInfo:
            return Severity::kMajor;
        case PostureCheck::kStaleFirmware:
            return in.firmware_versions_behind >= 2 ? Severity::kMajor
                                                    : Severity::kMinor;
        case PostureCheck::kClockSkew:
        case PostureCheck::kCloudRelay:
            return Severity::kMinor;
        case PostureCheck::kCount:
            return Severity::kNone;
    }
    return Severity::kNone;
}

char cap_at_b(char g) {
    // Ladder order A(best)..F(worst): capping at B worsens A to B.
    return (g == 'A') ? 'B' : g;
}
} // namespace

PostureGrade grade_camera_posture(const PostureInput &in) {
    PostureGrade g;
    bool any_checked = false;
    bool critical_not_checked = false;
    for (std::size_t i = 0; i < static_cast<std::size_t>(PostureCheck::kCount); ++i) {
        const auto c = static_cast<PostureCheck>(i);
        const CheckOutcome o = in.outcome[i];
        if (o == CheckOutcome::kNotChecked) {
            ++g.not_checked;
            if (severity_of(in, c) == Severity::kCritical) critical_not_checked = true;
            continue;
        }
        any_checked = true;
        if (o != CheckOutcome::kFail) continue;  // NOTE never affects grade
        switch (severity_of(in, c)) {
            case Severity::kCritical: ++g.critical_fails; break;
            case Severity::kMajor: ++g.major_fails; break;
            case Severity::kMinor: ++g.minor_fails; break;
            case Severity::kNone: break;
        }
    }
    if (!any_checked) {
        g.grade = '?';
        g.partial = critical_not_checked;
        return g;
    }
    const unsigned C = g.critical_fails, J = g.major_fails, N = g.minor_fails;
    if (C >= 2 || (C == 1 && J >= 1) || J >= 3) g.grade = 'F';
    else if (C == 1 || J == 2) g.grade = 'D';
    else if (J == 1 || N >= 3) g.grade = 'C';
    else if (N >= 1) g.grade = 'B';
    else g.grade = 'A';
    g.partial = critical_not_checked;
    if (g.partial) g.grade = cap_at_b(g.grade);
    return g;
}

std::string PostureGrade::display() const {
    std::string s(1, grade);
    if (partial) {
        s += " (partial \xE2\x80\x94 " + std::to_string(not_checked) +
             " checks not run)";
    }
    return s;
}

int firmware_versions_behind(const std::string &have,
                             const std::vector<std::string> &pack_versions) {
    int have_idx = -1, newest_idx = -1;
    for (std::size_t i = 0; i < pack_versions.size(); ++i) {
        if (pack_versions[i] == have) have_idx = static_cast<int>(i);
        newest_idx = static_cast<int>(i);
    }
    if (have_idx < 0 || newest_idx < 0) return -1;
    // Pack list is ordered oldest -> newest.
    return newest_idx - have_idx;
}
