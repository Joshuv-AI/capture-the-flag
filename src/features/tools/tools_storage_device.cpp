// Device backend for the Lane 4 storage interface: SD card via the
// Arduino SD library (VFS mount at /sdcard), plain stdio file I/O on
// top. Compiled only in Arduino builds; the host/sim build uses the
// in-memory backend in tools_storage.cpp instead.
//
// Boot probe (FT-74): SD.begin is attempted once, the card type and
// size are read, and every failure mode is reported through
// StorageStatus.problem_text — never swallowed. Boards without an
// SD slot (BOARD_HAS_SD == 0) report kAbsent with the reason.
#ifdef ARDUINO

#include <Arduino.h>
#include <SD.h>
#include <boards/board_config.h>

#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <sys/stat.h>

#include "tools_storage.h"

namespace ctf {
namespace {

constexpr const char *kRoot = "/sdcard";
// SD chip-select: board headers do not define one yet; the CYD's
// microSD slot is wired CS=GPIO5 on the shared SPI bus (bench-verify
// on the physical board — Lane 8 item). A board header can override.
#ifndef BOARD_SD_CS_PIN
#define BOARD_SD_CS_PIN 5
#endif
constexpr uint8_t kSdCsPin = BOARD_SD_CS_PIN;

struct SdStorage : Storage {
    bool probed = false;
    StorageStatus cached;

    bool ensure_mounted() {
        if (probed) return cached.present;
        probed = true;
        cached.problem = StorageProblem::kAbsent;
#if BOARD_HAS_SD
        if (!SD.begin(kSdCsPin)) {
            cached.problem = StorageProblem::kMountFailed;
            std::snprintf(cached.problem_text, sizeof(cached.problem_text),
                          "SD mount failed (no card or bad contact)");
            return false;
        }
        const uint8_t type = SD.cardType();
        if (type == CARD_NONE) {
            cached.problem = StorageProblem::kAbsent;
            std::snprintf(cached.problem_text, sizeof(cached.problem_text),
                          "no SD card inserted");
            return false;
        }
        cached.present = true;
        cached.writable = true;
        cached.total_bytes = SD.totalBytes();
        cached.free_bytes = SD.totalBytes() - SD.usedBytes();
        std::snprintf(cached.fs_name, sizeof(cached.fs_name), "%s",
                      type == CARD_MMC ? "MMC" : type == CARD_SD ? "SDSC" : "SDHC/SDXC");
        cached.problem = StorageProblem::kNone;
        std::snprintf(cached.problem_text, sizeof(cached.problem_text), "ok");
        return true;
#else
        std::snprintf(cached.problem_text, sizeof(cached.problem_text),
                      "this board has no SD slot");
        return false;
#endif
    }

    StorageStatus probe() override {
        ensure_mounted();
        if (cached.present) {  // refresh free space on each probe
            cached.total_bytes = SD.totalBytes();
            cached.free_bytes = SD.totalBytes() - SD.usedBytes();
        }
        return cached;
    }

    std::string full(const std::string &path) {
        if (path.compare(0, 7, "/sdcard") == 0) return path;
        return std::string(kRoot) + (path.empty() || path[0] == '/' ? path : "/" + path);
    }

    bool write_file(const std::string &path, const uint8_t *data, std::size_t n) override {
        if (!ensure_mounted()) return false;
        FILE *f = std::fopen(full(path).c_str(), "wb");
        if (!f) return false;
        const bool ok = n == 0 || std::fwrite(data, 1, n, f) == n;
        if (std::fclose(f) != 0) return false;
        return ok;
    }
    bool read_file(const std::string &path, std::vector<uint8_t> &out) override {
        FILE *f = std::fopen(full(path).c_str(), "rb");
        if (!f) return false;
        out.clear();
        uint8_t buf[512];
        std::size_t r;
        while ((r = std::fread(buf, 1, sizeof(buf), f)) > 0) out.insert(out.end(), buf, buf + r);
        const bool ok = std::ferror(f) == 0;
        std::fclose(f);
        return ok;
    }
    bool exists(const std::string &path) override {
        struct stat st;
        return ::stat(full(path).c_str(), &st) == 0;
    }
    bool file_size(const std::string &path, uint64_t &out) override {
        struct stat st;
        if (::stat(full(path).c_str(), &st) != 0) return false;
        out = static_cast<uint64_t>(st.st_size);
        return true;
    }
    bool remove_file(const std::string &path) override {
        return ::remove(full(path).c_str()) == 0;
    }
    bool list_dir(const std::string &path, std::vector<Entry> &out) override {
        out.clear();
        DIR *d = ::opendir(full(path).c_str());
        if (!d) return false;
        while (dirent *e = ::readdir(d)) {
            if (e->d_name[0] == '.') continue;
            Entry en;
            en.name = e->d_name;
            struct stat st;
            const std::string child = full(path) + "/" + e->d_name;
            if (::stat(child.c_str(), &st) == 0) {
                en.is_dir = S_ISDIR(st.st_mode);
                en.size = static_cast<uint64_t>(st.st_size);
            }
            out.push_back(en);
        }
        ::closedir(d);
        return true;
    }
};

SdStorage g_sd;

} // namespace

Storage &tools_storage() { return g_sd; }
void storage_memory_fail_next_write(bool) {}
void storage_memory_corrupt_next_read(bool) {}
void storage_memory_set_present(bool) {}

} // namespace ctf

#endif  // ARDUINO
