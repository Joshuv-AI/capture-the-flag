#include "tools_mesh_bus.h"

#include <cstdio>
#include <cstring>

namespace ctf {

// ---------------- CRC16-CCITT (0xFFFF) ----------------
uint16_t crc16_ccitt(const uint8_t *data, std::size_t n) {
    uint16_t crc = 0xFFFF;
    for (std::size_t i = 0; i < n; ++i) {
        crc ^= uint16_t(data[i]) << 8;
        for (int b = 0; b < 8; ++b)
            crc = (crc & 0x8000) ? uint16_t((crc << 1) ^ 0x1021) : uint16_t(crc << 1);
    }
    return crc;
}

namespace {
void put_u16(std::vector<uint8_t> &v, uint16_t x) {
    v.push_back(uint8_t(x)); v.push_back(uint8_t(x >> 8));
}
void put_u32(std::vector<uint8_t> &v, uint32_t x) {
    for (int i = 0; i < 4; ++i) v.push_back(uint8_t(x >> (8 * i)));
}
uint16_t get_u16(const uint8_t *p) { return uint16_t(p[0]) | (uint16_t(p[1]) << 8); }
uint32_t get_u32(const uint8_t *p) {
    uint32_t v = 0;
    for (int i = 0; i < 4; ++i) v |= uint32_t(p[i]) << (8 * i);
    return v;
}
} // namespace

std::vector<uint8_t> espnow_frame_encode(const EspNowFrame &f) {
    std::vector<uint8_t> out;
    out.push_back(kEspNowMagic0);
    out.push_back(kEspNowMagic1);
    out.push_back(uint8_t(f.kind));
    out.push_back(0);
    put_u16(out, f.session);
    put_u32(out, f.seq);
    put_u32(out, f.total);
    out.insert(out.end(), f.payload.begin(), f.payload.end());
    put_u16(out, crc16_ccitt(out.data(), out.size()));
    return out;
}

bool espnow_frame_decode(const uint8_t *data, std::size_t n, EspNowFrame &out) {
    if (n < 16) return false;
    if (data[0] != kEspNowMagic0 || data[1] != kEspNowMagic1) return false;
    if (crc16_ccitt(data, n - 2) != get_u16(data + n - 2)) return false;
    out.kind = EspNowKind(data[2]);
    out.session = get_u16(data + 4);
    out.seq = get_u32(data + 6);
    out.total = get_u32(data + 10);
    out.payload.assign(data + 14, data + n - 2);
    return true;
}

// ---------------- sender ----------------
void EspNowSender::begin(uint16_t session_id, std::vector<uint8_t> bytes,
                         std::size_t chunk) {
    session = session_id;
    data = std::move(bytes);
    chunk_size = chunk ? chunk : 200;
    retries = 0;
    acked.assign(chunk_count(), false);
}
uint32_t EspNowSender::chunk_count() const {
    if (data.empty()) return 0;
    return uint32_t((data.size() + chunk_size - 1) / chunk_size);
}
bool EspNowSender::chunk_frame(uint32_t idx, EspNowFrame &out) const {
    if (idx >= chunk_count()) return false;
    const std::size_t off = std::size_t(idx) * chunk_size;
    const std::size_t len = std::min(chunk_size, data.size() - off);
    out.kind = EspNowKind::kFileChunk;
    out.session = session;
    out.seq = idx;
    out.total = chunk_count();
    out.payload.assign(data.begin() + off, data.begin() + off + len);
    return true;
}
EspNowFrame EspNowSender::begin_frame() const {
    EspNowFrame f;
    f.kind = EspNowKind::kFileBegin;
    f.session = session;
    f.seq = 0;
    f.total = chunk_count();
    // payload: total byte count u32
    f.payload = {uint8_t(data.size()), uint8_t(data.size() >> 8),
                 uint8_t(data.size() >> 16), uint8_t(data.size() >> 24)};
    return f;
}
EspNowFrame EspNowSender::end_frame() const {
    EspNowFrame f;
    f.kind = EspNowKind::kFileEnd;
    f.session = session;
    f.total = chunk_count();
    const uint16_t crc = crc16_ccitt(data.data(), data.size());
    f.payload = {uint8_t(crc), uint8_t(crc >> 8)};
    return f;
}
bool EspNowSender::on_ack(const EspNowFrame &ack) {
    if (ack.kind != EspNowKind::kAck || ack.session != session) return complete();
    for (uint32_t i = 0; i < chunk_count(); ++i) {
        const std::size_t byte = i / 8;
        if (byte < ack.payload.size() && (ack.payload[byte] >> (i % 8)) & 1)
            acked[i] = true;
    }
    return complete();
}
bool EspNowSender::complete() const {
    if (acked.empty()) return false;
    for (bool a : acked) if (!a) return false;
    return true;
}
std::vector<uint32_t> EspNowSender::missing_chunks() const {
    std::vector<uint32_t> missing;
    for (uint32_t i = 0; i < chunk_count(); ++i)
        if (!acked[i]) missing.push_back(i);
    return missing;
}

// ---------------- receiver ----------------
bool EspNowReceiver::on_frame(const EspNowFrame &f) {
    if (f.kind == EspNowKind::kFileBegin) {
        session = f.session;
        total = f.total;
        chunks.assign(total, {});
        have.assign(total, false);
        begun = true;
        return true;
    }
    if (!begun || f.session != session) return false;
    if (f.kind == EspNowKind::kFileChunk) {
        if (f.seq >= total) return false;
        chunks[f.seq] = f.payload;
        have[f.seq] = true;
        return true;
    }
    if (f.kind == EspNowKind::kFileEnd) {
        if (!complete()) return false;
        std::vector<uint8_t> all;
        if (!assemble(all)) return false;
        if (f.payload.size() != 2) return false;
        return crc16_ccitt(all.data(), all.size()) == get_u16(f.payload.data());
    }
    return false;
}
bool EspNowReceiver::complete() const {
    if (!begun) return false;
    for (bool h : have) if (!h) return false;
    return true;
}
EspNowFrame EspNowReceiver::ack_frame() const {
    EspNowFrame f;
    f.kind = EspNowKind::kAck;
    f.session = session;
    f.total = total;
    f.payload.assign((total + 7) / 8, 0);
    for (uint32_t i = 0; i < total; ++i)
        if (have[i]) f.payload[i / 8] |= uint8_t(1 << (i % 8));
    return f;
}
bool EspNowReceiver::assemble(std::vector<uint8_t> &out) const {
    if (!complete()) return false;
    out.clear();
    for (const auto &c : chunks) out.insert(out.end(), c.begin(), c.end());
    return true;
}

// ---------------- bus tools ----------------
bool bus_parse_script(const std::string &script, std::vector<BusOp> &ops,
                      std::string &err) {
    ops.clear();
    err.clear();
    std::size_t i = 0;
    auto skip_ws = [&]() { while (i < script.size() && std::isspace(uint8_t(script[i]))) ++i; };
    while (true) {
        skip_ws();
        if (i >= script.size()) return true;
        const char c = script[i];
        if (c == '[' || c == '{') { ops.push_back({BusOpKind::kStart, 0}); ++i; continue; }
        if (c == ']' || c == '}') { ops.push_back({BusOpKind::kStop, 0}); ++i; continue; }
        if (c == 'a') { ops.push_back({BusOpKind::kAuxLow, 0}); ++i; continue; }
        if (c == 'A') { ops.push_back({BusOpKind::kAuxHigh, 0}); ++i; continue; }
        if (c == 'r') {
            ++i;
            uint32_t count = 1;
            if (i < script.size() && script[i] == ':') {
                ++i;
                if (i >= script.size() || !std::isdigit(uint8_t(script[i]))) {
                    err = "r: needs a byte count";
                    return false;
                }
                count = 0;
                while (i < script.size() && std::isdigit(uint8_t(script[i])))
                    count = count * 10 + uint32_t(script[i++] - '0');
            }
            ops.push_back({BusOpKind::kRead, count});
            continue;
        }
        if (c == 'd' && i + 1 < script.size() && script[i + 1] == ':') {
            i += 2;
            if (i >= script.size() || !std::isdigit(uint8_t(script[i]))) {
                err = "d: needs microseconds";
                return false;
            }
            uint32_t us = 0;
            while (i < script.size() && std::isdigit(uint8_t(script[i])))
                us = us * 10 + uint32_t(script[i++] - '0');
            ops.push_back({BusOpKind::kDelayUs, us});
            continue;
        }
        if (c == '"') {
            ++i;
            while (i < script.size() && script[i] != '"')
                ops.push_back({BusOpKind::kWriteByte, uint8_t(script[i++])});
            if (i >= script.size()) { err = "unterminated string"; return false; }
            ++i;
            continue;
        }
        if (std::isdigit(uint8_t(c))) {
            char *end = nullptr;
            const long v = std::strtol(script.c_str() + i, &end, 0);
            if (end == script.c_str() + i || v < 0 || v > 255) {
                err = "bad byte value (want 0-255, 0xNN ok)";
                return false;
            }
            i += std::size_t(end - (script.c_str() + i));
            ops.push_back({BusOpKind::kWriteByte, uint32_t(v)});
            continue;
        }
        err = std::string("unexpected character '") + c + "'";
        return false;
    }
}

std::string i2c_scan_format(const std::vector<uint8_t> &acked_addrs) {
    if (acked_addrs.empty()) return "no devices ACKed";
    std::string out;
    char buf[8];
    for (std::size_t i = 0; i < acked_addrs.size(); ++i) {
        std::snprintf(buf, sizeof(buf), "0x%02X", acked_addrs[i]);
        if (i) out += ' ';
        out += buf;
    }
    return out;
}

uint8_t dallas_crc8(const uint8_t *data, std::size_t n) {
    uint8_t crc = 0;
    for (std::size_t i = 0; i < n; ++i) {
        uint8_t byte = data[i];
        for (int b = 0; b < 8; ++b) {
            const uint8_t mix = (crc ^ byte) & 1;
            crc >>= 1;
            if (mix) crc ^= 0x8C;
            byte >>= 1;
        }
    }
    return crc;
}
bool ibutton_rom_valid(const uint8_t rom[8]) {
    return dallas_crc8(rom, 7) == rom[7];
}
std::string ibutton_rom_string(const uint8_t rom[8]) {
    char buf[24];
    std::snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X:%02X:%02X",
                  rom[0], rom[1], rom[2], rom[3], rom[4], rom[5], rom[6], rom[7]);
    return buf;
}

} // namespace ctf
