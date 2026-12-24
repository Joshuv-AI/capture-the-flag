#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

// Radio seam for the Red Wi-Fi Attacks + Capture module. On device the
// Wi-Fi TX/promiscuous path is bench-owed: wifi_available() returns
// false and a confirmed hold transmits/captures nothing and says so
// (never a fake positive). Under CTF_HOST_TEST the sim drives fakes.

namespace redwifi_adapter {

struct WifiRequest {
    char kind[16] = {};
    uint32_t frames = 0;
};

class WifiQueue {
public:
    static constexpr std::size_t kCapacity = 16;
    bool push(const WifiRequest &req);
    bool pop(WifiRequest &out);
    std::size_t size() const { return count_; }
    std::size_t dropped() const { return dropped_; }
private:
    WifiRequest buf_[kCapacity];
    std::size_t head_ = 0, count_ = 0, dropped_ = 0;
};

bool wifi_available();
bool capture_running();

#ifdef CTF_HOST_TEST
void sim_set_wifi_available(bool p);
void sim_set_capture_running(bool p);
#endif

}  // namespace redwifi_adapter
