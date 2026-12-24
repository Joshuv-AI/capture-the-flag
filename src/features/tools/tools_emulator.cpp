// M366 cartridge load layer — see tools_emulator.h. Original code;
// header layout per the public Pan Docs specification.
#include "tools_emulator.h"

namespace ctf {
namespace {
// The fixed Nintendo logo bytes at 0x0104-0x0133 (boot-ROM check data,
// part of the published cartridge-header spec).
const uint8_t kLogo[48] = {
    0xCE, 0xED, 0x66, 0x66, 0xCC, 0x0D, 0x00, 0x0B, 0x03, 0x73, 0x00, 0x83,
    0x00, 0x0C, 0x00, 0x0D, 0x00, 0x08, 0x11, 0x1F, 0x88, 0x89, 0x00, 0x0E,
    0xDC, 0xCC, 0x6E, 0xE6, 0xDD, 0xDD, 0xD9, 0x99, 0xBB, 0xBB, 0x67, 0x63,
    0x6E, 0x0E, 0xEC, 0xCC, 0xDD, 0xDC, 0x99, 0x9F, 0xBB, 0xB9, 0x33, 0x3E};
} // namespace

bool gb_cart_parse(const uint8_t *rom, std::size_t n, GbCartInfo &out) {
    if (rom == nullptr || n < 0x0150) return false;
    for (int i = 0; i < 48; ++i)
        if (rom[0x0104 + i] != kLogo[i]) return false;
    uint8_t chk = 0;
    for (int a = 0x0134; a <= 0x014C; ++a) chk = chk - rom[a] - 0x19;
    if (chk != rom[0x014D]) return false;

    out = GbCartInfo{};
    char title[17] = {0};
    for (int i = 0; i < 16 && rom[0x0134 + i]; ++i) title[i] = static_cast<char>(rom[0x0134 + i]);
    out.title = title;
    out.cgb = (rom[0x0143] == 0x80 || rom[0x0143] == 0xC0);
    if (out.cgb) out.title.resize(out.title.size() > 11 ? 11 : out.title.size());
    out.cart_type = rom[0x0147];
    switch (out.cart_type) {
        case 0x00: out.mbc = "ROM only"; break;
        case 0x01: case 0x02: case 0x03: out.mbc = "MBC1"; break;
        case 0x05: case 0x06: out.mbc = "MBC2"; break;
        case 0x0F: case 0x10: case 0x11: case 0x12: case 0x13: out.mbc = "MBC3"; break;
        case 0x19: case 0x1A: case 0x1B: case 0x1C: case 0x1D: case 0x1E: out.mbc = "MBC5"; break;
        case 0x20: out.mbc = "MBC6"; break;
        case 0x22: out.mbc = "MBC7"; break;
        default: out.mbc = "unknown"; break;
    }
    out.has_ram = out.cart_type == 0x02 || out.cart_type == 0x03 || out.cart_type == 0x08 ||
                  out.cart_type == 0x09 || out.cart_type == 0x10 || out.cart_type == 0x12 ||
                  out.cart_type == 0x13 || out.cart_type == 0x1A || out.cart_type == 0x1B ||
                  out.cart_type == 0x1D || out.cart_type == 0x1E;
    out.has_battery = out.cart_type == 0x03 || out.cart_type == 0x06 || out.cart_type == 0x09 ||
                      out.cart_type == 0x0F || out.cart_type == 0x10 || out.cart_type == 0x13 ||
                      out.cart_type == 0x1B || out.cart_type == 0x1E;
    uint8_t rs = rom[0x0148];
    out.rom_bytes = rs <= 0x08 ? (32768u << rs) : 0;
    switch (rom[0x0149]) {
        case 0: out.ram_bytes = 0; break;
        case 2: out.ram_bytes = 8192; break;
        case 3: out.ram_bytes = 32768; break;
        case 4: out.ram_bytes = 131072; break;
        case 5: out.ram_bytes = 65536; break;
        default: out.ram_bytes = 0; break;
    }
    return true;
}

} // namespace ctf
