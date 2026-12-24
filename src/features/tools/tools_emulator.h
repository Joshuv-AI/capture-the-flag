#pragma once

// M366 Game Boy / Game Boy Color emulator — load layer (Lane 7,
// Dec 24, 2026). HONEST SCOPE: the emulator CPU/PPU core is NOT built
// — no core is vendored in this repo or in the Dec 24 sources/ pool
// (no GhostESP tree), and the Dec 23 completion accounting recorded
// exactly that blocker plus flash headroom. What IS built here is the
// cartridge front-end every emulator needs before a core can run:
// header validation (Nintendo logo + header checksum, per the public
// Pan Docs cartridge-header spec), cartridge-type / MBC decode, and
// ROM/RAM size decode — pure logic, host-tested. The tile stays
// "planned" until a core is vendored; this layer does not change that
// label and must not be described as an emulator.
//
// M489 (PC emulator / sim) needs no code here: the parity matrix
// itself defines M489 parity as "the same C++ compiled natively —
// our own implementation is tests/host/sim". That sim exists and is
// the discharge of the row (host-side by assignment in
// NAVIGATION-ASSIGNMENTS.md); see BUILD-LOG-2026-12-24.md Lane 7.

#include <cstddef>
#include <cstdint>
#include <string>

namespace ctf {

struct GbCartInfo {
    std::string title;        // header title (0x0134-0x0143), trimmed
    bool cgb = false;         // CGB flag 0x80/0xC0 at 0x0143
    uint8_t cart_type = 0;    // 0x0147
    std::string mbc;          // decoded mapper name
    bool has_ram = false, has_battery = false;
    uint32_t rom_bytes = 0;   // from 0x0148
    uint32_t ram_bytes = 0;   // from 0x0149
};

// Validate + decode a cartridge image header. False = not a valid GB
// image (too small, logo mismatch, or header checksum mismatch).
bool gb_cart_parse(const uint8_t *rom, std::size_t n, GbCartInfo &out);

} // namespace ctf
