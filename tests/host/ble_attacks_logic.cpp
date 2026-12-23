// Host tests for the Lane 3 Red BLE Attacks pure logic
// (src/features/red/ble_attacks.cpp): per-OS spam payload builders,
// spoof/clone builders, the nRF24 BLE packet encoder round-trip,
// GATT explorer dump parsing + findings, WhisperPair verdict,
// SkeletonKey payload set, honeypot clone, and the HID report
// builders. Safety-line tests included: every builder refuses
// oversize/invalid input rather than emitting a malformed packet,
// and the CatDoS/Saturate plans carry their upstream gating shape
// (connect-flood / 20 ms + MAC rotation) as data, not side effects.
// Build & run:
//   g++ -std=c++17 -g -O1 -fsanitize=address,undefined \
//       -Isrc -Isrc/features tests/host/ble_attacks_logic.cpp \
//       src/features/red/ble_attacks.cpp -o /tmp/ble_attacks_logic \
//       && /tmp/ble_attacks_logic
#include "red/ble_attacks.h"

#include <cstdio>
#include <cstring>

static int failures = 0;
static void expect(bool cond, const char *what) {
    if (!cond) { std::printf("FAIL: %s\n", what); ++failures; }
    else std::printf("ok: %s\n", what);
}

using namespace redble;

// Find a manufacturer AD for `company` in a payload; returns body
// offset/length via out-params, or -1.
static int find_mfr(const std::vector<uint8_t> &p, uint16_t company,
                    std::size_t *off, std::size_t *len) {
    std::size_t i = 0;
    while (i + 1 < p.size()) {
        const std::size_t l = p[i];
        if (l == 0 || i + 1 + l > p.size()) return -1;
        if (p[i + 1] == 0xFF && l >= 3 &&
            p[i + 2] == (company & 0xFF) && p[i + 3] == (company >> 8)) {
            *off = i + 4;
            *len = l - 3;
            return 0;
        }
        i += 1 + l;
    }
    return -1;
}

static bool well_formed(const std::vector<uint8_t> &p) {
    if (p.empty() || p.size() > kMaxLegacyAdv) return false;
    std::size_t i = 0;
    while (i < p.size()) {
        const std::size_t l = p[i];
        if (l == 0 || i + 1 + l > p.size()) return false;
        i += 1 + l;
    }
    return i == p.size();
}

int main() {
    // ---- AD helpers: refuse overflow, never truncate silently
    {
        std::vector<uint8_t> out;
        uint8_t big[40] = {};
        expect(!ad_append(out, 0xFF, big, sizeof(big)),
               "SAFETY: oversize AD refused");
        expect(out.empty(), "refused AD leaves payload untouched");
    }

    // ---- M143 Apple spam: structure + selectable device types
    {
        std::size_t off = 0, len = 0;
        auto p = build_apple_spam(0, 1234);
        expect(well_formed(p), "M143 apple payload well-formed <=31B");
        expect(find_mfr(p, 0x004C, &off, &len) == 0, "M143 apple company ID");
        expect(len >= 4 && p[off] == 0x10, "M143 continuity type 0x10");
        expect(apple_device_type_count() >= 8, "M143 device type set present");
        auto p2 = build_apple_spam(1, 1234);
        expect(p2 != p, "M143 device type changes the packet");
        expect(build_apple_spam(9999, 1).empty(),
               "M143 bad device index refused");
    }

    // ---- M144 Swift Pair: Microsoft ID + custom name (M215 req)
    {
        std::size_t off = 0, len = 0;
        auto p = build_swiftpair_spam("ZebraScanner");
        expect(well_formed(p), "M144 payload well-formed");
        expect(find_mfr(p, 0x0006, &off, &len) == 0, "M144 microsoft company ID");
        expect(len >= 3 && p[off] == 0x03 && p[off + 1] == 0x00 &&
                   p[off + 2] == 0x80,
               "M144 swift pair beacon header");
        const std::string body(reinterpret_cast<const char *>(p.data() + off),
                               len);
        expect(body.find("ZebraScanner") != std::string::npos,
               "M144 custom device name carried (M215 requirement)");
        expect(build_swiftpair_spam(std::string(64, 'x')).empty(),
               "M144 overlong name refused, not truncated");
    }

    // ---- M145 Samsung
    {
        std::size_t off = 0, len = 0;
        auto p = build_samsung_spam(0x42, 7);
        expect(well_formed(p), "M145 payload well-formed");
        expect(find_mfr(p, 0x0075, &off, &len) == 0, "M145 samsung company ID");
        expect(len == 14 && p[off + 13] == 0x42, "M145 model byte carried");
    }

    // ---- M217 Android FastPair
    {
        auto p = build_android_spam(0xABCDEF);
        expect(well_formed(p), "M217 payload well-formed");
        bool svc = false;
        for (std::size_t i = 0; i + 1 < p.size();) {
            const std::size_t l = p[i];
            if (p[i + 1] == 0x16 && p[i + 2] == 0x2C && p[i + 3] == 0xFE &&
                p[i + 4] == 0xAB && p[i + 5] == 0xCD && p[i + 6] == 0xEF)
                svc = true;
            i += 1 + l;
        }
        expect(svc, "M217 FastPair service data 0xFE2C + BE model ID");
    }

    // ---- M146 Flipper mix cycles the per-OS winners deterministically
    {
        auto a = build_spam_payload(SpamMode::kFlipper, 8);
        auto b = build_spam_payload(SpamMode::kFlipper, 8);
        expect(a == b && well_formed(a), "M146 deterministic in seed");
        expect(build_spam_payload(SpamMode::kFlipper, 9) != a,
               "M146 seed varies the mix");
    }

    // ---- M219 custom spam: fits or refuses
    {
        const uint8_t small[4] = {1, 2, 3, 4};
        expect(well_formed(build_custom_spam(small, 4)), "M219 small payload ok");
        uint8_t big[30] = {};
        expect(build_custom_spam(big, sizeof(big)).empty(),
               "M219 oversize payload refused");
        expect(build_custom_spam(nullptr, 0).empty(), "M219 empty refused");
    }

    // ---- M416 PwnGrid + M577 pwnagotchi frame
    {
        std::size_t off = 0, len = 0;
        auto p = build_pwngrid_spam("unit-7", 1234);
        expect(well_formed(p), "M416 payload well-formed");
        expect(find_mfr(p, 0xFFFF, &off, &len) == 0, "M416 peer payload present");
        auto f = build_pwnagotchi_frame("unit-7", 55, 3600);
        expect(well_formed(f), "M577 befriending frame well-formed");
    }

    // ---- M547 SourApple crash: malformed-length property pinned
    {
        std::size_t off = 0, len = 0;
        auto p = build_sourapple_crash(99);
        expect(well_formed(p), "M547 outer AD well-formed (transmittable)");
        expect(find_mfr(p, 0x004C, &off, &len) == 0, "M547 apple company ID");
        expect(p[off] == 0x0F && p[off + 1] > len,
               "M547 declared length overruns body (CVE-2023-42941 class)");
        expect(build_sourapple_crash(99) == p, "M547 deterministic in seed");
    }

    // ---- Plans: M524 saturate + M519 CatDoS gating shape
    {
        const SpamPlan sat = spam_plan(SpamMode::kSaturate);
        expect(sat.interval_ms == 20 && sat.rotate_mac && !sat.connect_flood,
               "M524 plan: 20 ms + MAC rotation (upstream lab shape)");
        const SpamPlan dos = spam_plan(SpamMode::kCatDos);
        expect(dos.connect_flood, "M519 plan: connection flood, not adverts");
        const SpamPlan norm = spam_plan(SpamMode::kApple);
        expect(norm.interval_ms == 100 && !norm.rotate_mac,
               "M143 plan: plain 100 ms advert cycle");
    }

    // ---- M599 nRF24 encoder: preamble/AA + whiten/CRC round-trip
    {
        const uint8_t mac[6] = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66};
        auto adv = build_apple_spam(0, 5);
        auto pkt = nrf24_encode_advert(mac, adv.data(), adv.size(), 37);
        expect(!pkt.empty(), "M599 encode produces a stream");
        expect(pkt[0] == 0xAA && pkt[1] == 0xD6 && pkt[2] == 0xBE &&
                   pkt[3] == 0x89 && pkt[4] == 0x8E,
               "M599 preamble + BLE access address LSB-first");
        // De-whiten the PDU region and verify MAC reversal + CRC.
        std::vector<uint8_t> pdu(pkt.begin() + 5, pkt.end());
        ble_dewhiten(pdu.data(), pdu.size(), 37);
        expect(pdu[0] == 0x02, "M599 PDU type ADV_NONCONN_IND");
        expect(pdu[2] == 0x66 && pdu[7] == 0x11, "M599 MAC reversed on air");
        const std::size_t body = pdu.size() - 3;
        const uint32_t want = ble_crc24(pdu.data(), body);
        const uint32_t got = pdu[body] | (pdu[body + 1] << 8) |
                             (static_cast<uint32_t>(pdu[body + 2]) << 16);
        expect(want == got, "M599 CRC-24/BLE verifies after dewhitening");
        expect(nrf24_encode_advert(mac, adv.data(), adv.size(), 40).empty(),
               "M599 bad channel refused");
        uint8_t big[32] = {};
        expect(nrf24_encode_advert(mac, big, sizeof(big), 37).empty(),
               "M599 oversize payload refused");
    }

    // ---- M588 iBeacon + M495 clone
    {
        const uint8_t uuid[16] = {0xE2, 0xC5, 0x6D, 0xB5, 0xDF, 0xFB, 0x48,
                                  0xD2, 0xB0, 0x60, 0xD0, 0xF5, 0xA7, 0x10,
                                  0x96, 0xE0};
        std::size_t off = 0, len = 0;
        auto p = build_ibeacon(uuid, 100, 200, -59);
        expect(well_formed(p), "M588 iBeacon well-formed");
        expect(find_mfr(p, 0x004C, &off, &len) == 0 && p[off] == 0x02 &&
                   p[off + 1] == 0x15,
               "M588 iBeacon type/length");
        expect(p[off + 18] == 0 && p[off + 19] == 100 &&
                   p[off + 20] == 0 && p[off + 21] == 200,
               "M588 major/minor big-endian");
        CapturedAdvert cap;
        cap.payload = p;
        expect(build_clone_advert(cap) == p, "M495 clone re-emits verbatim");
        CapturedAdvert bad;
        bad.payload.assign(40, 0x01);
        expect(build_clone_advert(bad).empty(), "M495 oversize clone refused");
    }

    // ---- M87 FindMy + M522 Flock + M525 Matter
    {
        const uint8_t key[28] = {0xA1};
        auto f = build_findmy_advert(key, sizeof(key), 0x01);
        expect(well_formed(f), "M87 FindMy advert well-formed");
        std::size_t off = 0, len = 0;
        expect(find_mfr(f, 0x004C, &off, &len) == 0 && f[off] == 0x12 &&
                   f[off + 1] == 0x19,
               "M87 offline-finding type 0x12 len 0x19");
        expect(build_findmy_advert(nullptr, 0, 0).empty(), "M87 no key refused");

        auto fl = build_flock_sim();
        expect(well_formed(fl), "M522 flock sim well-formed");
        expect(find_mfr(fl, 0x09C8, &off, &len) == 0,
               "M522 flock company ID 0x09C8 (matches Blue fingerprint)");

        auto mt = build_matter_spoof(0x0ABC, 0xFFF1, 0x8000);
        expect(well_formed(mt), "M525 matter advert well-formed");
        bool ok = false;
        for (std::size_t i = 0; i + 1 < mt.size();) {
            const std::size_t l = mt[i];
            if (mt[i + 1] == 0x16 && mt[i + 2] == 0xF6 && mt[i + 3] == 0xFF &&
                mt[i + 5] == 0xBC && mt[i + 6] == 0x0A)
                ok = true;
            i += 1 + l;
        }
        expect(ok, "M525 service data 0xFFF6 + 12-bit discriminator");
    }

    // ---- M462 BitchatPoison: inner claimed length is the poison
    {
        std::size_t off = 0, len = 0;
        auto p = build_bitchat_poison(3);
        expect(well_formed(p), "M462 outer AD well-formed");
        expect(find_mfr(p, 0xFFFF, &off, &len) == 0 && p[off + 1] > len,
               "M462 inner nickname length oversized (poison)");
    }

    // ---- GATT explorer (M454): parse, dump round-trip, findings
    GattProfile prof;
    {
        const char *dump =
            "NAME Headset X\n"
            "MAC AA:BB:CC:DD:EE:FF\n"
            "SVC 0xFE2C 0x0010 0x0020\n"
            "CHR 0x1233 0x0012 0x0A\n"
            "CHR 0x1234 0x0014 0x08\n"
            "SVC 0x1800 0x0001 0x0005\n"
            "CHR 0x2A00 0x0003 0x02\n"
            "GARBAGE LINE\n";
        expect(parse_gatt_dump(dump, prof), "M454 dump parses");
        expect(prof.name == "Headset X" && prof.services.size() == 2,
               "M454 profile shape");
        expect(prof.has_service("0xFE2C"), "M454 FastPair service found");
        GattProfile back;
        expect(parse_gatt_dump(dump_gatt_profile(prof), back) &&
                   back.services.size() == 2 &&
                   back.services[0].chars.size() == 2,
               "M454 dump/parse round-trip");
        GattProfile none;
        expect(!parse_gatt_dump("nothing here\n", none),
               "M454 empty dump refused");
        auto finds = gatt_findings(prof);
        bool has_wp = false, has_write = false;
        for (const auto &f : finds) {
            if (std::strcmp(f.row, "M450") == 0) has_wp = true;
            if (std::strcmp(f.row, "M454") == 0 && f.actionable) has_write = true;
        }
        expect(has_wp, "M454 findings flag the WhisperPair surface");
        expect(has_write, "M454 findings flag writable chars");
    }

    // ---- M450 WhisperPair verdicts
    {
        expect(whisperpair_verdict(prof) == WhisperVerdict::kVulnerableShape,
               "M450 open key char = vulnerable shape");
        GattProfile locked;
        parse_gatt_dump("SVC 0xFE2C 0x0010 0x0020\nCHR 0x1234 0x0014 0x02\n",
                        locked);
        expect(whisperpair_verdict(locked) == WhisperVerdict::kLooksProtected,
               "M450 read-only key char = protected");
        GattProfile plain;
        parse_gatt_dump("SVC 0x1800 0x0001 0x0005\nCHR 0x2A00 0x0003 0x02\n",
                        plain);
        expect(whisperpair_verdict(plain) == WhisperVerdict::kNotFastPair,
               "M450 no FastPair = not applicable");
    }

    // ---- M70 honeypot clone + M71 SkeletonKey + M463 lock table
    {
        auto clone = honeypot_clone(prof, "Headset X (clone)");
        expect(clone.services.size() == prof.services.size() &&
                   clone.name == "Headset X (clone)" && clone.mac.empty(),
               "M70 clone copies services, new name, no source MAC");
        auto fuzz = skeletonkey_payloads();
        expect(fuzz.size() == 8, "M71 payload set size stable");
        expect(fuzz[0].empty() && fuzz[4].size() == 20 &&
                   fuzz[5].size() == 64,
               "M71 boundary payloads (empty / MTU / oversized)");
        expect(skeletonkey_payloads() == fuzz, "M71 deterministic set");
        expect(std::strcmp(lock_service_name("0xFEB7"),
                           "August / Yale lock service") == 0,
               "M463 known lock service named");
        expect(lock_service_name("0x1800")[0] == '\0',
               "M463 generic service is not a lock");
    }

    // ---- M221 suite scan over the same profile
    {
        auto s = suite_scan(prof);
        bool quick = false, chain = false, deep = false;
        for (const auto &f : s) {
            if (std::strcmp(f.suite, "Quick Vuln Scan") == 0 &&
                f.text.find("VULNERABLE SHAPE") != std::string::npos)
                quick = true;
            if (std::strcmp(f.suite, "Universal Attack Chain") == 0 &&
                f.text.find("WhisperPair") != std::string::npos)
                chain = true;
            if (std::strcmp(f.suite, "Deep Profiling") == 0) deep = true;
        }
        expect(quick, "M221 quick scan surfaces WhisperPair verdict");
        expect(chain, "M221 attack chain orders the follow-ups");
        expect(deep, "M221 deep profiling counts the profile");
    }

    // ---- M213 HID reports + M220 media + M526 mouse
    {
        HidKeyboardReport r;
        expect(hid_key_for_char('a', r) && r.key == 0x04 && r.modifier == 0,
               "M213 keycode for 'a'");
        expect(hid_key_for_char('A', r) && r.key == 0x04 && r.modifier == 0x02,
               "M213 shift folds into modifier");
        expect(!hid_key_for_char('\x01', r), "M213 unmapped char refused");
        auto bytes = keyboard_report_bytes({0x02, 0x04});
        expect(bytes.size() == 8 && bytes[0] == 0x02 && bytes[2] == 0x04,
               "M213 keyboard report shape (mod, res, key)");
        auto plan = hid_type_plan("ab");
        expect(plan.size() == 4 && plan[1].key == 0 && plan[3].key == 0,
               "M213 type plan interleaves releases");
        expect(consumer_usage_for("play_pause") == 0x00CD &&
                   consumer_usage_for("volume_up") == 0x00E9 &&
                   consumer_usage_for("bogus") == 0,
               "M220 media usages resolve, bogus = 0");
        auto media = consumer_report_bytes(0x00CD);
        expect(media.size() == 2 && media[0] == 0xCD && media[1] == 0x00,
               "M220 consumer report little-endian");
        auto mouse = mouse_report_bytes(0x01, -5, 10, -1);
        expect(mouse.size() == 4 && mouse[0] == 0x01 &&
                   mouse[1] == static_cast<uint8_t>(-5) &&
                   mouse[2] == 10 && mouse[3] == static_cast<uint8_t>(-1),
               "M526 mouse report shape");
    }

    // ---- M497 jammer plan + M454/M71 GATT write gate (lane completion)
    {
        auto jp = jammer_plan();
        expect(jp.shield_required && jp.channels[0]==37 && jp.channels[1]==38 && jp.channels[2]==39,
               "M497 jammer plan: adv channels 37/38/39, shield required");
        GattProfile prof;
        expect(parse_gatt_dump("SVC 0xFE2C 0x0001 0x0009\nCHR 0x2A00 0x0003 0x02\nCHR 0x2A01 0x0005 0x0C\n", prof),
               "M454 dump parses for write gate");
        expect(!gatt_char_writable(prof, "0x2A00"), "M454 read-only char refused by write gate");
        expect(gatt_char_writable(prof, "0x2A01"), "M454 writable char passes write gate");
        expect(!gatt_char_writable(prof, "0xFFFF"), "M454 unknown char refused by write gate");
    }



    std::printf("%s: %d failure(s)\n", failures ? "FAIL" : "PASS", failures);
    return failures ? 1 : 0;
}
