#include "features/scan/subghz_scan.h"

#include <cstdio>

// Band table + carrier classification (pure logic; the CC1101 SPI
// driver in subghz_scan.cpp feeds it measured hits). Classifications
// are band-level honesty: a carrier at 315 MHz in North America is
// TPMS/fob territory, not a decoded device — the detail text says
// what the band means, never a made-up decode (L1-15 renders these
// families as feed rows; decoding is the Red Sub-GHz lane's work).

const SubGhzBand kSubGhzBands[] = {
    {315000, "315 MHz"},
    {433920, "433.92 MHz"},
    {868000, "868 MHz"},
    {915000, "915 MHz"},
};
const std::size_t kSubGhzBandCount = sizeof(kSubGhzBands) / sizeof(kSubGhzBands[0]);

const char *subghz_classify(uint32_t freq_khz, int8_t rssi,
                            char *detail, std::size_t detail_cap) {
    const char *name = "Sub-GHz carrier";
    const char *note = "unclassified carrier";
    if (freq_khz >= 314000 && freq_khz <= 316000) {
        name = "TPMS / fob band signal";
        note = "TPMS / key fob band";
    } else if (freq_khz >= 433000 && freq_khz <= 435000) {
        name = "Key fob / garage signal";
        note = "key fob / garage / weather";
    } else if (freq_khz >= 867000 && freq_khz <= 870000) {
        name = "Sub-GHz sensor signal";
        note = "EU sensor / alarm band";
    } else if (freq_khz >= 902000 && freq_khz <= 928000) {
        name = "LoRa / sensor band signal";
        note = "LoRa / sensor band";
    }
    (void)rssi;
    if (detail != nullptr && detail_cap > 0) {
        // Band label with two decimals where the band is precise.
        if (freq_khz % 1000 == 0) {
            std::snprintf(detail, detail_cap, "%u MHz - %s",
                          static_cast<unsigned>(freq_khz / 1000), note);
        } else {
            std::snprintf(detail, detail_cap, "%u.%02u MHz - %s",
                          static_cast<unsigned>(freq_khz / 1000),
                          static_cast<unsigned>((freq_khz % 1000) / 10), note);
        }
    }
    return name;
}
