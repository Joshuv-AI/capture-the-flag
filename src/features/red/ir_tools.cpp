#include "features/red/ir_tools.h"

namespace redir {

namespace {

void push_bit_nec(Timings &t, int bit) {
    t.push_back(560);
    t.push_back(bit ? 1690 : 560);
}

bool near(uint32_t v, uint32_t target, uint32_t tol_pct = 25) {
    const uint32_t tol = target * tol_pct / 100;
    return v >= target - tol && v <= target + tol;
}

}  // namespace

Timings ir_encode_nec(uint8_t address, uint8_t command, bool ext) {
    Timings t;
    t.push_back(9000);
    t.push_back(4500);
    uint8_t bytes[4];
    if (ext) {
        bytes[0] = address;
        bytes[1] = 0;  // ext uses a 16-bit address; low byte only here
        bytes[2] = command;
        bytes[3] = static_cast<uint8_t>(~command);
        // Re-pack: address16 LSB first in bytes 0..1.
        bytes[1] = 0;
    } else {
        bytes[0] = address;
        bytes[1] = static_cast<uint8_t>(~address);
        bytes[2] = command;
        bytes[3] = static_cast<uint8_t>(~command);
    }
    for (uint8_t b : bytes)
        for (int i = 0; i < 8; ++i) push_bit_nec(t, (b >> i) & 1);
    t.push_back(560);  // stop mark
    return t;
}

Timings ir_encode_samsung32(uint8_t address, uint8_t command) {
    Timings t;
    t.push_back(4500);
    t.push_back(4500);
    const uint8_t bytes[4] = {address, address, command,
                              static_cast<uint8_t>(~command)};
    for (uint8_t b : bytes)
        for (int i = 0; i < 8; ++i) push_bit_nec(t, (b >> i) & 1);
    t.push_back(560);
    return t;
}

Timings ir_encode_sirc(uint32_t address, uint8_t command, int bits) {
    if (bits != 12 && bits != 15 && bits != 20) bits = 12;
    Timings t;
    t.push_back(2400);
    t.push_back(600);
    const int addr_bits = bits - 7;
    for (int i = 0; i < 7; ++i) {  // command first, LSB first
        t.push_back(((command >> i) & 1) ? 1200 : 600);
        t.push_back(600);
    }
    for (int i = 0; i < addr_bits; ++i) {
        t.push_back(((address >> i) & 1) ? 1200 : 600);
        t.push_back(600);
    }
    return t;
}

Timings ir_encode_rc5(uint8_t address, uint8_t command, bool toggle) {
    // 14-bit frame, MSB first: S1=1, S2=1, toggle, addr(5), cmd(6).
    // Manchester: bit 1 = mark-then-space, bit 0 = space-then-mark,
    // half-bit = 889 us. The train is emitted as mark/space durations
    // starting with a mark, merging equal neighbours.
    const uint16_t frame = static_cast<uint16_t>(
        (1 << 13) | (1 << 12) | ((toggle ? 1 : 0) << 11) |
        ((address & 0x1F) << 6) | (command & 0x3F));
    Timings halves;  // 1 = mark half, 0 = space half
    for (int i = 13; i >= 0; --i) {
        const int bit = (frame >> i) & 1;
        halves.push_back(bit ? 1 : 0);
        halves.push_back(bit ? 0 : 1);
    }
    Timings t;
    // The train must start with a mark: S1=1 gives mark first.
    for (std::size_t i = 0; i < halves.size();) {
        std::size_t run = 1;
        while (i + run < halves.size() && halves[i + run] == halves[i]) ++run;
        t.push_back(static_cast<uint32_t>(889 * run));
        i += run;
    }
    return t;
}

Timings ir_encode_nec_ext(uint16_t address, uint8_t command) {
    Timings t;
    t.push_back(9000);
    t.push_back(4500);
    const uint8_t bytes[4] = {static_cast<uint8_t>(address & 0xFF),
                              static_cast<uint8_t>(address >> 8), command,
                              static_cast<uint8_t>(~command)};
    for (uint8_t b : bytes)
        for (int i = 0; i < 8; ++i) push_bit_nec(t, (b >> i) & 1);
    t.push_back(560);  // stop mark
    return t;
}

Timings ir_encode_rc5x(uint8_t address, uint8_t command, bool toggle) {
    // S2 carries command bit 6 inverted; the low 6 bits stay in place.
    const uint16_t frame = static_cast<uint16_t>(
        (1 << 13) | (((command & 0x40) ? 0 : 1) << 12) |
        ((toggle ? 1 : 0) << 11) | ((address & 0x1F) << 6) | (command & 0x3F));
    Timings halves;
    for (int i = 13; i >= 0; --i) {
        const int bit = (frame >> i) & 1;
        halves.push_back(bit ? 1 : 0);
        halves.push_back(bit ? 0 : 1);
    }
    Timings t;
    for (std::size_t i = 0; i < halves.size();) {
        std::size_t run = 1;
        while (i + run < halves.size() && halves[i + run] == halves[i]) ++run;
        t.push_back(static_cast<uint32_t>(889 * run));
        i += run;
    }
    return t;
}

Timings ir_encode_rc6(uint8_t address, uint8_t command, bool toggle) {
    // Bits MSB first: start(1), mode(000), toggle, address(8), command(8).
    // Manchester half-bit 444 us, bit 1 = mark-then-space (same convention
    // as ir_encode_rc5); the toggle bit is double width (4 half-bits).
    std::vector<int> halves;
    auto push_bit = [&halves](int bit, int width) {
        for (int i = 0; i < width; ++i) halves.push_back(bit ? 1 : 0);
        for (int i = 0; i < width; ++i) halves.push_back(bit ? 0 : 1);
    };
    push_bit(1, 1);                    // start
    for (int i = 0; i < 3; ++i) push_bit(0, 1);  // mode 0
    push_bit(toggle ? 1 : 0, 2);       // toggle, double width
    for (int i = 7; i >= 0; --i) push_bit((address >> i) & 1, 1);
    for (int i = 7; i >= 0; --i) push_bit((command >> i) & 1, 1);
    Timings t;
    t.push_back(2666);  // leader mark
    t.push_back(889);   // leader space
    for (std::size_t i = 0; i < halves.size();) {
        std::size_t run = 1;
        while (i + run < halves.size() && halves[i + run] == halves[i]) ++run;
        t.push_back(static_cast<uint32_t>(444 * run));
        i += run;
    }
    return t;
}

IrDecode ir_identify(const Timings &t) {
    IrDecode d;
    if (t.size() < 4) return d;
    // NEC: 9 ms leader + 4.5 ms space, 560 us bit marks.
    if (near(t[0], 9000) && near(t[1], 4500) && t.size() >= 67) {
        uint8_t bytes[4] = {0, 0, 0, 0};
        std::size_t idx = 2;
        bool ok = true;
        for (int b = 0; b < 4 && ok; ++b) {
            for (int i = 0; i < 8; ++i) {
                if (idx + 1 >= t.size() || !near(t[idx], 560)) { ok = false; break; }
                if (near(t[idx + 1], 1690)) bytes[b] |= (1 << i);
                else if (!near(t[idx + 1], 560)) { ok = false; break; }
                idx += 2;
            }
        }
        if (ok && bytes[1] == static_cast<uint8_t>(~bytes[0]) &&
            bytes[3] == static_cast<uint8_t>(~bytes[2])) {
            d.protocol = "NEC";
            d.address = bytes[0];
            d.command = bytes[2];
            d.valid = true;
        }
        return d;
    }
    // Samsung32: 4.5/4.5 leader, address repeated.
    if (near(t[0], 4500) && near(t[1], 4500) && t.size() >= 67) {
        uint8_t bytes[4] = {0, 0, 0, 0};
        std::size_t idx = 2;
        bool ok = true;
        for (int b = 0; b < 4 && ok; ++b) {
            for (int i = 0; i < 8; ++i) {
                if (idx + 1 >= t.size() || !near(t[idx], 560)) { ok = false; break; }
                if (near(t[idx + 1], 1690)) bytes[b] |= (1 << i);
                else if (!near(t[idx + 1], 560)) { ok = false; break; }
                idx += 2;
            }
        }
        if (ok && bytes[0] == bytes[1] &&
            bytes[3] == static_cast<uint8_t>(~bytes[2])) {
            d.protocol = "Samsung32";
            d.address = bytes[0];
            d.command = bytes[2];
            d.valid = true;
        }
        return d;
    }
    // SIRC: 2.4 ms leader mark, 600 us space, 600/1200 us marks.
    if (near(t[0], 2400) && near(t[1], 600)) {
        d.protocol = "SIRC";
        d.valid = true;  // bit recovery is the bench path's job
        return d;
    }
    return d;
}

const TvPowerCode kTvPowerCodes[] = {
    {"Samsung", "Samsung32", 0x07, 0x02},
    {"LG", "NEC", 0x04, 0x08},
    {"Sony", "SIRC12", 0x01, 0x15},
    {"Philips", "RC5", 0x00, 0x0C},
    {"Panasonic", "NEC", 0x08, 0x3D},
    {"Toshiba", "NEC", 0x02, 0x12},
    {"Sharp", "NEC", 0x01, 0x12},
    {"Hisense", "NEC", 0x00, 0x12},
    {"TCL", "NEC", 0x07, 0x02},
    {"Vizio", "NEC", 0x04, 0x08},
    {"Hitachi", "NEC", 0x10, 0x12},
    {"Mitsubishi", "NEC", 0x14, 0x12},
};
const std::size_t kTvPowerCodeCount =
    sizeof(kTvPowerCodes) / sizeof(kTvPowerCodes[0]);

Timings tv_power_encode(const TvPowerCode &code) {
    const std::string p = code.protocol;
    if (p == "NEC")
        return ir_encode_nec(static_cast<uint8_t>(code.address),
                             static_cast<uint8_t>(code.command));
    if (p == "Samsung32")
        return ir_encode_samsung32(static_cast<uint8_t>(code.address),
                                   static_cast<uint8_t>(code.command));
    if (p == "SIRC12")
        return ir_encode_sirc(code.address, static_cast<uint8_t>(code.command), 12);
    if (p == "RC5")
        return ir_encode_rc5(static_cast<uint8_t>(code.address),
                             static_cast<uint8_t>(code.command));
    return {};
}

const IrCategory kIrCategories[] = {
    {"TVs", "tvs"},           {"Air Conditioners", "ac"},
    {"Projectors", "projectors"}, {"Fans", "fans"},
    {"LED Lights", "led"},    {"Audio / Receivers", "audio"},
    {"Set-Top Boxes", "stb"}, {"Cameras (shutter)", "cameras"},
};
const std::size_t kIrCategoryCount =
    sizeof(kIrCategories) / sizeof(kIrCategories[0]);

DazzlerParams dazzler_params() { return DazzlerParams{}; }

}  // namespace redir
