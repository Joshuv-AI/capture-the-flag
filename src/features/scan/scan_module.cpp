#include "app/feature_registry.h"
#include "features/scan/ble_scan.h"
#include "features/scan/subghz_scan.h"

// Scan module adapter — Lane 1's registry record. This is the ONLY
// wiring the BLE and sub-GHz producers need: the Live Feed drains
// every registered FeedSourceDef each tick (ui.cpp feed_poll_cb), so
// registering here puts BLE rows — and sub-GHz rows when the CC1101
// adapter is present (CTF_SUBGHZ_PRESENT) — into the feed with no
// ui.cpp edit (FEATURE-MODULE-INTERFACE.md §2/§4).
//
// No tiles: the Live Feed tile and the BLE Observe tile belong to the
// core module / Lane 2; this module is producers only.

namespace {

const FeedSourceDef kScanFeedSources[] = {
    {"ble", ble_scan_poll},
#ifdef CTF_SUBGHZ_PRESENT
    {"subghz", subghz_scan_poll},
#endif
};

const FeatureModule kScanModule = {
    "scan", nullptr, 0, nullptr, 0, nullptr, 0,
    kScanFeedSources, CTF_ARRAY_LEN(kScanFeedSources),
    nullptr, 0,
};

}  // namespace

CTF_REGISTER_MODULE(kScanModule);
