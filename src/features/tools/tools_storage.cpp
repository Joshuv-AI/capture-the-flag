#include "tools_storage.h"

#include <cstring>

#include "ctf_crypto.h"

namespace ctf {

StorageProblem verified_write(Storage &st, const std::string &path,
                              const uint8_t *data, std::size_t n) {
    if (n == 0) return StorageProblem::kEmptyWrite;
    if (!st.write_file(path, data, n)) return StorageProblem::kWriteFailed;
    std::vector<uint8_t> back;
    if (!st.read_file(path, back)) return StorageProblem::kIoError;
    if (back.size() != n) return StorageProblem::kVerifyMismatch;
    uint8_t want[32], got[32];
    sha256(data, n, want);
    sha256(back.data(), back.size(), got);
    if (std::memcmp(want, got, 32) != 0) return StorageProblem::kVerifyMismatch;
    return StorageProblem::kNone;
}

StorageProblem verified_write(Storage &st, const std::string &path,
                              const std::string &text) {
    return verified_write(st, path,
                          reinterpret_cast<const uint8_t *>(text.data()),
                          text.size());
}

const char *storage_problem_text(StorageProblem p) {
    switch (p) {
        case StorageProblem::kNone: return "ok";
        case StorageProblem::kAbsent: return "no SD card inserted";
        case StorageProblem::kUnsupportedFs: return "SD filesystem not supported";
        case StorageProblem::kMountFailed: return "SD mount failed";
        case StorageProblem::kWriteFailed: return "SD write failed";
        case StorageProblem::kVerifyMismatch: return "write did not verify on read-back";
        case StorageProblem::kEmptyWrite: return "capture was empty - treated as failure";
        case StorageProblem::kNotFound: return "file not found";
        case StorageProblem::kIoError: return "storage I/O error";
    }
    return "unknown storage problem";
}

} // namespace ctf

// --------------------------------------------------------------------
// Backend selection. Device (Arduino) build: SD-backed implementation
// in tools_storage_device.cpp. Host/sim build: in-memory backend
// below, with fault-injection controls for the FT-72/73/74 tests.
// --------------------------------------------------------------------
#ifndef ARDUINO

#include <algorithm>
#include <map>

namespace ctf {
namespace {

struct MemoryStorage : Storage {
    std::map<std::string, std::vector<uint8_t>> files;
    bool present = true;
    bool fail_next_write = false;
    bool corrupt_next_read = false;

    StorageStatus probe() override {
        StorageStatus s;
        s.present = present;
        s.writable = present;
        s.total_bytes = present ? (uint64_t(32) << 30) : 0;   // 32 GiB card
        s.free_bytes = present ? (uint64_t(30) << 30) : 0;
        std::snprintf(s.fs_name, sizeof(s.fs_name), "FAT32");
        s.problem = present ? StorageProblem::kNone : StorageProblem::kAbsent;
        std::snprintf(s.problem_text, sizeof(s.problem_text), "%s",
                      storage_problem_text(s.problem));
        return s;
    }
    bool write_file(const std::string &path, const uint8_t *data, std::size_t n) override {
        if (!present) return false;
        if (fail_next_write) { fail_next_write = false; return false; }
        files[path].assign(data, data + n);
        return true;
    }
    bool read_file(const std::string &path, std::vector<uint8_t> &out) override {
        auto it = files.find(path);
        if (it == files.end()) return false;
        out = it->second;
        if (corrupt_next_read && !out.empty()) {
            corrupt_next_read = false;
            out[0] ^= 0xFF;
        }
        return true;
    }
    bool exists(const std::string &path) override { return files.count(path) > 0; }
    bool file_size(const std::string &path, uint64_t &out) override {
        auto it = files.find(path);
        if (it == files.end()) return false;
        out = it->second.size();
        return true;
    }
    bool remove_file(const std::string &path) override { return files.erase(path) > 0; }
    bool list_dir(const std::string &path, std::vector<Entry> &out) override {
        out.clear();
        const std::string prefix = path.empty() || path == "/" ? "/" : path + "/";
        std::map<std::string, bool> dirs;
        for (const auto &kv : files) {
            const std::string &p = kv.first;
            if (p.compare(0, prefix.size(), prefix) != 0) continue;
            const std::string rest = p.substr(prefix.size());
            const auto slash = rest.find('/');
            Entry e;
            if (slash == std::string::npos) {
                e.name = rest; e.is_dir = false; e.size = kv.second.size();
                out.push_back(e);
            } else {
                dirs[rest.substr(0, slash)] = true;
            }
        }
        for (const auto &d : dirs) {
            Entry e; e.name = d.first; e.is_dir = true; e.size = 0;
            out.push_back(e);
        }
        std::sort(out.begin(), out.end(), [](const Entry &a, const Entry &b) {
            if (a.is_dir != b.is_dir) return a.is_dir > b.is_dir;
            return a.name < b.name;
        });
        return true;
    }
};

MemoryStorage g_mem;

} // namespace

Storage &tools_storage() { return g_mem; }
void storage_memory_fail_next_write(bool on) { g_mem.fail_next_write = on; }
void storage_memory_corrupt_next_read(bool on) { g_mem.corrupt_next_read = on; }
void storage_memory_set_present(bool on) { g_mem.present = on; }

} // namespace ctf

#endif  // !ARDUINO
