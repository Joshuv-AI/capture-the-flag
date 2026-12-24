#pragma once

// Export serializers (dashboard requirement 2): standard formats only.
// JSON and CSV carry every record; KML carries only records with
// coordinates (a record without a position has no placemark — the
// coordinates rule forbids inventing one). The hash manifest is one
// "sha256  name" line per archive member (sha256sum-compatible), which
// is the M58 signed-log integrity tie-in: the manifest itself is what
// gets signed by the report path.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "features/dashboard/dash_log.h"

namespace ctf {
namespace dash {

std::string records_to_json(const std::vector<LogRecord> &records);
std::string records_to_csv(const std::vector<LogRecord> &records);
std::string records_to_kml(const std::vector<LogRecord> &records,
                           const std::string &doc_name);

struct ManifestEntry {
    std::string name;          // archive member name
    const uint8_t *data = nullptr;
    std::size_t size = 0;
};

// "sha256hex  name\n" per entry, in the order given.
std::string hash_manifest(const std::vector<ManifestEntry> &entries);

// Single-archive export (requirement 2): a stored (uncompressed) ZIP —
// every OS opens it natively, no library needed on either side. The
// archive carries the export members plus MANIFEST.sha256 over them.
struct ZipEntry {
    std::string name;
    std::string data;
};
std::string build_zip(const std::vector<ZipEntry> &entries);
uint32_t crc32(const uint8_t *data, std::size_t n);

void sha256_hex(const uint8_t *data, std::size_t n, char out[65]);

} // namespace dash
} // namespace ctf
