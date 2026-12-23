#pragma once

// Files & Data basics for Lane 4:
//   - Config backup / restore (M180; winner ESP32Marauder SPIFFS
//     Backup/Restore, CR-5 — GhostESP's SD config backup deduped
//     into it). A backup is one checksummed blob: magic, format
//     version, key/value entries, SHA-256 over everything before
//     the checksum. Restore verifies the checksum FIRST and applies
//     nothing from a corrupt or foreign blob (same reject-forgeries
//     posture as signed packs, FT-75).
//   - SD file manager basics (M181; winner ESP32Marauder SD File
//     Browser, CR-5 — Bruce SD Card Manager M251, Bruce LittleFS
//     Manager M252 and Evil-M5 FileManager M431 deduped into it;
//     inherited requirements: media view/playback hooks and WiGLE
//     upload live on the Files screen, internal-storage management
//     shares this listing code). This file is the data layer:
//     sorted listings, sizes, totals; M267 Mass Storage mode is a
//     USB-state flow-step of the screen, bench-owed.
//   - Definition-pack verification (M57 support): a pack is
//     accepted only with a valid Ed25519 signature from the pack
//     signer key over the pack body (FT-75). Verification logic
//     here; the Updates UI is Lane 5's S31 screen.

#include <cstdint>
#include <string>
#include <vector>

#include "tools_storage.h"

namespace ctf {

// ---- config backup / restore (M180) ----
struct ConfigEntry {
    std::string key;
    std::string value;
};
// Serialize entries into the backup blob (binary, checksummed).
std::string config_backup_serialize(const std::vector<ConfigEntry> &entries);
// Parse + verify a backup blob. Returns false (and applies nothing)
// on bad magic, unsupported version, truncation, or checksum
// mismatch.
bool config_backup_parse(const std::string &blob,
                         std::vector<ConfigEntry> &entries_out);
// Write a backup file via verified_write; read+verify a backup file.
StorageProblem config_backup_save(Storage &st, const std::string &path,
                                  const std::vector<ConfigEntry> &entries);
bool config_backup_load(Storage &st, const std::string &path,
                        std::vector<ConfigEntry> &entries_out);

// ---- file manager data layer (M181) ----
struct FileListing {
    std::vector<Storage::Entry> entries;  // dirs first, then name-sorted
    uint64_t total_file_bytes = 0;
    std::size_t file_count = 0;
    std::size_t dir_count = 0;
};
bool file_list(Storage &st, const std::string &path, FileListing &out);
// "1.2 KiB" style size for list rows.
std::string file_size_human(uint64_t bytes);

// ---- definition pack verification (M57 / FT-75) ----
// Pack layout (all integers little-endian):
//   magic "CTFPACK1" (8) | name (NUL-terminated, <=32) |
//   version u32 | body length u32 | body | Ed25519 sig (64)
// The signature covers everything before it. signer_pub is the
// release signing key the build trusts.
struct PackInfo {
    std::string name;
    uint32_t version = 0;
    std::size_t body_size = 0;
};
bool pack_inspect(const std::vector<uint8_t> &pack, PackInfo &info,
                  std::size_t &body_offset);
bool pack_verify(const std::vector<uint8_t> &pack, const uint8_t signer_pub[32]);

} // namespace ctf
