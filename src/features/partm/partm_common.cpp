#include "partm_common.h"

namespace ctf {

namespace {
AdapterState g_adapters;
}

const AdapterState &partm_adapters() { return g_adapters; }

void partm_adapters_set(const AdapterState &s) { g_adapters = s; }

bool partm_adapter_present(AdapterKind k) {
    return g_adapters.present[static_cast<int>(k)];
}

const char *partm_adapter_need_label(AdapterKind k) {
    switch (k) {
        case AdapterKind::kLfRfid: return "needs an LF RFID sensor";
        case AdapterKind::kNfc: return "needs an NFC sensor";
        case AdapterKind::kSubGhz: return "needs a sub-GHz sensor";
        case AdapterKind::kGps: return "needs a GPS sensor";
        case AdapterKind::kOneWire: return "needs a 1-Wire contact";
        case AdapterKind::kGsm: return "needs a GSM modem";
        case AdapterKind::kVibro: return "needs a vibration motor";
        case AdapterKind::kExpansion: return "needs an expansion module";
        case AdapterKind::kCount: break;
    }
    return "needs an adapter";
}

GateView partm_gate(AdapterKind k) {
    GateView v;
    v.visible = true;
    v.live = partm_adapter_present(k);
    v.label = v.live ? nullptr : partm_adapter_need_label(k);
    return v;
}

} // namespace ctf
