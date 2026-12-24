#pragma once
// Lane 5 (Part M, Flipper parity M635-M671) shared platform glue.
//
// Adapter model for the SPEC-LOCKED Adapter Detection & Gray-Out Rule
// (Dec 24, 2026): every adapter-gated sub-feature in this lane asks
// partm_adapter_present() and renders VISIBLE-BUT-GRAYED with a
// general sensor-type label (partm_adapter_need_label) when the
// adapter is absent; the baseline of each feature keeps working.
// Labels name a TYPE of sensor in general words only - never a model,
// part number, or brand (rule 3). Detection itself is bench glue: on
// device the flags come from the adapter probe; in the host sim and
// in tests they are set with partm_adapters_set().
#include <cstdint>

namespace ctf {

enum class AdapterKind : uint8_t {
    kLfRfid = 0,  // 125 kHz LF front-end (M643-M645, M671)
    kNfc,         // 13.56 MHz NFC front-end (M638-M642)
    kSubGhz,      // sub-GHz radio (M646-M654)
    kGps,         // GPS receiver (M652)
    kOneWire,     // 1-Wire contact + sensors (M655, M656)
    kGsm,         // GSM modem (M661)
    kVibro,       // vibration motor (M669)
    kExpansion,   // expansion module bus (M663)
    kCount
};

struct AdapterState {
    bool present[static_cast<int>(AdapterKind::kCount)] = {};
};

const AdapterState &partm_adapters();
void partm_adapters_set(const AdapterState &s);
bool partm_adapter_present(AdapterKind k);
// General-words label for a grayed sub-feature, e.g. "needs an LF RFID
// sensor". Never a model/part/brand (Adapter Rule 3).
const char *partm_adapter_need_label(AdapterKind k);

// Gray-out render decision shared by every Part M screen: a gated
// sub-feature is shown (never hidden) and is interactive only when
// its adapter is present.
struct GateView {
    bool visible;      // always true - gray-out rule: never hide
    bool live;         // adapter present -> full color / tappable
    const char *label; // need-label when !live, nullptr when live
};
GateView partm_gate(AdapterKind k);

} // namespace ctf
