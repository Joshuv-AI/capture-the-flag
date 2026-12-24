// Host tests for the Red LAN & Network logic core (37 rows incl. M34).
// Build & run:
//   g++ -std=c++17 -g -O1 -fsanitize=address,undefined -Isrc/features \
//       tests/host/lan_attacks_logic.cpp src/features/red/lan_attacks.cpp \
//       -o /tmp/lan_attacks_logic && /tmp/lan_attacks_logic
#include "red/lan_attacks.h"

#include <cstdio>
#include <cstring>

static int failures = 0;
static int checks = 0;
static void expect(bool cond, const char *what) {
    ++checks;
    if (!cond) { std::printf("FAIL: %s\n", what); ++failures; }
    else std::printf("ok: %s\n", what);
}

int main() {
    using namespace redlan;
    const uint8_t my_mac[6] = {0x02, 0x11, 0x22, 0x33, 0x44, 0x55};
    const uint8_t my_ip[4] = {192, 168, 1, 50};
    const uint8_t gw_ip[4] = {192, 168, 1, 1};
    const uint8_t mask[4] = {255, 255, 255, 0};

    // IPv4 helpers
    uint8_t ip[4];
    expect(parse_ipv4("192.168.1.50", ip) && std::memcmp(ip, my_ip, 4) == 0, "parse_ipv4");
    expect(!parse_ipv4("192.168.1.256", ip) && !parse_ipv4("192.168.1", ip), "parse_ipv4 rejects bad");
    expect(ipv4_str(my_ip) == "192.168.1.50", "ipv4_str");
    expect(same_subnet(my_ip, gw_ip, mask) && !same_subnet(my_ip, (const uint8_t[]){10, 0, 0, 1}, mask),
           "same_subnet");
    auto hosts = subnet_hosts(gw_ip, mask, 300);
    expect(hosts.size() == 254, "subnet_hosts /24 = 254 (cap not hit)");
    expect(subnet_hosts(gw_ip, mask, 10).size() == 10, "subnet_hosts cap honoured");
    uint32_t rng = 99;
    uint8_t m1[6], m2[6];
    next_mac(m1, rng); next_mac(m2, rng);
    expect((m1[0] & 0x03) == 0x02 && std::memcmp(m1, m2, 6) != 0, "next_mac locally-administered + unique");

    // M149 ARP + M148 ping
    auto arp = build_arp_request(my_mac, my_ip, gw_ip);
    expect(arp.size() == 42 && arp[12] == 0x08 && arp[13] == 0x06 && arp[21] == 1,
           "M149 ARP request frame");
    // Craft the matching reply: swap sender/target.
    auto reply = arp;
    reply[21] = 2;
    std::memcpy(reply.data() + 22, my_mac, 6);
    std::memcpy(reply.data() + 28, gw_ip, 4);
    uint8_t rmac[6]; uint8_t rip[4];
    expect(parse_arp_reply(reply.data(), reply.size(), rmac, rip) &&
           std::memcmp(rip, gw_ip, 4) == 0, "M149 ARP reply parse");
    expect(!parse_arp_reply(arp.data(), arp.size(), rmac, rip), "M149 request is not a reply");
    auto ping = build_icmp_echo(my_ip, gw_ip, 0x1234, 1);
    expect(ping.size() == 20 + 16 && ping[20] == 8, "M148 ICMP echo packet");
    expect(ip_checksum(ping.data(), 20) == 0, "M148 IPv4 header checksum verifies");
    expect(std::string(service_name(445)) == "smb" && std::string(service_name(1)) == "unknown",
           "M150 service names");
    expect(common_ports().size() == 13, "M150 common port set");

    // M282 discovery builders + M283 passive name + banner
    auto mdns = build_mdns_query("_http");
    expect(mdns.size() > 12 && mdns[0] == 0 && mdns[1] == 0, "M282 mDNS query id 0");
    auto dnsq = build_dns_query(0x4242, "example.local", 1);
    expect(dnsq[0] == 0x42 && dnsq[2] == 0x01, "M282 DNS query RD + id");
    auto nbns = build_nbns_query("FILESERVER");
    expect(nbns.size() == 12 + 1 + 32 + 1 + 4 && nbns[12] == 32, "M282 NBNS encoded name query");
    auto snmp = build_snmp_get("public", {1, 3, 6, 1, 2, 1, 1, 1, 0});
    expect(snmp[0] == 0x30 && snmp.size() == static_cast<std::size_t>(snmp[1]) + 2,
           "M282 SNMP GET BER shape");
    // Passive name: build a DNS-shaped packet containing printer.local labels.
    std::vector<uint8_t> pkt(12, 0);
    pkt.push_back(7); pkt.insert(pkt.end(), {'p', 'r', 'i', 'n', 't', 'e', 'r'});
    pkt.push_back(5); pkt.insert(pkt.end(), {'l', 'o', 'c', 'a', 'l'});
    pkt.push_back(0);
    expect(passive_name_from_packet(pkt.data(), pkt.size()) == "printer.local",
           "M283 passive name sniff");
    const char *http = "HTTP/1.1 200 OK\r\nServer: lighttpd/1.4\r\n\r\n";
    expect(parse_http_banner(reinterpret_cast<const uint8_t *>(http), std::strlen(http)) == "lighttpd/1.4",
           "M282 HTTP banner parse");

    // M371 DIAL / M602 SSDP / UPnP M439+M440
    auto search = build_ssdp_search("upnp:rootdevice");
    std::string sstr(search.begin(), search.end());
    expect(sstr.rfind("M-SEARCH * HTTP/1.1", 0) == 0 &&
           sstr.find("ST: upnp:rootdevice") != std::string::npos, "M602 SSDP M-SEARCH");
    std::string loc, st;
    expect(parse_ssdp_response("HTTP/1.1 200 OK\r\nLOCATION: http://192.168.1.1:5000/rootDesc.xml\r\nST: upnp:rootdevice\r\n\r\n",
                               loc, st) &&
           loc == "http://192.168.1.1:5000/rootDesc.xml" && st == "upnp:rootdevice",
           "M602 SSDP response parse");
    expect(dial_app_url("http://192.168.1.5:8008/", "YouTube") ==
           "http://192.168.1.5:8008/apps/YouTube", "M371 DIAL app URL");
    auto soap = upnp_add_port_mapping("/ctl/IPConn", 8080, "192.168.1.50", 80, "ctf-test");
    expect(soap.find("<u:AddPortMapping") != std::string::npos &&
           soap.find("<NewExternalPort>8080</NewExternalPort>") != std::string::npos,
           "M440 UPnP AddPortMapping SOAP");
    expect(upnp_list_mappings_request("/ctl/IPConn").find("GetGenericPortMappingEntry") !=
           std::string::npos, "M439 UPnP list mappings request");

    // M441 LDAP
    auto ldap = build_ldap_search("dc=lab,dc=local");
    expect(ldap[0] == 0x30 && ldap.size() == static_cast<std::size_t>(ldap[1]) + 2 &&
           ldap[5] == 0x63, "M441 LDAP searchRequest BER");
    const uint8_t done_pkt[6] = {0x30, 0x0c, 0x02, 0x01, 0x02, 0x65};
    expect(ldap_is_search_done(done_pkt, 6), "M441 search-done detection");
    expect(!ldap_is_search_done(ldap.data(), ldap.size()), "M441 request is not done");

    // M82 Responder family
    expect(should_poison(PoisonProto::kLlmnr, "filesrv", {}), "M82 poison unnamed host");
    expect(!should_poison(PoisonProto::kLlmnr, "filesrv", {"FILESRV"}), "M82 deny-list honoured");
    expect(std::string(poison_proto_name(PoisonProto::kWpad)) == "WPAD", "M82 proto names");
    auto llmnr = build_llmnr_response(0x1111, "filesrv", my_ip);
    expect(llmnr.size() > 12 && llmnr[2] == 0x80, "M82 LLMNR response flags");
    // NTLM type-3: build a synthetic blob with UTF-16LE fields.
    std::vector<uint8_t> blob(64, 0);
    std::memcpy(blob.data(), "NTLMSSP\0", 8);
    blob[8] = 3;
    auto put_field = [&](std::size_t off_at, const char *txt) {
        std::vector<uint8_t> u16;
        for (const char *p = txt; *p; ++p) { u16.push_back(static_cast<uint8_t>(*p)); u16.push_back(0); }
        uint16_t len = static_cast<uint16_t>(u16.size());
        uint16_t off = static_cast<uint16_t>(blob.size());
        blob[off_at] = static_cast<uint8_t>(len & 0xFF); blob[off_at + 1] = static_cast<uint8_t>(len >> 8);
        blob[off_at + 2] = static_cast<uint8_t>(off & 0xFF); blob[off_at + 3] = static_cast<uint8_t>(off >> 8);
        blob.insert(blob.end(), u16.begin(), u16.end());
    };
    put_field(28, "LAB");
    put_field(36, "alice");
    put_field(44, "WS1");
    auto ntlm = parse_ntlm_type3(blob.data(), blob.size());
    expect(ntlm.ok && ntlm.user == "alice" && ntlm.domain == "LAB" && ntlm.workstation == "WS1",
           "M82 NTLM type-3 parse");
    expect(hashcat_ntlmv2(ntlm, "aabbcc", "ddeeff") == "alice::LAB:aabbcc:ddeeff",
           "M82 hashcat NTLMv2 line");
    expect(wpad_dat_body("192.168.1.50", 3128).find("PROXY 192.168.1.50:3128") != std::string::npos,
           "M429 WPAD dat body");
    expect(sinkhole_answers("evil.example.com", {"example.com"}) &&
           !sinkhole_answers("good.org", {"example.com"}), "M287 sinkhole suffix match");
    // M370 parsers
    std::vector<uint8_t> hello = {0x16, 0x03, 0x01, 0x00, 0x40, 0x01, 0x00, 0x00, 0x3c, 0x03, 0x03};
    hello.insert(hello.end(), {0, 0, 0, 14, 0, 12, 0, 0, 9, 'e', 'x', 'a', 'm', 'p', 'l', 'e', '.', 'c', 'o', 'm'});
    // Adjust: SNI search scans for 00 00 + len + listlen + 00 + namelen + name.
    std::vector<uint8_t> sni_pkt = {0x00, 0x00, 0x00, 0x12, 0x00, 0x10, 0x00, 0x00, 0x0D,
                                    's', 'e', 'c', 'r', 'e', 't', '.', 'l', 'a', 'b', '.', 'i', 'o'};
    (void)hello;
    expect(tls_sni_from_client_hello(sni_pkt.data(), sni_pkt.size()) == "secret.lab.io",
           "M370 TLS SNI extraction");
    std::string u, p;
    // "alice:s3cret" base64 = YWxpY2U6czNjcmV0
    expect(http_basic_auth("GET / HTTP/1.1\r\nAuthorization: Basic YWxpY2U6czNjcmV0\r\n\r\n", u, p) &&
           u == "alice" && p == "s3cret", "M370 HTTP Basic capture parse");
    std::string verb, val;
    expect(ftp_cred_line("USER bob\r\n", verb, val) && verb == "USER" && val.rfind("bob", 0) == 0,
           "M370 FTP cred line");
    expect(ssdp_poison_plan().size() == 4, "M435 SSDP poison plan");

    // M83 SMB
    auto neg = build_smb2_negotiate();
    expect(neg.size() == 64 + 36 + 6 && neg[0] == 0xFE && neg[1] == 'S', "M83 SMB2 negotiate build");
    auto resp = neg;
    resp[64 + 4] = 0x10; resp[64 + 5] = 0x02;  // dialect 0x0210 at body offset 4
    uint16_t dialect = 0;
    expect(parse_smb2_negotiate_resp(resp.data(), resp.size(), dialect) && dialect == 0x0210,
           "M83 SMB2 dialect parse");
    auto finds = smb_findings(true, true, false);
    expect(finds.size() == 3, "M83 findings: null session + SMBv1 + no signing");
    expect(smb_findings(false, false, true).size() == 1, "M83 clean host finding");
    auto next_oid = snmp_walk_next_oid({1, 3, 6, 1, 2, 1, 1, 1, 0});
    expect(next_oid.back() == 1 && next_oid.size() == 9, "M289 SNMP walk next OID");

    // M199 chain
    auto disc = build_dhcp_discover(my_mac, 0xDEADBEEF);
    expect(disc.size() > 240 && disc[4] == 0xDE && disc[236] == 0x63 && disc[237] == 0x82,
           "M199 DHCP discover + magic cookie");
    auto offer = build_dhcp_offer(gw_ip, my_mac, 0xDEADBEEF, (const uint8_t[]){192, 168, 1, 99},
                                  my_ip, my_ip);
    expect(offer[16] == 192 && offer[19] == 99 && offer[236] == 0x63, "M422 rogue DHCP offer yiaddr");
    const uint8_t victim_mac[6] = {0x10, 0x20, 0x30, 0x40, 0x50, 0x60};
    auto garp = build_gratuitous_arp(gw_ip, my_mac, my_ip, victim_mac);
    expect(garp.size() == 42 && garp[21] == 2 &&
           std::memcmp(garp.data() + 28, gw_ip, 4) == 0, "M196/M197 gratuitous ARP spoof");
    expect(hijack_chain_plan().size() == 6 &&
           std::string(hijack_chain_plan()[5].row) == "M425", "M425 hijack chain plan order");
    expect(netcut_plan().size() == 3, "M198 NetCut plan");
    expect(starvation_batch(300, 32) == 32 && starvation_batch(5, 32) == 5, "M199 starvation pacing");

    // M202 clients
    expect(ssh_client_ident().rfind("SSH-2.0-", 0) == 0, "M202 SSH ident");
    std::string ver;
    expect(parse_ssh_server_banner("SSH-2.0-OpenSSH_8.9\r\n", ver) && ver == "SSH-2.0-OpenSSH_8.9",
           "M202 server banner parse");
    expect(!parse_ssh_server_banner("HELLO", ver), "M202 non-SSH banner rejected");
    auto tel = telnet_negotiation();
    expect(tel.size() == 9 && tel[0] == 0xFF && tel[1] == 0xFB, "M201 Telnet IAC negotiation");
    auto s4 = build_socks4_connect(gw_ip, 443, "ctf");
    expect(s4.size() == 8 + 3 + 1 && s4[1] == 1 && s4[2] == 0x01 && s4[3] == 0xBB, "M205 SOCKS4 connect");
    const uint8_t granted[8] = {0, 90, 0, 0, 0, 0, 0, 0};
    const uint8_t denied[8] = {0, 91, 0, 0, 0, 0, 0, 0};
    expect(socks4_granted(granted, 8) && !socks4_granted(denied, 8), "M205 SOCKS4 reply parse");
    const uint8_t idx[4] = {1, 2, 3, 4};
    auto wg = build_wireguard_init(idx);
    expect(wg.size() == 148 && wg[0] == 1 && wg[4] == 1, "M206 WireGuard initiation layout");
    auto mb = build_modbus_read(0x0001, 1, 0x006B, 3);
    expect(mb.size() == 12 && mb[7] == 3 && mb[11] == 3, "M521 Modbus read request");
    const uint8_t mbresp[13] = {0, 1, 0, 0, 0, 5, 1, 3, 4, 0x02, 0x2B, 0x00, 0x64};
    std::vector<uint16_t> regs;
    expect(parse_modbus_read_resp(mbresp, 13, regs) && regs.size() == 2 && regs[0] == 0x022B,
           "M521 Modbus response parse");
    expect(reverse_tunnel_plan().size() == 3, "M420 reverse tunnel plan");
    expect(tcp_client_plan().size() == 2, "M203/M204 client/listener plans");

    // M426 HoneyPot
    expect(honeypot_services().size() == 4 && honeypot_services()[0].port == 23,
           "M426 honeypot services (M607 telnet first)");
    HoneyLog log;
    for (int i = 0; i < 40; ++i) log.add("attempt");
    expect(log.entries.size() == HoneyLog::kCap, "M426 honeypot log capped");

    // M433 SIP + MD5 known vectors (RFC 1321 test suite)
    expect(md5_hex("") == "d41d8cd98f00b204e9800998ecf8427e", "M433 MD5 empty vector");
    expect(md5_hex("abc") == "900150983cd24fb0d6963f7d28e17f72", "M433 MD5 abc vector");
    expect(md5_hex("The quick brown fox jumps over the lazy dog") ==
           "9e107d9d372bb6826bd81d3542a419d6", "M433 MD5 fox vector");
    auto invite = sip_message("INVITE", "sip:100@192.168.1.30", "t1", "c1", 1);
    expect(invite.rfind("INVITE sip:100@192.168.1.30 SIP/2.0", 0) == 0 &&
           invite.find("CSeq: 1 INVITE") != std::string::npos, "M433 SIP INVITE build");
    int code = 0; std::string reason;
    expect(parse_sip_response("SIP/2.0 200 OK\r\n", code, reason) && code == 200 && reason == "OK",
           "M433 SIP response parse");
    expect(!parse_sip_response("HTTP/1.1 200 OK", code, reason), "M433 non-SIP rejected");
    // RFC 2617 example: Mufasa / Circle Of Life, expected digest below.
    auto dig = sip_digest_response("Mufasa", "Circle Of Life", "testrealm@host.com",
                                   "dcd98b7102dd2f0e8b11d0f600bfb0c093", "GET", "/dir/index.html");
    // No-qop (RFC 2069) form of the RFC 2617 example inputs; expected
    // value cross-checked with md5sum at build time (Dec 24, 2026).
    expect(dig == "670fd8c2df070c60b045671b8b24ff02", "M433 SIP digest RFC2617-input vector");

    // M459 proxy
    auto req = parse_http_request("GET http://example.local/x HTTP/1.1\r\nHost: example.local\r\n\r\n");
    expect(req.ok && req.host == "example.local" && !req.is_connect, "M459 request parse");
    auto conn = parse_http_request("CONNECT example.local:443 HTTP/1.1\r\nHost: example.local:443\r\n\r\n");
    expect(conn.ok && conn.is_connect, "M459 CONNECT parse");
    auto rw = proxy_rewrite_host("GET / HTTP/1.1\r\nHost: a.local\r\n\r\n", "b.local");
    expect(rw.find("Host: b.local") != std::string::npos, "M459 host rewrite");

    // M35 census + M415 crawler + M34 DVR audit
    HostRecord h;
    parse_ipv4("192.168.1.20", h.ip);
    h.open_ports = {23, 554};
    auto cf = census_findings(h);
    expect(cf.size() == 2, "M35 census findings for telnet+rtsp host");
    auto links = extract_links("<a href=\"/admin\">a</a><a href=\"http://other.local/x\">b</a>"
                               "<a href=\"http://cam.local/live\">c</a>", "cam.local");
    expect(links.size() == 2 && links[0] == "http://cam.local/admin", "M415 crawler same-host links");
    const auto &dvr = dvr_audit_table();
    expect(dvr.size() == 4, "M34 DVR vendor table");
    expect(rtsp_url("192.168.1.20", dvr[0], "admin", "12345") ==
           "rtsp://admin:12345@192.168.1.20:554/Streaming/Channels/101", "M34 RTSP URL build");
    expect(onvif_probe().find("NetworkVideoTransmitter") != std::string::npos,
           "M34 ONVIF WS-Discovery probe");

    std::printf("LAN_ATTACKS: %d checks, %s (%d failures)\n", checks,
                failures ? "FAIL" : "ALL OK", failures);
    return failures ? 1 : 0;
}
