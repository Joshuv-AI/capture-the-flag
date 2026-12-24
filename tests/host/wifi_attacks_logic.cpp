// Host tests for the Red Wi-Fi Attacks + Capture logic core (34 rows).
// Build & run:
//   g++ -std=c++17 -g -O1 -fsanitize=address,undefined -Isrc/features \
//       tests/host/wifi_attacks_logic.cpp src/features/red/wifi_attacks.cpp \
//       src/features/red/wifi_frames.cpp -o /tmp/wifi_attacks_logic && /tmp/wifi_attacks_logic
#include "red/wifi_attacks.h"
#include "red/wifi_frames.h"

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
    using namespace redwifi;
    const uint8_t ap_mac[6] = {0xAA, 0xBB, 0xCC, 0x11, 0x22, 0x33};
    const uint8_t sta_mac[6] = {0x10, 0x20, 0x30, 0x40, 0x50, 0x60};

    // MAC helpers
    uint8_t parsed[6];
    expect(parse_mac("aa:bb:cc:11:22:33", parsed) && mac_eq(parsed, ap_mac), "parse_mac round-trip");
    expect(mac_str(ap_mac) == "aa:bb:cc:11:22:33", "mac_str");
    expect(!parse_mac("aa:bb:cc:11:22", parsed), "parse_mac rejects short");

    // M81 Karma / M408 Twin / M278 auto-spawn
    ProbeObs named{ {}, "HomeNet" };
    std::memcpy(named.station, sta_mac, 6);
    ProbeObs wild{ {}, "" };
    expect(karma_responds(named, false), "M81 karma answers named probe");
    expect(!karma_responds(wild, false), "M81 karma ignores wildcard probe (non-aggressive)");
    expect(karma_responds(wild, true), "M81 karma aggressive answers wildcard");
    ApInfo target; target.ssid = "HomeNet"; target.channel = 6;
    std::memcpy(target.bssid, ap_mac, 6);
    auto twin = evil_twin_plan(target, true);
    expect(twin.clone.ssid == "HomeNet" && twin.deauth_first && twin.twin_channel == 6,
           "M408 evil twin plan clones target");
    std::vector<ProbeObs> probes;
    for (int i = 0; i < 3; ++i) {
        ProbeObs p; p.ssid = "HomeNet";
        std::memset(p.station, 0x10 + i, 6);
        probes.push_back(p);
    }
    probes.push_back(probes[0]);  // duplicate station must not count twice
    expect(twin_auto_spawn(probes, "HomeNet", 3), "M278 auto-spawn at 3 distinct stations");
    expect(!twin_auto_spawn(probes, "HomeNet", 4), "M278 no spawn below threshold");

    // M84 set: M452 WPS, M207 creds, surface, M273 plan
    expect(wps_pin_complete("1234567") == "12345670", "M452 WPS checksum digit");
    expect(wps_pin_valid("12345670"), "M452 WPS valid pin");
    expect(!wps_pin_valid("12345671"), "M452 WPS invalid pin rejected");
    expect(!wps_pin_valid("1234567"), "M452 WPS short pin rejected");
    auto creds = default_creds_for("NETGEAR R7000");
    expect(!creds.empty() && creds[0] == "admin:password", "M207 netgear defaults");
    expect(default_creds_for("unknown-vendor").empty(), "M207 unknown vendor = none");
    SecInfo s2; s2.wpa2 = true;
    auto surf = attack_surface(s2);
    expect(surf.size() == 1 && surf[0].find("M84") != std::string::npos, "M84 WPA2 surface finding");
    SecInfo s3; s3.wpa3 = true; s3.pmf = true; s3.wps = true;
    expect(attack_surface(s3).size() == 2, "M84 WPA3+PMF+WPS findings");
    expect(gtk_test_plan().size() == 4, "M273 GTK plan has 4 steps");

    // M101 Evil Portal
    std::string why;
    PortalConfig good{"LabNet", "", "generic-login"};
    expect(portal_config_valid(good, why), "M101 open portal config valid");
    PortalConfig badpw{"LabNet", "short", "generic-login"};
    expect(!portal_config_valid(badpw, why) && !why.empty(), "M101 short AP password rejected");
    PortalConfig badt{"LabNet", "", "no-such-template"};
    expect(!portal_config_valid(badt, why), "M101 unknown template rejected");
    CredStore store;
    expect(store.add("user1", "pass1") && store.dump() == "user1:pass1\n", "M398 cred store dump");
    for (int i = 0; i < 40; ++i) store.add("u", "p");
    expect(store.entries.size() == CredStore::kCap, "M398 cred store capped at 32");
    store.clear();
    expect(store.entries.empty(), "M399 cred store delete-all");

    // M104 flow steps
    auto logoff = build_eapol_logoff(ap_mac, sta_mac);
    expect(logoff.size() == 36 && logoff[30] == 0x88 && logoff[31] == 0x8E,
           "M274 EAPOL logoff frame shape (SNAP 0x888E)");
    expect(logoff[33] == 0x02, "M274 EAPOL type = logoff");
    expect(dos_variants().size() == 4, "M583 DoS variants listed");
    auto sel = select_targets(5, {true, false, true, false, true});
    expect(sel.size() == 3 && sel[0] == 0 && sel[2] == 4, "M163/M164 target selection");

    // M125 flow steps
    SsidList list;
    expect(list.add("Alpha") && !list.add(""), "M158 add SSID + reject empty");
    uint32_t rng = 7;
    list.generate(3, rng);
    expect(list.ssids.size() == 4, "M159 generate SSIDs");
    std::string saved = list.save();
    SsidList loaded;
    expect(loaded.load(saved) && loaded.ssids == list.ssids, "M161 save/load round-trip");
    expect(!loaded.load(std::string(40, 'x')), "M161 load rejects oversize SSID line");
    std::vector<ApInfo> aps = {target};
    auto clones = clone_spam_ssids(aps);
    expect(clones.size() == 1 && clones[0] == "HomeNet [2]", "M129 AP clone spam SSIDs");
    auto probe = build_probe_request(sta_mac, "HomeNet");
    expect(probe[0] == 0x40 && probe.size() == 24 + 2 + 7 + 9, "M128 probe request frame");

    // M132 set
    auto csa = build_csa_action(ap_mac, kBroadcastMac, 11, 3);
    expect(csa.size() == 24 + 7 && csa[24] == 0 && csa[25] == 4 && csa[29] == 11,
           "M132 CSA action frame");
    ApInfo bap; bap.ssid = "Net"; bap.channel = 1;
    std::memcpy(bap.bssid, ap_mac, 6);
    auto bc = build_beacon_csa(bap, 11, 2);
    expect(bc[bc.size() - 5] == 36 && bc[bc.size() - 2] == 11, "M132 beacon CSA IE appended");
    auto badmic = build_bad_eapol(BadMsg::kBadMic, ap_mac, sta_mac);
    auto good1 = build_bad_eapol(BadMsg::kBadReplay, ap_mac, sta_mac);
    expect(badmic.size() == 4 + 95 && badmic != good1, "M130 bad-message variants differ");
    expect(std::string(bad_msg_name(BadMsg::kTruncated)) == "truncated key data", "M130 variant names");
    expect(build_bad_eapol(BadMsg::kTruncated, ap_mac, sta_mac).size() == 44,
           "M130 truncated variant is shorter");
    expect(assoc_sleep_plan().size() == 4, "M131 assoc sleep plan");
    auto q = quiet_ie(1, 2, 200, 0);
    expect(q.size() == 8 && q[0] == 40 && q[4] == 200, "M133 quiet IE bytes");

    // M436 SkyJack
    ApInfo drone; drone.ssid = "AR.Drone2-9";
    const uint8_t parrot[6] = {0x00, 0x12, 0x1C, 9, 9, 9};
    std::memcpy(drone.bssid, parrot, 6);
    auto hit = identify_drone(drone);
    expect(hit.drone && std::string(hit.vendor) == "Parrot", "M436 drone by OUI");
    ApInfo plain; plain.ssid = "CoffeeShop";
    std::memcpy(plain.bssid, ap_mac, 6);
    expect(!identify_drone(plain).drone, "M436 non-drone AP not flagged");
    ApInfo dji; dji.ssid = "DJI-Mavic-1";
    std::memcpy(dji.bssid, ap_mac, 6);
    expect(identify_drone(dji).drone, "M436 drone by SSID pattern");
    expect(skyjack_plan(drone).size() == 3, "M436 takeover plan steps");

    // M90 PCAP + M279 metadata
    auto hdr = pcap_global_header();
    expect(hdr.size() == 24 && hdr[0] == 0xD4 && hdr[1] == 0xC3, "M90 pcap magic (LE write)");
    expect(hdr[20] == 105 && hdr[21] == 0, "M90 linktype 105");
    auto ble_hdr = pcap_global_header_linktype(kPcapBleLinktype);
    expect(ble_hdr[20] == 0 && ble_hdr[21] == 1, "M294 BLE linktype 256");
    std::vector<uint8_t> pcap = hdr;
    const uint8_t frame[4] = {0xB4, 0, 0, 0};  // control frame, subtype 11 = RTS
    pcap_append_record(pcap, 10, 20, frame, 4);
    expect(pcap.size() == 24 + 16 + 4 && pcap[24] == 10, "M90 pcap record append");
    auto meta = meta_from_frame(frame, 4, -42, 6);
    expect(meta.rts && !meta.cts && meta.rssi == -42 && meta.channel == 6,
           "M279 RTS control-frame metadata");
    const uint8_t dataf[2] = {0x08, 0};
    expect(!meta_from_frame(dataf, 2, -1, 1).rts, "M279 data frame not RTS");

    // M91 PMKID / handshake / M106 / M581
    // Build a minimal RSN IE body: ver(2) group(4) pairwise count=1 +1 suite,
    // AKM count=1 +1 suite, caps(2), PMKID count=1 + 16 bytes.
    std::vector<uint8_t> rsn = {1, 0, 0x00, 0x0F, 0xAC, 0x04, 1, 0, 0x00, 0x0F, 0xAC, 0x02,
                                1, 0, 0x00, 0x0F, 0xAC, 0x02, 0, 0, 1, 0};
    uint8_t pmkid_bytes[16];
    for (int i = 0; i < 16; ++i) { pmkid_bytes[i] = static_cast<uint8_t>(0xA0 + i); rsn.push_back(pmkid_bytes[i]); }
    uint8_t got[16];
    expect(extract_pmkid(rsn.data(), rsn.size(), got) && std::memcmp(got, pmkid_bytes, 16) == 0,
           "M91 PMKID extraction");
    std::vector<uint8_t> rsn_none(rsn.begin(), rsn.end() - 17);
    rsn_none.push_back(0); rsn_none.push_back(0);
    expect(!extract_pmkid(rsn_none.data(), rsn_none.size(), got), "M91 no PMKID -> false");
    HandshakeTracker ht;
    ht.feed(1); ht.feed(2);
    expect(ht.crackable() && !ht.complete(), "M91 msgs 1+2 crackable, not complete");
    ht.feed(3); ht.feed(4);
    expect(ht.complete(), "M91 full handshake complete");
    ht.reset();
    expect(!ht.crackable(), "M91 tracker reset");
    ApInfo secured; secured.open = false;
    ApInfo open_ap; open_ap.open = true;
    expect(auto_capture_worth_it(secured, true) && !auto_capture_worth_it(open_ap, true) &&
           !auto_capture_worth_it(secured, false), "M106 auto-capture decision");
    auto line = hashcat_22000_pmkid(pmkid_bytes, ap_mac, sta_mac, "TestNet");
    expect(line.rfind("WPA*02*a0a1a2a3a4a5a6a7a8a9aaabacadaeaf*aabbcc112233*102030405060*", 0) == 0,
           "M581 hashcat 22000 PMKID line");

    // M99 serial chunks (+ M295 shape via linktype header above)
    auto chunks = serial_chunks(pcap, 16);
    expect(chunks.size() == 3 && chunks[0].size() == 16 && chunks[2].size() == 12,
           "M99 serial chunking");
    std::vector<uint8_t> joined;
    for (auto &c : chunks) joined.insert(joined.end(), c.begin(), c.end());
    expect(joined == pcap, "M99 chunks reassemble to the capture");
    expect(serial_chunks(pcap, 0).empty(), "M99 zero chunk size = no chunks");

    std::printf("WIFI_ATTACKS: %d checks, %s (%d failures)\n", checks,
                failures ? "FAIL" : "ALL OK", failures);
    return failures ? 1 : 0;
}
