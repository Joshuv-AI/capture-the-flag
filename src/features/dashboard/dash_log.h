#pragma once

// The dashboard's view of the platform log store — the interface Lane 3
// codes against while Lane 1 (platform logging) builds the real store.
//
// The record shape is the SPEC-LOCKED provenance rule made concrete:
// every record names its source feature and detection type, the device
// it concerns, when it happened, and coordinates when a position source
// supplied them (absent otherwise — never estimated). Evidence refs
// point at the record's bundle files on the store (pcap, segment ids),
// which is what the timeline's evidence-bundle view opens.
//
// Lane 1 integration: implement DashLogSource over the real store and
// return it from dash_log_source() in dash_log.cpp. Nothing else in
// this lane changes.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace ctf {
namespace dash {

// Detection/record classes the timeline filters on. Values are stable:
// they are part of the on-disk record shape Lane 1 persists.
enum class RecType : uint8_t {
    kDetection = 0,  // a feature detected something
    kSighting,       // a tracked device/network was seen
    kCapture,        // a frame capture was written (pcap ref in evidence)
    kLogSealed,      // a signed log segment was sealed
    kState,          // device/logging state change
    kSentryAlert,    // Sentry-layer alert (higher tier, spec: pop-ups rule)
};

const char *rec_type_name(RecType t);

struct LogRecord {
    uint64_t id = 0;              // monotonic within the store
    uint32_t ts_unix = 0;         // seconds since epoch (device clock)
    RecType type = RecType::kDetection;
    std::string feature;          // source feature, e.g. "sentry", "wardrive"
    std::string subject;          // device/network the record concerns (id form)
    std::string summary;          // one human-readable line, specific or absent
    bool has_coords = false;      // coordinates only when a source supplied them
    double lat = 0.0;
    double lon = 0.0;
    // Evidence bundle: store-relative paths/ids this record owns
    // (pcap file, signed segment id, snapshot). Empty = no bundle.
    std::vector<std::string> evidence;
};

// Read side of the store. Implementations must be honest about counts:
// total() is the number of records actually readable, never an estimate.
class DashLogSource {
public:
    virtual ~DashLogSource() = default;
    virtual std::size_t total() const = 0;
    // Newest-first page: fills out with up to `count` records starting
    // `skip` records back from the newest. Returns records filled.
    virtual std::size_t read_newest(std::size_t skip, std::size_t count,
                                    std::vector<LogRecord> &out) const = 0;
    virtual bool read_by_id(uint64_t id, LogRecord &out) const = 0;
    // Live tail: records with id greater than `after_id`, oldest first,
    // up to `count`. Returns records filled.
    virtual std::size_t read_since(uint64_t after_id, std::size_t count,
                                   std::vector<LogRecord> &out) const = 0;
};

// Device state the dashboard's top bar and control room render. Lane 2
// (Sentry) owns posture/coverage once its state API lands; until then
// the stub source fills what the platform already knows and leaves the
// rest at its "unknown" values rather than inventing state.
struct DashDeviceState {
    bool sd_present = false;
    bool sd_logging = false;        // detailed (SD-gated) tier is recording
    bool internal_rotating = false; // always-on tier rotating internally
    uint64_t sd_total_bytes = 0;
    uint64_t sd_free_bytes = 0;
    char sentry_posture[16] = "unknown";   // "stationary" | "mobile" | "learning"
    char sentry_coverage[16] = "unknown";  // "full" | "reduced"
    char firmware_version[16] = "";
    uint32_t records_today = 0;
    uint32_t detections_today = 0;
};

// The one swap point between this lane and Lane 1's store.
DashLogSource &dash_log_source();
void dash_device_state(DashDeviceState &out);

// In-memory source used by host tests and until Lane 1 lands. Append is
// test-side only; the dashboard never writes records.
class MemoryLogSource : public DashLogSource {
public:
    void append(const LogRecord &r) { records_.push_back(r); }
    std::size_t total() const override { return records_.size(); }
    std::size_t read_newest(std::size_t skip, std::size_t count,
                            std::vector<LogRecord> &out) const override;
    bool read_by_id(uint64_t id, LogRecord &out) const override;
    std::size_t read_since(uint64_t after_id, std::size_t count,
                           std::vector<LogRecord> &out) const override;

private:
    std::vector<LogRecord> records_;
};

} // namespace dash
} // namespace ctf
