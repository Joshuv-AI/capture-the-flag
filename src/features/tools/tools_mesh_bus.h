#pragma once

// Mesh & Comms basics + Bus & Wired data layer — Lane 4.
//
// ESP-NOW transfer (M259 anchor tile; flow-steps M260 receive file,
// M261 send commands, M262 receive commands). Winner: Bruce ESP-NOW
// (AGPL-3.0). This is the framing/state layer the radio task drives:
// chunking into <=240-byte payloads, per-chunk CRC16, ACK bitmap,
// bounded retries. The ESP-NOW radio calls themselves are device
// glue in the module adapter (not built — no radio in the sim).
//
// Wired bus tools (M102). Winners: ESP32 Bit Pirate (pool ADD) with
// Bruce "Wire Tools" as the comparison point. Inherited
// requirements: Bus Pirate-style bytecode scripting (M617, Bit
// Pirate, deduped into M102) and host Python automation over serial
// (M618). This layer is the Bus Pirate-syntax command parser ->
// op list, plus the iButton flow-step (M256): Dallas ROM codes with
// CRC8 validation. Driving real UART/I2C/SPI/JTAG hardware from the
// op list is bench-owed (Lane 8).
//
// Original implementations of the documented behaviors; upstream
// sources are not vendored in this repo (see PROVENANCE).

#include <cstdint>
#include <string>
#include <vector>

namespace ctf {

// ---------------- ESP-NOW transfer (M259-M262) ----------------
constexpr std::size_t kEspNowMaxPayload = 240;  // ESP-NOW frame budget
constexpr uint8_t kEspNowMagic0 = 'E';
constexpr uint8_t kEspNowMagic1 = 'N';

enum class EspNowKind : uint8_t {
    kFileBegin = 1, kFileChunk = 2, kFileEnd = 3,
    kAck = 4, kCommand = 5, kCommandAck = 6,
};

struct EspNowFrame {
    EspNowKind kind = EspNowKind::kFileChunk;
    uint16_t session = 0;
    uint32_t seq = 0;          // chunk index / command id
    uint32_t total = 0;        // total chunks (file frames)
    std::vector<uint8_t> payload;
};
// Frame wire size = 14-byte header + payload + 2-byte CRC16.
std::vector<uint8_t> espnow_frame_encode(const EspNowFrame &f);
// Parse + CRC-check a received frame. False = corrupt/foreign.
bool espnow_frame_decode(const uint8_t *data, std::size_t n, EspNowFrame &out);
uint16_t crc16_ccitt(const uint8_t *data, std::size_t n);

// Split a file into chunk frames for a session (payloads only;
// begin/end frames are built by the sender state machine).
struct EspNowSender {
    uint16_t session = 0;
    std::vector<uint8_t> data;
    std::size_t chunk_size = 200;
    std::vector<bool> acked;   // from the receiver's ACK bitmaps
    uint32_t retries = 0;
    static constexpr uint32_t kMaxRetries = 5;
    void begin(uint16_t session_id, std::vector<uint8_t> bytes, std::size_t chunk = 200);
    uint32_t chunk_count() const;
    bool chunk_frame(uint32_t idx, EspNowFrame &out) const;
    EspNowFrame begin_frame() const;
    EspNowFrame end_frame() const;
    // Feed an ACK bitmap frame (from EspNowReceiver::ack_frame);
    // returns true when every chunk is acked.
    bool on_ack(const EspNowFrame &ack);
    bool complete() const;
    std::vector<uint32_t> missing_chunks() const;
};

struct EspNowReceiver {
    uint16_t session = 0;
    uint32_t total = 0;
    std::vector<std::vector<uint8_t>> chunks;
    std::vector<bool> have;
    bool begun = false;
    bool on_frame(const EspNowFrame &f);
    bool complete() const;
    // ACK frame carrying the have-bitmap (up to 512 chunks).
    EspNowFrame ack_frame() const;
    bool assemble(std::vector<uint8_t> &out) const;
};

// ---------------- Bus tools (M102 / M617 / M256) ----------------
enum class BusOpKind : uint8_t { kStart, kStop, kWriteByte, kRead, kDelayUs, kAuxHigh, kAuxLow };
struct BusOp {
    BusOpKind kind;
    uint32_t value = 0;  // byte / read count / delay us
};
// Parse Bus Pirate-style syntax:
//   [ / ]  start / stop (also { / })    r / r:N  read 1 / N bytes
//   0xNN, NN (decimal), "text"          write bytes
//   d:US   delay                        a / A    AUX low / high
// Whitespace-separated. Returns false with err set on bad syntax.
bool bus_parse_script(const std::string &script, std::vector<BusOp> &ops,
                      std::string &err);
// I2C helper: 7-bit addresses that ACK in a scan, formatted for the
// bus screen ("0x3C 0x50 ..."); the scan itself is hardware.
std::string i2c_scan_format(const std::vector<uint8_t> &acked_addrs);

// iButton (M256): Dallas 1-Wire ROM code = family(1) + serial(6) +
// CRC8(1, Dallas/Maxim polynomial x^8+x^5+x^4+1, reflected).
uint8_t dallas_crc8(const uint8_t *data, std::size_t n);
bool ibutton_rom_valid(const uint8_t rom[8]);
std::string ibutton_rom_string(const uint8_t rom[8]);

} // namespace ctf
