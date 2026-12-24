#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

// Socket seam for the Red LAN & Network module. On device the LAN
// socket path (station-mode lwIP work) is bench-owed: lan_available()
// returns false and a confirmed hold sends nothing and says so (never
// a fake positive). Under CTF_HOST_TEST the sim drives fakes, including
// a scripted host inventory for the census/recon screens.

namespace redlan_adapter {

struct LanRequest {
    char kind[16] = {};
    uint32_t packets = 0;
};

class LanQueue {
public:
    static constexpr std::size_t kCapacity = 16;
    bool push(const LanRequest &req);
    bool pop(LanRequest &out);
    std::size_t size() const { return count_; }
    std::size_t dropped() const { return dropped_; }
private:
    LanRequest buf_[kCapacity];
    std::size_t head_ = 0, count_ = 0, dropped_ = 0;
};

bool lan_available();
bool peer_host_present();
std::string peer_host_dump();

#ifdef CTF_HOST_TEST
void sim_set_lan_available(bool p);
void sim_set_peer_host(const char *dump);
#endif

}  // namespace redlan_adapter
