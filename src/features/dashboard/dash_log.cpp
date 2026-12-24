#include "features/dashboard/dash_log.h"

#include <cstdio>

// No firmware version macro exists in the repo yet; when the platform
// gains one it wins over this fallback.
#ifndef CTF_FIRMWARE_VERSION
#define CTF_FIRMWARE_VERSION "dev"
#endif

namespace ctf {
namespace dash {

const char *rec_type_name(RecType t) {
    switch (t) {
        case RecType::kDetection: return "detection";
        case RecType::kSighting: return "sighting";
        case RecType::kCapture: return "capture";
        case RecType::kLogSealed: return "log-sealed";
        case RecType::kState: return "state";
        case RecType::kSentryAlert: return "sentry-alert";
    }
    return "unknown";
}

std::size_t MemoryLogSource::read_newest(std::size_t skip, std::size_t count,
                                         std::vector<LogRecord> &out) const {
    out.clear();
    if (skip >= records_.size()) return 0;
    std::size_t filled = 0;
    for (std::size_t i = records_.size() - skip; i-- > 0 && filled < count;) {
        out.push_back(records_[i]);
        ++filled;
    }
    return filled;
}

bool MemoryLogSource::read_by_id(uint64_t id, LogRecord &out) const {
    for (const auto &r : records_) {
        if (r.id == id) {
            out = r;
            return true;
        }
    }
    return false;
}

std::size_t MemoryLogSource::read_since(uint64_t after_id, std::size_t count,
                                        std::vector<LogRecord> &out) const {
    out.clear();
    std::size_t filled = 0;
    for (const auto &r : records_) {
        if (r.id > after_id && filled < count) {
            out.push_back(r);
            ++filled;
        }
    }
    return filled;
}

// Stub source: empty until Lane 1's store is wired in. The dashboard
// renders the empty state honestly rather than sample data.
static MemoryLogSource g_stub_source;

DashLogSource &dash_log_source() { return g_stub_source; }

void dash_device_state(DashDeviceState &out) {
    out = DashDeviceState{};
    // Firmware version is the one field this lane owns outright.
    snprintf(out.firmware_version, sizeof(out.firmware_version), "%s",
             CTF_FIRMWARE_VERSION);
}

} // namespace dash
} // namespace ctf
