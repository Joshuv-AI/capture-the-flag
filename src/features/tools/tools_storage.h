#pragma once

// Storage data layer for Lane 4 (Tools + platform).
//
// Everything Lane 4 persists — findings log, signed reports, dead
// drop queue, config backups, SD file browsing — goes through this
// one interface, for two reasons:
//   1. The Verified-Write Rule (M111, SPEC-LOCKED) is implemented
//      ONCE here: a write counts as saved only after the file is
//      re-opened and its size and SHA-256 match what was written.
//      No caller ever reports a capture/export on a write() return
//      code alone (FT-72), and an empty file is a failure, never a
//      success (FT-73).
//   2. The pure logic (report, log store, file manager) stays
//      host-testable against the in-memory backend; the device
//      backend (SD card via the Arduino SD/VFS mount at /sdcard)
//      is selected by build, not by #ifdefs in the logic.
//
// SD problems are stated, not swallowed (FT-74): probe() reports
// present/absent, capacity, filesystem, and the exact problem, and
// the Files screen + dashboard status surface it verbatim.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace ctf {

enum class StorageProblem : uint8_t {
    kNone = 0,
    kAbsent,          // no card / no medium
    kUnsupportedFs,   // card present, filesystem not readable
    kMountFailed,
    kWriteFailed,
    kVerifyMismatch,  // written bytes did not read back identical
    kEmptyWrite,      // a claimed capture/export produced 0 bytes
    kNotFound,
    kIoError,
};

struct StorageStatus {
    bool present = false;
    bool writable = false;
    uint64_t total_bytes = 0;
    uint64_t free_bytes = 0;
    char fs_name[16] = "";       // "FAT32", "exFAT", "memory", ...
    StorageProblem problem = StorageProblem::kAbsent;
    char problem_text[64] = "no storage";
};

struct Storage {
    virtual ~Storage() = default;
    // Detect medium at boot / on demand and describe it honestly.
    virtual StorageStatus probe() = 0;
    // Write the whole buffer as one file (create/truncate).
    virtual bool write_file(const std::string &path, const uint8_t *data,
                            std::size_t n) = 0;
    virtual bool read_file(const std::string &path, std::vector<uint8_t> &out) = 0;
    virtual bool exists(const std::string &path) = 0;
    virtual bool file_size(const std::string &path, uint64_t &out) = 0;
    virtual bool remove_file(const std::string &path) = 0;
    struct Entry {
        std::string name;   // basename
        bool is_dir = false;
        uint64_t size = 0;
    };
    virtual bool list_dir(const std::string &path, std::vector<Entry> &out) = 0;
};

// The one true "saved" (M111): write, re-open, compare size AND
// SHA-256 of the read-back bytes against the intended bytes.
// n == 0 is kEmptyWrite — a capture that produced nothing is a
// failure, surfaced as such (FT-73).
StorageProblem verified_write(Storage &st, const std::string &path,
                              const uint8_t *data, std::size_t n);
StorageProblem verified_write(Storage &st, const std::string &path,
                              const std::string &text);

// Human line for a problem code, for status surfaces.
const char *storage_problem_text(StorageProblem p);

// Process-wide backend: SD on device, in-memory on host/sim.
// The in-memory backend is a REAL backend (same interface, same
// verified-write path) — host tests exercise the logic against it,
// including injected failures (see storage_memory_controls).
Storage &tools_storage();

// Test/sim controls for the in-memory backend (no-ops on device):
// fail the next write, corrupt the next read-back, set card size.
void storage_memory_fail_next_write(bool on);
void storage_memory_corrupt_next_read(bool on);
void storage_memory_set_present(bool on);

} // namespace ctf
