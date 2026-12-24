#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Red LAN & Network — pure logic core (Lane 8, Dec 24, 2026).
// LVGL-free and socket-free: packet builders, parsers, planners and
// stores, host-tested in tests/host/lan_attacks_logic.cpp. Socket work
// lives behind redlan_adapter.h; screens in redlan_module.cpp.
//
// PROVENANCE: upstream winner sources are NOT vendored in this repo
// (same state the BLE/Wi-Fi waves recorded), so these are behavior
// reimplementations from the winners' published feature sets and the
// public protocol specifications (RFC 826 ARP, RFC 2131 DHCP, RFC
// 1035 DNS, UPnP/SOAP, SMB2, RFC 4120-adjacent NTLM docs, Modbus TCP,
// SIP RFC 3261, LDAP RFC 4511 BER). Verbatim ports remain owed.
// Winners per anchor (PARITY-MATRIX):
//   M35  Pocket Shodan        Original (ours); M415 crawler req
//   M82  Responder/NTLM       Evil-M5Project (MIT); reqs M429 WPAD,
//        M444 Autodiscover, M287 DNS sinkhole, M370 cred capture,
//        M435 SSDP poisoner
//   M83  SMB explorer         Evil-M5Project (MIT); req M289 SNMP walk
//   M149 ARP scan             ESP32Marauder (MIT) — LAN discovery
//        winner; reqs M148 ping, M150 port scan, M282 GhostESP
//        service suite, M283 passive name sniff, M371 DIAL,
//        M439/M440 UPnP, M441 LDAPDump, M602 SSDP/UPnP scan
//   M199 DHCP Starvation      Bruce (AGPL-3.0) — starvation winner;
//        chain M196/M197 ARP spoof/poison, M198 NetCut, M200 MAC
//        flood, M422/M423 rogue DHCP, M424 Switch DNS, M425 hijack
//   M202 SSH client           Bruce (AGPL-3.0); flow M201 Telnet,
//        M203 TCP client, M204 TCP listener, M205 SOCKS4, M206
//        WireGuard, M420 reverse tunnel, M521 Modbus TCP
//   M426 HoneyPot             Evil-M5Project (MIT); req M607 fake Telnet
//   M433 SIP Toolkit          Evil-M5Project (MIT)
//   M459 MITM Proxy           Evil-M5Project (MIT)
//   M34  NVR/DVR Audit        flow-step (NAV: M31 Camera Census home;
//        counted in this family's 37 per COMPLETION addendum)
// Blue pairs (CR-7) named on every screen: M20 network detection
// family / M23 rogue-server detection requirements.

namespace redlan {

// ---------- IPv4 helpers ----------
bool parse_ipv4(const std::string &s, uint8_t out[4]);
std::string ipv4_str(const uint8_t ip[4]);
uint32_t ipv4_u32(const uint8_t ip[4]);
void u32_ipv4(uint32_t v, uint8_t out[4]);
bool same_subnet(const uint8_t a[4], const uint8_t b[4], const uint8_t mask[4]);
// Host addresses of a subnet, capped (never enumerate a WAN by accident).
std::vector<std::array<uint8_t, 4>> subnet_hosts(const uint8_t ip[4],
                                                 const uint8_t mask[4],
                                                 std::size_t cap);
uint16_t ip_checksum(const uint8_t *data, std::size_t len);
std::string mac_str(const uint8_t m[6]);
void next_mac(uint8_t mac[6], uint32_t &rng);  // locally-administered, unicast

// ---------- M149 LAN Recon (+ M148, M150) ----------
std::vector<uint8_t> build_arp_request(const uint8_t my_mac[6],
                                       const uint8_t my_ip[4],
                                       const uint8_t target_ip[4]);
// Parse an ARP reply -> (sender MAC, sender IP). False if not a reply.
bool parse_arp_reply(const uint8_t *pkt, std::size_t len,
                     uint8_t mac_out[6], uint8_t ip_out[4]);
std::vector<uint8_t> build_icmp_echo(const uint8_t my_ip[4],
                                     const uint8_t dst_ip[4],
                                     uint16_t id, uint16_t seq);  // M148, full IPv4 pkt
struct PortInfo { uint16_t port; const char *service; };
const std::vector<PortInfo> &common_ports();  // M150 scan set
const char *service_name(uint16_t port);
struct HostRecord {  // one census row (M35/M149 share the record)
    uint8_t ip[4] = {}; uint8_t mac[6] = {};
    std::string hostname, banner, service;
    std::vector<uint16_t> open_ports;
};

// ---------- M282 service discovery + M283 passive names ----------
std::vector<uint8_t> build_dns_query(uint16_t id, const std::string &name,
                                     uint16_t qtype);  // wire format, RD set
std::vector<uint8_t> build_mdns_query(const std::string &service);  // _services._dns-sd._udp.local
std::vector<uint8_t> build_nbns_query(const std::string &name);     // NetBIOS name query
std::vector<uint8_t> build_snmp_get(const std::string &community,
                                    const std::vector<uint32_t> &oid);  // sysDescr GET
// Extract a printable name (mDNS/NBNS/LLMNR) from a raw packet, "" if none.
std::string passive_name_from_packet(const uint8_t *pkt, std::size_t len);
std::string parse_http_banner(const uint8_t *data, std::size_t len);  // Server: line
// ---------- M371 DIAL / M602 SSDP / M439+M440 UPnP ----------
std::vector<uint8_t> build_ssdp_search(const char *st);  // M-SEARCH bytes (as text packet)
bool parse_ssdp_response(const std::string &text, std::string &location,
                         std::string &st_out);
std::string dial_app_url(const std::string &location_base, const std::string &app);
std::string upnp_add_port_mapping(const std::string &control_url_path,
                                  uint16_t ext_port, const std::string &int_ip,
                                  uint16_t int_port, const std::string &desc);  // SOAP body
std::string upnp_list_mappings_request(const std::string &control_url_path);
// ---------- M441 LDAPDump ----------
std::vector<uint8_t> build_ldap_search(const std::string &base_dn);  // BER searchRequest
bool ldap_is_search_done(const uint8_t *pkt, std::size_t len);

// ---------- M82 Responder & Poison (+ reqs) ----------
enum class PoisonProto { kLlmnr, kNbns, kMdns, kDhcpV6, kWpad };
bool should_poison(PoisonProto p, const std::string &queried_name,
                   const std::vector<std::string> &deny_list);
const char *poison_proto_name(PoisonProto p);
std::vector<uint8_t> build_llmnr_response(uint16_t id, const std::string &name,
                                          const uint8_t my_ip[4]);
// NTLM: parse a type-2 challenge / type-3 response blob.
struct NtlmInfo { bool ok = false; std::string domain, user, workstation; };
NtlmInfo parse_ntlm_type3(const uint8_t *blob, std::size_t len);
std::string hashcat_ntlmv2(const NtlmInfo &i, const std::string &challenge_hex,
                           const std::string &response_hex);
std::string wpad_dat_body(const std::string &proxy_host, uint16_t proxy_port);  // M429
bool sinkhole_answers(const std::string &qname,
                      const std::vector<std::string> &block_list);  // M287
// M370 credential capture parsers (own LAN / lab only).
std::string tls_sni_from_client_hello(const uint8_t *pkt, std::size_t len);
bool http_basic_auth(const std::string &headers, std::string &user, std::string &pass);
bool ftp_cred_line(const std::string &line, std::string &verb, std::string &value);
std::vector<std::string> ssdp_poison_plan();  // M435 steps as data

// ---------- M83 SMB explorer (+ M289 req) ----------
std::vector<uint8_t> build_smb2_negotiate();  // SMB2 NEGOTIATE request
bool parse_smb2_negotiate_resp(const uint8_t *pkt, std::size_t len,
                               uint16_t &dialect_out);
std::vector<std::string> smb_findings(bool null_session_ok, bool smb1_enabled,
                                      bool signing_required);
std::vector<uint32_t> snmp_walk_next_oid(const std::vector<uint32_t> &oid);  // M289 step

// ---------- M199 Hijack Chain (+ M196–M200, M422–M425) ----------
std::vector<uint8_t> build_dhcp_discover(const uint8_t mac[6], uint32_t xid);
std::vector<uint8_t> build_dhcp_offer(const uint8_t server_ip[4],
                                      const uint8_t client_mac[6], uint32_t xid,
                                      const uint8_t offered_ip[4],
                                      const uint8_t gateway_ip[4],
                                      const uint8_t dns_ip[4]);  // M422/M423 rogue server
std::vector<uint8_t> build_gratuitous_arp(const uint8_t spoof_ip[4],
                                          const uint8_t my_mac[6],
                                          const uint8_t target_ip[4],
                                          const uint8_t target_mac[6]);  // M196/M197
struct ChainStep { const char *row; const char *what; };
const std::vector<ChainStep> &hijack_chain_plan();  // M425 ordered chain
std::vector<ChainStep> netcut_plan();               // M198 as data
std::size_t starvation_batch(std::size_t pool_remaining, std::size_t batch_cap);  // M199 pacing

// ---------- M202 Tunnels & Clients (+ flow-steps) ----------
std::string ssh_client_ident();  // "SSH-2.0-..." line (M202)
bool parse_ssh_server_banner(const std::string &line, std::string &version_out);
std::vector<uint8_t> telnet_negotiation();  // M201 IAC WILL/DO starter set
std::vector<uint8_t> build_socks4_connect(const uint8_t dst_ip[4], uint16_t port,
                                          const std::string &user);  // M205
bool socks4_granted(const uint8_t *resp, std::size_t len);
std::vector<uint8_t> build_wireguard_init(const uint8_t sender_index[4]);  // M206, 148B layout
std::vector<uint8_t> build_modbus_read(uint16_t txn, uint8_t unit, uint16_t addr,
                                       uint16_t count);  // M521 FC3
bool parse_modbus_read_resp(const uint8_t *pkt, std::size_t len,
                            std::vector<uint16_t> &regs_out);
std::vector<ChainStep> reverse_tunnel_plan();  // M420 as data
std::vector<ChainStep> tcp_client_plan();      // M203/M204 as data

// ---------- M426 HoneyPot (+ M607 fake Telnet req) ----------
struct HoneyService { uint16_t port; const char *name; const char *banner; };
const std::vector<HoneyService> &honeypot_services();
struct HoneyLog {
    std::vector<std::string> entries;
    static constexpr std::size_t kCap = 32;
    bool add(const std::string &e);
    void clear() { entries.clear(); }
};

// ---------- M433 SIP Toolkit ----------
std::string sip_message(const char *method, const std::string &uri,
                        const std::string &from_tag, const std::string &call_id,
                        int cseq, const std::string &extra_headers = "");
bool parse_sip_response(const std::string &text, int &code_out, std::string &reason_out);
std::string md5_hex(const std::string &input);  // RFC 1321, for SIP digest
std::string sip_digest_response(const std::string &user, const std::string &pass,
                                const std::string &realm, const std::string &nonce,
                                const char *method, const std::string &uri);

// ---------- M459 MITM Proxy ----------
struct HttpRequest { bool ok = false; std::string method, host, path; bool is_connect = false; };
HttpRequest parse_http_request(const std::string &head);
std::string proxy_rewrite_host(const std::string &head, const std::string &new_host);

// ---------- M35 Pocket Shodan (+ M415) + M34 ----------
std::vector<std::string> census_findings(const HostRecord &h);
std::vector<std::string> extract_links(const std::string &html,
                                       const std::string &base_host);  // M415 crawler step
struct DvrTarget { const char *vendor_kw; const char *rtsp_path; std::vector<std::string> defaults; };
const std::vector<DvrTarget> &dvr_audit_table();  // M34
std::string rtsp_url(const std::string &host, const DvrTarget &t,
                     const std::string &user, const std::string &pass);
std::string onvif_probe();  // WS-Discovery Probe SOAP (M34)

}  // namespace redlan
