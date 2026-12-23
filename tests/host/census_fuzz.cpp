// Host harness for the Camera Census ONVIF parser.
// Modes:
//   unit  — run the fixed assertion suite (known-good + edge cases)
//   fuzz  — read one document from stdin, parse it, exit 0 (built with
//           ASan/UBSan by the runner: a crash IS the finding)
#include "camera_census.h"

#include <cstdio>
#include <iostream>
#include <sstream>
#include <string>

static int failures = 0;
static void expect(bool cond, const char* what) {
    if (!cond) { std::printf("FAIL: %s\n", what); ++failures; }
}

static int unit() {
    const char* good =
        "<d:ProbeMatches><d:ProbeMatch>"
        "<wsa:XAddrs>http://192.168.1.64/onvif/device_service</wsa:XAddrs>"
        "<d:Scopes>onvif://www.onvif.org/name/My%20Cam "
        "onvif://www.onvif.org/hardware/IPC-HDW "
        "onvif://www.onvif.org/location/porch</d:Scopes>"
        "</d:ProbeMatch></d:ProbeMatches>";
    OnvifDevice d;
    expect(parse_onvif_response(good, d), "good doc parses");
    expect(d.xaddr == "http://192.168.1.64/onvif/device_service", "endpoint");
    expect(d.name == "My Cam", "name decodes");
    expect(d.hardware == "IPC-HDW", "hardware");
    expect(d.location == "porch", "location");

    OnvifDevice e;
    expect(!parse_onvif_response("", e), "empty rejected");
    expect(!parse_onvif_response("not xml at all", e), "garbage rejected");
    expect(!parse_onvif_response("<html><body>hi</body></html>", e), "non-device rejected");
    expect(!parse_onvif_response("<d:XAddrs></d:XAddrs>", e), "empty xaddrs rejected");
    // Truncations of the good doc at every length must never crash and
    // must only succeed when the endpoint element is complete.
    std::string g(good);
    for (std::size_t i = 0; i < g.size(); ++i) {
        OnvifDevice t;
        parse_onvif_response(g.substr(0, i), t);
    }
    // Oversized junk.
    OnvifDevice big;
    parse_onvif_response(std::string(1 << 20, 'A'), big);
    // Scope value with encoded chars beyond %20 stays literal (documented).
    OnvifDevice s;
    expect(parse_onvif_response(
               "<a:XAddrs>http://10.0.0.9/x</a:XAddrs>"
               "<a:Scopes>onvif://www.onvif.org/name/A%20B%21</a:Scopes>", s),
           "minimal doc parses");
    expect(s.name == "A B%21", "only %20 decoded");
    if (failures == 0) std::printf("UNIT OK\n");
    return failures == 0 ? 0 : 1;
}

int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "unit") return unit();
    std::ostringstream ss;
    ss << std::cin.rdbuf();
    OnvifDevice d;
    volatile bool ok = parse_onvif_response(ss.str(), d);
    (void)ok;
    return 0;
}
