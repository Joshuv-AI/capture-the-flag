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
    return true;
}
