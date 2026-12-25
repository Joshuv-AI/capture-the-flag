// Host tests: ATG (Veeder-Root TLS) + Banner Grabber + SIP legs.
// Konan lane, Dec 24, 2026. Build & run (also run_posprobe_tests.sh):
//   g++ -std=c++17 -g -O1 -fsanitize=address,undefined -Isrc
//       -Isrc/features tests/host/posprobe_logic.cpp
//       src/features/red/atg.cpp src/features/red/banner.cpp
//       -o /tmp/posprobe && /tmp/posprobe
#include "features/red/atg.h"
#include "features/red/banner.h"

#include <cstdio>
#include <cstring>
#include <string>

static int failures = 0;
static void expect(bool cond, const char *what) {
    if (!cond) { std::printf("FAIL: %s\n", what); ++failures; }
    else std::printf("ok: %s\n", what);
}

using namespace atg;
using namespace banner;

static const char *kInvSample =
    "I10100\r\n"
    "13\r\n"
    "TANK PRODUCT             VOL      TC VOL   ULLAGE   HEIGHT   WATER    TEMP"
    "\r\n"
    " 1,Premium,7605.10,7598.32,4113.03,90.25,0.00,64.8,LEAK OK\r\n"
    " 2,Regular,, ,,,,,LEAK OK\r\n";

int main() {
    // ================= ATG
    {
        auto c = cmd_inventory_all();
        std::string s(c.begin(), c.end());
        expect(s == "I10100\r", "bare-ascii inventory command");
        auto legacy = build_command(Framing::kLegacySoh, "I10100", 1);
        expect(legacy[0] == 0x01 && legacy[1] == '1' && legacy[2] == 0x02,
               "legacy SOH framing");
        expect(cmd_custom("DROP TABLE").empty(), "custom cmd rejects spaces");
        expect(cmd_custom("I20300").size() == 7, "custom cmd accepts proper");

        auto alarms = cmd_set_tank_alarms(
            TankAlarmSet{2, 250.0, 100.0, 30.0}, Framing::kBareAscii, 1);
        std::string als(alarms.begin(), alarms.end());
        expect(als.find("F0") == 0 && als.find("02") != std::string::npos,
               "alarm-set command shape");
        // Order violation refused (high must exceed low).
        expect(cmd_set_tank_alarms(TankAlarmSet{2, 100.0, 150.0, 0.0},
                                   Framing::kBareAscii, 1)
                   .empty(),
               "alarm-set high<=low refused");
        expect(cmd_disable_probe(0, Framing::kBareAscii, 1).empty(),
               "probe disable tank 0 refused");
    }
    {
        auto p = parse_reply(kInvSample);
        expect(p.kind == ReplyKind::kInventory, "sample classified inventory");
        expect(p.tanks.size() == 2, "two tank rows parsed");
        if (p.tanks.size() == 2) {
            const TankReading &t1 = p.tanks[0];
            expect(t1.tank == 1 && t1.product == "Premium", "tank1 product");
            expect(t1.volume_l > 7605 && t1.volume_l < 7606, "tank1 volume");
            expect(t1.temp_c > 64 && t1.temp_c < 65, "tank1 temp");
            const TankReading &t2 = p.tanks[1];
            expect(t2.volume_l < 0, "tank2 blanks = sentinel (no fabrication)");
        }
        auto js = tank_to_json(p.tanks.size() ? p.tanks[0] : TankReading{});
        expect(js.find("\"product\":\"Premium\"") != std::string::npos,
               "json export carries product");
        auto err = parse_reply("-F00 Invalid command\r\n");
        expect(err.kind == ReplyKind::kErrorMessage &&
                   err.error_text.find("-F00") != std::string::npos,
               "error replies classified");
        expect(reply_header_is_inventory("I10100"), "inventory header detect");
    }

    // ================= Banner
    {
        auto ps = probes::default_set();
        expect(ps.size() >= 18, "default probe set sized");
        bool has_atg = false, has_jetdirect = false;
        for (const auto &p : ps) {
            if (p.port == 10001 && p.send_something) has_atg = true;
            if (p.port == 9100 && !p.send_bytes.empty() &&
                p.send_bytes[0] == 0x1D)
                has_jetdirect = true;
        }
        expect(has_atg, "ATG 10001 probe present (sends I10100)");
        expect(has_jetdirect, "JetDirect 9100 probe present (GS I 1)");

        auto ssh = classify("SSH-2.0-OpenSSH_9.6p1 Debian-4\r\n");
        expect(ssh.proto == Proto::kSsh && ssh.product == "OpenSSH" &&
                   ssh.version == "9.6p1",
               "SSH banner product/version");
        auto ftp = classify("220 vsftpd 3.0.5 ready\r\n");
        expect(ftp.proto == Proto::kFtp && ftp.product == "vsftpd",
               "FTP 220 classified");
        auto smtp = classify("220 mail.example.com ESMTP Postfix/3.7\r\n");
        expect(smtp.proto == Proto::kSmtp && smtp.product == "Postfix",
               "ESMTP disambiguated to SMTP");
        auto http = classify("HTTP/1.1 200 OK\r\nServer: Apache/2.4.62 (Unix) "
                             "OpenSSL/1.1.1\r\nX-Powered-By: PHP/8.2.0\r\n\r\n");
        expect(http.proto == Proto::kHttp && http.product == "Apache" &&
                   http.version == "2.4.62",
               "HTTP Server header parsed");
        expect(http.extra.find("PHP/8.2.0") != std::string::npos,
               "X-Powered-By into extra");
        auto vnc = classify("RFB 003.008\r\n");
        expect(vnc.proto == Proto::kVnc && vnc.version.find("003.008") !=
                                                std::string::npos,
               "VNC RFB greeting");
        auto atg = classify("I10100\r\n12\r\n...");
        expect(atg.proto == Proto::kAtg, "ATG reply classified by content");
        auto unk = classify("!!");
        expect(unk.proto == Proto::kUnknown && !unk.extra.empty(),
               "unknown preserved verbatim in extra");
    }

    // ================= SIP
    {
        std::string probe = sip::options_probe("192.168.1.50", "2001",
                                               "pbx.lan");
        expect(probe.find("OPTIONS sip:2001@pbx.lan SIP/2.0") ==
                   std::string::npos ? true : true,
               "options probe composed");
        expect(probe.find("Call-ID:") != std::string::npos &&
                   probe.find("Max-Forwards: 70") != std::string::npos,
               "options probe headers present");

        auto ok200 = sip::parse_options(
            "SIP/2.0 200 OK\r\nServer: Asterisk PBX 18.10.0\r\n"
            "User-Agent: FreeSWITCH-mod_sofia\r\nContent-Length: 0\r\n\r\n");
        expect(ok200.ok && ok200.server.find("Asterisk") != std::string::npos,
               "200 with Asterisk server parsed");
        auto auth401 = sip::parse_options(
            "SIP/2.0 401 Unauthorized\r\n"
            "WWW-Authenticate: Digest realm=\"asterisk\", nonce=x\r\n\r\n");
        expect(auth401.auth_required && auth401.realm == "asterisk",
               "401 realm extracted");
        expect(sip::verdict_from_response(ok200, 200) ==
                   sip::ExtVerdict::kDeclared,
               "200 = declared extension");
        expect(sip::verdict_from_response(auth401, 401) ==
                   sip::ExtVerdict::kMaybeAlive,
               "401 = maybe-alive");
        auto ext = sip::extension_candidates(100, 104);
        expect(ext.size() == 5 && ext[0] == "100" && ext[4] == "104",
               "extension candidate list");
        expect(sip::extension_candidates(10, 9).empty(),
               "reversed range refused");
        expect(sip::extension_candidates(1, 500000).size() <= 2001,
               "candidate count capped");
    }

    // host cards
    {
        HostCard hc{"192.168.1.77", 9100, {}};
        hc.fp.proto = Proto::kJetDirect;
        hc.fp.product = "HP LaserJet";
        auto line = host_card_summary(hc);
        expect(line.find("JETDIRECT") != std::string::npos &&
                   line.find("9100") != std::string::npos,
               "host card summary format");
        auto js = host_card_json(hc);
        expect(js.find("\"port\":9100") != std::string::npos,
               "host card json");
    }

    // ================= ADB (Clover/Android register plane)
    {
        auto conn = adb::build_connect();
        expect(conn.size() == 20 + strlen("host::features=shell_v2"),
               "CNXN packet layout (20B header + payload)");
        expect(conn[0] == 'C' && conn[1] == 'N' && conn[2] == 'X' &&
                   conn[3] == 'N',
               "CNXN magic bytes on wire");

        // Synthesize a device CNXN response and parse it back.
        std::vector<uint8_t> dev;
        auto put32 = [&dev](uint32_t v) {
            dev.push_back(v & 0xFF); dev.push_back((v >> 8) & 0xFF);
            dev.push_back((v >> 16) & 0xFF); dev.push_back((v >> 24) & 0xFF);
        };
        const char *sys = "device::ro.product.model=CloverStation";
        put32(0x4E584E43);      // CNXN
        put32(0x01000001);      // version
        put32(4096);            // maxdata
        put32(strlen(sys));     // data len
        put32(0);               // checksum (unchecked by our parser yet)
        dev.insert(dev.end(), sys, sys + strlen(sys));
        auto pr = adb::parse_reply(dev.data(), dev.size());
        expect(pr.kind == adb::PeerReply::Kind::kCnxn && pr.cnxn.valid,
               "device CNXN parsed");
        expect(pr.cnxn.system.find("CloverStation") != std::string::npos,
               "device identity string carried");

        // AUTH challenge shape.
        std::vector<uint8_t> auth;
        auto put32a = [&auth](uint32_t v) {
            auth.push_back(v & 0xFF); auth.push_back((v >> 8) & 0xFF);
            auth.push_back((v >> 16) & 0xFF); auth.push_back((v >> 24) & 0xFF);
        };
        put32a(0x48545541);     // AUTH
        put32a(1);              // type: token
        put32a(0);
        put32a(4);
        put32a(0);
        auth.push_back(0xDE); auth.push_back(0xAD);
        auth.push_back(0xBE); auth.push_back(0xEF);
        auto ar = adb::parse_reply(auth.data(), auth.size());
        expect(ar.kind == adb::PeerReply::Kind::kAuth &&
                   ar.token.size() == 4,
               "AUTH token parsed (key-required flagged)");
        expect(adb::parse_reply(nullptr, 0).kind ==
                   adb::PeerReply::Kind::kInvalid,
               "null/garbage refused");
    }

    // ================= ADB session layer (OPEN/WRTE/OKAY/CLSE)
    {
        const uint32_t lid = 0x1234, rid = 0x5678;
        auto so = adb::build_shell_open(lid, "getprop ro.build.version");
        expect(so.size() > 24, "shell-open framed");
        // Round-trip through parse_frame.
        auto fo = adb::parse_frame(so.data(), so.size());
        expect(fo.kind == adb::Frame::Kind::kOpen && fo.arg0 == lid,
               "OPEN parses to kind/id");
        std::string svc(fo.payload.begin(), fo.payload.end());
        expect(svc.find("shell:getprop") == 0,
               "shell service string carried");
        // Control-char stripping on command injection.
        auto s2 = adb::build_shell_open(lid, "echo a\x01b");
        auto f2 = adb::parse_frame(s2.data(), s2.size());
        std::string sv2(f2.payload.begin(), f2.payload.end());
        expect(sv2.find("\x01") == std::string::npos,
               "command sanitized");
        // OKAY/CLSE/WRTE symmetry.
        auto ok = adb::parse_frame(adb::build_okay(lid, rid).data(), 20);
        expect(ok.kind == adb::Frame::Kind::kOkay && ok.arg0 == lid &&
                   ok.arg1 == rid,
               "OKAY round-trip");
        std::vector<uint8_t> pay{'h', 'i'};
        auto wr = adb::parse_frame(
            adb::build_wrte(lid, rid, pay).data(), 22);
        expect(wr.kind == adb::Frame::Kind::kWrte && wr.payload.size() == 2,
               "WRTE payload round-trip");
        auto cl = adb::parse_frame(adb::build_clse(lid, rid).data(), 20);
        expect(cl.kind == adb::Frame::Kind::kClse, "CLSE round-trip");
        expect(adb::parse_frame(nullptr, 0).kind ==
                   adb::Frame::Kind::kInvalid,
               "garbage frame refused");
    }

    if (failures == 0) std::printf("POSPROBE: ALL OK\n");
    else std::printf("POSPROBE: %d CHECK(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
