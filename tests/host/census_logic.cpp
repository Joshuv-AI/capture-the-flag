// Host tests for the Camera Census logic core (Lane 3, Dec 23, 2026):
// the DECIDED census window/dedupe, RTSP prober parsing, ONVIF
// device-info / stream-uri parsing, and the DECIDED posture rubric.
// Build & run (also wired into nothing else — run directly):
//   g++ -std=c++17 -g -O1 -fsanitize=address,undefined \
//       -Isrc/features tests/host/census_logic.cpp \
//       src/features/camera_census.cpp -o /tmp/census_logic && /tmp/census_logic
#include "camera_census.h"

#include <cstdio>
#include <string>

static int failures = 0;
static void expect(bool cond, const char *what) {
    if (!cond) { std::printf("FAIL: %s\n", what); ++failures; }
    else std::printf("ok: %s\n", what);
}

static OnvifDevice dev(const char *ip, const char *uuid) {
    OnvifDevice d;
    d.xaddr = std::string("http://") + ip + "/onvif/device_service";
    d.endpoint_uuid = uuid;
    d.name = "Cam";
    return d;
}

int main() {
    // ---- collector: window, probes, dedupe
    {
        CensusCollector c;
        c.begin(0);
        expect(c.probe_due(0), "probe due at t=0");
        c.probe_sent();
        expect(!c.probe_due(500), "no probe at t=0.5 after first sent");
        expect(c.probe_due(1000), "probe due at t=1");
        c.probe_sent();
        expect(c.probe_due(2000), "probe due at t=2");
        c.probe_sent();
        expect(!c.probe_due(3000), "only 3 probes");
        expect(c.add(dev("192.168.1.64", "urn:uuid:aaa"), "AA:BB:CC:00:00:01", 3000),
               "first device is new");
        expect(!c.add(dev("192.168.1.64", "urn:uuid:aaa"), "AA:BB:CC:00:00:01", 4000),
               "same MAC deduped");
        expect(c.cameras().size() == 1, "one record after dedupe");
        expect(!c.add(dev("192.168.1.65", "urn:uuid:aaa"), "AA:BB:CC:00:00:01", 4500),
               "same MAC second IP deduped");
        expect(c.cameras()[0].ips.size() == 2, "record carries every observed IP");
        expect(!c.done(9999), "window open at 9.999 s");
        expect(c.done(10000), "window final at 10 s (no late-new extension)");
    }
    // ---- collector: late-new extension once, 15 s hard cap
    {
        CensusCollector c;
        c.begin(0);
        expect(c.add(dev("10.0.0.1", "urn:uuid:1"), "", 1000), "uuid-keyed device new");
        expect(c.add(dev("10.0.0.2", "urn:uuid:2"), "", 8500), "late-new device new");
        expect(!c.done(10000), "extended window still open at 10 s");
        expect(c.add(dev("10.0.0.3", "urn:uuid:3"), "", 12000), "third device in extension");
        expect(!c.done(14999), "hard cap not reached at 14.999 s");
        expect(c.done(15000), "hard cap closes window at 15 s");
        expect(c.cameras().size() == 3, "all three recorded");
    }
    // ---- collector: unkeyable announcement dropped
    {
        CensusCollector c;
        c.begin(0);
        OnvifDevice d = dev("10.0.0.9", "");
        expect(!c.add(d, "", 100), "no MAC and no UUID -> not a record");
        expect(c.cameras().empty(), "nothing recorded");
    }
    // ---- endpoint UUID parsed from a realistic ProbeMatches
    {
        const char *xml =
            "<e:Envelope><e:Body><d:ProbeMatches><d:ProbeMatch>"
            "<a:EndpointReference><a:Address>urn:uuid:9c1e-1234</a:Address>"
            "</a:EndpointReference>"
            "<d:XAddrs>http://192.168.1.70/onvif/device_service</d:XAddrs>"
            "<d:Scopes>onvif://www.onvif.org/name/Door%20Cam</d:Scopes>"
            "</d:ProbeMatch></d:ProbeMatches></e:Body></e:Envelope>";
        OnvifDevice d;
        expect(parse_onvif_response(xml, d), "realistic doc parses");
        expect(d.endpoint_uuid == "urn:uuid:9c1e-1234", "endpoint UUID extracted");
        expect(url_host(d.xaddr) == "192.168.1.70", "host extracted from xaddr");
    }
    // ---- RTSP prober
    {
        RtspResponse r;
        expect(parse_rtsp_response(
                   "RTSP/1.0 401 Unauthorized\r\nCSeq: 1\r\n"
                   "WWW-Authenticate: Digest realm=\"cam\"\r\n\r\n", r),
               "401 parses");
        expect(r.status == 401 && r.auth_required, "401 demands auth");
        expect(parse_rtsp_response(
                   "RTSP/1.0 200 OK\r\nCSeq: 1\r\nServer: RtspServer/1.0\r\n\r\n", r),
               "200 parses");
        expect(r.status == 200 && !r.auth_required, "200 no auth demanded");
        expect(r.server == "RtspServer/1.0", "server header parsed");
        expect(!parse_rtsp_response("HTTP/1.1 200 OK\r\n\r\n", r), "HTTP rejected");
        expect(build_rtsp_options("rtsp://x/y", 3).find("OPTIONS rtsp://x/y") == 0,
               "OPTIONS request shape");
    }
    // ---- ONVIF device info + stream uri
    {
        const char *info =
            "<s:Envelope><s:Body><tds:GetDeviceInformationResponse>"
            "<tds:Manufacturer>Acme</tds:Manufacturer><tds:Model>IPC-9</tds:Model>"
            "<tds:FirmwareVersion>5.4.3</tds:FirmwareVersion>"
            "<tds:SerialNumber>SN123</tds:SerialNumber>"
            "</tds:GetDeviceInformationResponse></s:Body></s:Envelope>";
        OnvifDeviceInfo i;
        expect(parse_onvif_device_information(info, i), "device info parses");
        expect(i.manufacturer == "Acme" && i.model == "IPC-9" &&
               i.firmware == "5.4.3" && i.serial == "SN123", "info fields");
        expect(!parse_onvif_device_information(
                   "<s:Envelope><s:Body><s:Fault/></s:Body></s:Envelope>", i),
               "auth fault is not an exposure");
        const char *uri =
            "<trt:GetStreamUriResponse><trt:MediaUri>"
            "<tt:Uri>rtsp://192.168.1.70:554/stream1</tt:Uri>"
            "</trt:MediaUri></trt:GetStreamUriResponse>";
        auto uris = parse_onvif_stream_uris(uri);
        expect(uris.size() == 1 && uris[0] == "rtsp://192.168.1.70:554/stream1",
               "stream uri verbatim");
        expect(parse_onvif_stream_uris("<x/>").empty(), "no uri, none invented");
    }
    // ---- posture rubric: worked example from CAMERA-CENSUS.md (Porch Cam -> F)
    {
        PostureInput in;
        auto set = [&](PostureCheck c, CheckOutcome o) {
            in.outcome[static_cast<std::size_t>(c)] = o;
        };
        set(PostureCheck::kUnauthRtsp, CheckOutcome::kFail);    // Critical
        set(PostureCheck::kDefaultCreds, CheckOutcome::kFail);  // Critical
        set(PostureCheck::kOnvifAnon, CheckOutcome::kPass);
        set(PostureCheck::kUpnpExposure, CheckOutcome::kPass);
        set(PostureCheck::kUnauthDeviceInfo, CheckOutcome::kPass);
        set(PostureCheck::kStaleFirmware, CheckOutcome::kFail);  // 3 behind -> Major
        in.firmware_versions_behind = 3;
        set(PostureCheck::kClockSkew, CheckOutcome::kPass);
        set(PostureCheck::kCloudRelay, CheckOutcome::kPass);
        PostureGrade g = grade_camera_posture(in);
        expect(g.grade == 'F', "Porch Cam worked example grades F");
        expect(g.critical_fails == 2 && g.major_fails == 1, "worked example counts");
    }
    // ---- rubric ladder edges
    {
        PostureInput in;  // all NOT CHECKED
        PostureGrade g = grade_camera_posture(in);
        expect(g.grade == '?' && g.partial, "nothing checked -> ? partial");
    }
    {
        PostureInput in;
        for (auto &o : in.outcome) o = CheckOutcome::kPass;
        expect(grade_camera_posture(in).grade == 'A', "all pass -> A");
        in.outcome[static_cast<std::size_t>(PostureCheck::kCloudRelay)] =
            CheckOutcome::kNote;
        expect(grade_camera_posture(in).grade == 'A', "NOTE never blocks A");
        in.outcome[static_cast<std::size_t>(PostureCheck::kCloudRelay)] =
            CheckOutcome::kFail;  // Minor
        expect(grade_camera_posture(in).grade == 'B', "one Minor -> B");
        in.outcome[static_cast<std::size_t>(PostureCheck::kClockSkew)] =
            CheckOutcome::kFail;  // Minor
        in.outcome[static_cast<std::size_t>(PostureCheck::kStaleFirmware)] =
            CheckOutcome::kFail;  // 1 behind -> Minor
        in.firmware_versions_behind = 1;
        expect(grade_camera_posture(in).grade == 'C', "three Minors -> C");
        in.outcome[static_cast<std::size_t>(PostureCheck::kUpnpExposure)] =
            CheckOutcome::kFail;  // Major
        expect(grade_camera_posture(in).grade == 'C', "one Major -> C");
        in.outcome[static_cast<std::size_t>(PostureCheck::kUnauthDeviceInfo)] =
            CheckOutcome::kFail;  // Major #2
        expect(grade_camera_posture(in).grade == 'D', "two Majors -> D");
        in.outcome[static_cast<std::size_t>(PostureCheck::kOnvifAnon)] =
            CheckOutcome::kFail;  // Critical + Major -> F
        expect(grade_camera_posture(in).grade == 'F', "C=1 and J>=1 -> F");
    }
    {
        // Partial cap: clean except a Critical check NOT CHECKED -> B.
        PostureInput in;
        for (auto &o : in.outcome) o = CheckOutcome::kPass;
        in.outcome[static_cast<std::size_t>(PostureCheck::kDefaultCreds)] =
            CheckOutcome::kNotChecked;
        PostureGrade g = grade_camera_posture(in);
        expect(g.grade == 'B' && g.partial, "unchecked Critical caps at B");
        expect(g.display().find("partial") != std::string::npos,
               "partial suffix in display form");
        expect(g.not_checked == 1, "not-checked count");
    }
    // ---- ONVIF system datetime (clock-skew check input)
    {
        const char *dt =
            "<tds:GetSystemDateAndTimeResponse><tds:SystemDateAndTime>"
            "<tt:UTCDateTime><tt:Time><tt:Hour>0</tt:Hour><tt:Minute>0</tt:Minute>"
            "<tt:Second>0</tt:Second></tt:Time><tt:Date><tt:Year>1970</tt:Year>"
            "<tt:Month>1</tt:Month><tt:Day>2</tt:Day></tt:Date></tt:UTCDateTime>"
            "</tds:SystemDateAndTime></tds:GetSystemDateAndTimeResponse>";
        int64_t epoch = -1;
        expect(parse_onvif_system_datetime(dt, epoch), "datetime parses");
        expect(epoch == 86400, "1970-01-02T00:00:00Z == 86400");
        expect(!parse_onvif_system_datetime("<x/>", epoch), "no datetime rejected");
    }
    // ---- firmware versions behind
    {
        std::vector<std::string> pack = {"5.4.0", "5.4.3", "5.5.0", "5.5.1"};
        expect(firmware_versions_behind("5.5.1", pack) == 0, "current = 0 behind");
        expect(firmware_versions_behind("5.4.3", pack) == 2, "two steps behind");
        expect(firmware_versions_behind("9.9.9", pack) == -1, "unknown version = -1");
    }

    std::printf(failures ? "CENSUS LOGIC: %d FAILURES\n" : "CENSUS LOGIC: ALL OK\n",
                failures);
    return failures ? 1 : 0;
}
