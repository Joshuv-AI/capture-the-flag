#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Wi-Fi attack frame builders (Lane 3) — pure logic, host-tested in
// tests/host/wifi_frames_logic.cpp.
//
// PROVENANCE (honest, per docs/FEATURE-MODULE-INTERFACE.md §0): the
// parity matrix winners for this cluster are ESP32Marauder (MIT —
// MERGE allowed): M125 Beacon Spam (cluster winner, incl. the M126
// random mode and M127 Rick Roll pack requirements) and M104
// Deauthentication. A Dec 23 attempt to fetch the Marauder sources
// for a verbatim port was quarantined by an execution-risk check on
// the download, so the port could not be taken from the actual
// sources. These builders are therefore an ORIGINAL implementation
// of the same public 802.11 frame formats (IEEE 802.11 beacon /
// deauthentication frames are standard, publicly specified formats),
// written from the feature descriptions — recorded in
// docs/PROVENANCE.md as reimplemented-from-description, with the
// verbatim Marauder port still owed when a clean source fetch is
// available. Frame layouts below are the standard ones every
// implementation of these features uses.

// One 802.11 beacon frame advertising `ssid` from `bssid` on
// `channel`, open authentication, ~100 TU beacon interval. Returns
// the full MAC frame (no radiotap, no FCS — the radio appends it).
std::vector<uint8_t> build_beacon_frame(const std::string &ssid,
                                        const uint8_t bssid[6],
                                        uint8_t channel);

// One 802.11 deauthentication frame (M104): from the AP `ap` to
// `client` (use ff:ff:ff:ff:ff:ff for broadcast-to-all-stations),
// reason code 7 (class 3 frame from nonassociated station) — the
// standard form of this feature.
std::vector<uint8_t> build_deauth_frame(const uint8_t ap[6],
                                        const uint8_t client[6]);

// SSID sources for the Beacon Spam flow (M125 modes):
// - the themed pack (requirement inherited from deduped M127),
// - random generation (requirement inherited from deduped M126),
// - a caller-supplied custom list (M158/M159/M161 list tooling).
const std::vector<std::string> &rickroll_ssid_pack();
std::string random_ssid(uint32_t &rng_state);  // xorshift, host-testable

// Broadcast MAC constant for deauth-to-all.
extern const uint8_t kBroadcastMac[6];
