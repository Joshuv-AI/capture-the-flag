#include "features/red/nfc_tools.h"

#include <cstring>

namespace rednfc {

namespace {

const char *const kUriPrefixes[] = {
    "", "http://www.", "https://www.", "http://", "https://", "tel:",
    "mailto:", "ftp://anonymous:anonymous@", "ftp://ftp.", "ftps://",
    "sftp://", "smb://", "nfs://", "ftp://", "dav://", "news:",
    "telnet://", "imap:", "rtsp://", "urn:", "pop:", "sip:", "sips:",
    "tftp:", "btspp://", "btl2cap://", "btgoep://", "tcpobex://",
    "irdaobex://", "file://", "urn:epc:id:", "urn:epc:tag:",
    "urn:epc:pat:", "urn:epc:raw:", "urn:nfc:",
};

}  // namespace

const char *ndef_uri_prefix(uint8_t code) {
    if (code >= sizeof(kUriPrefixes) / sizeof(kUriPrefixes[0])) return "";
    return kUriPrefixes[code];
}

bool ndef_parse(const uint8_t *data, std::size_t len,
                std::vector<NdefRecord> &out, std::string &err) {
    out.clear();
    std::size_t pos = 0;
    bool saw_end = false;
    while (pos < len) {
        if (len - pos < 2) { err = "truncated record header"; return false; }
        const uint8_t flags = data[pos++];
        const bool mb = flags & 0x80, me = flags & 0x40, cf = flags & 0x20;
        const bool sr = flags & 0x10, il = flags & 0x08;
        const uint8_t tnf = flags & 0x07;
        if (cf) { err = "chunked records unsupported"; return false; }
        const uint8_t type_len = data[pos++];
        uint32_t payload_len = 0;
        if (sr) {
            if (pos >= len) { err = "truncated short length"; return false; }
            payload_len = data[pos++];
        } else {
            if (len - pos < 4) { err = "truncated length"; return false; }
            payload_len = (static_cast<uint32_t>(data[pos]) << 24) |
                          (static_cast<uint32_t>(data[pos + 1]) << 16) |
                          (static_cast<uint32_t>(data[pos + 2]) << 8) |
                          data[pos + 3];
            pos += 4;
        }
        uint8_t id_len = 0;
        if (il) {
            if (pos >= len) { err = "truncated id length"; return false; }
            id_len = data[pos++];
        }
        if (len - pos < static_cast<std::size_t>(type_len) + id_len + payload_len) {
            err = "record overruns message";
            return false;
        }
        NdefRecord r;
        r.tnf = tnf;
        r.message_begin = mb;
        r.message_end = me;
        r.type.assign(reinterpret_cast<const char *>(data + pos), type_len);
        pos += type_len + id_len;  // ID bytes are skipped (not surfaced)
        r.payload.assign(data + pos, data + pos + payload_len);
        pos += payload_len;
        // Decode the two RTD types the toolkit displays.
        if (tnf == 0x01 && r.type == "T" && !r.payload.empty()) {
            const uint8_t status = r.payload[0];
            const std::size_t lang_len = status & 0x3F;
            if (1 + lang_len < r.payload.size())
                r.decoded.assign(
                    reinterpret_cast<const char *>(r.payload.data() + 1 + lang_len),
                    r.payload.size() - 1 - lang_len);
        } else if (tnf == 0x01 && r.type == "U" && !r.payload.empty()) {
            r.decoded = ndef_uri_prefix(r.payload[0]);
            r.decoded.append(
                reinterpret_cast<const char *>(r.payload.data() + 1),
                r.payload.size() - 1);
        }
        out.push_back(r);
        if (me) { saw_end = true; break; }
    }
    if (!saw_end) { err = "no message-end record"; return false; }
    if (out.empty()) { err = "empty message"; return false; }
    err.clear();
    return true;
}

namespace {

std::vector<uint8_t> build_single(uint8_t tnf, const char *type,
                                  const std::vector<uint8_t> &payload) {
    std::vector<uint8_t> out;
    const bool sr = payload.size() < 256;
    out.push_back(static_cast<uint8_t>(0x80 | 0x40 | (sr ? 0x10 : 0x00) | tnf));
    out.push_back(static_cast<uint8_t>(std::strlen(type)));
    if (sr) {
        out.push_back(static_cast<uint8_t>(payload.size()));
    } else {
        const uint32_t n = static_cast<uint32_t>(payload.size());
        out.push_back(static_cast<uint8_t>(n >> 24));
        out.push_back(static_cast<uint8_t>(n >> 16));
        out.push_back(static_cast<uint8_t>(n >> 8));
        out.push_back(static_cast<uint8_t>(n));
    }
    out.insert(out.end(), type, type + std::strlen(type));
    out.insert(out.end(), payload.begin(), payload.end());
    return out;
}

}  // namespace

std::vector<uint8_t> ndef_build_text(const std::string &text, const char *lang) {
    std::vector<uint8_t> payload;
    const std::size_t lang_len = std::strlen(lang);
    payload.push_back(static_cast<uint8_t>(lang_len & 0x3F));  // UTF-8
    payload.insert(payload.end(), lang, lang + lang_len);
    payload.insert(payload.end(), text.begin(), text.end());
    return build_single(0x01, "T", payload);
}

std::vector<uint8_t> ndef_build_uri(const std::string &uri) {
    uint8_t best_code = 0;
    std::size_t best_len = 0;
    const std::size_t n = sizeof(kUriPrefixes) / sizeof(kUriPrefixes[0]);
    for (std::size_t i = 1; i < n; ++i) {
        const std::size_t plen = std::strlen(kUriPrefixes[i]);
        if (plen > best_len && uri.compare(0, plen, kUriPrefixes[i]) == 0) {
            best_code = static_cast<uint8_t>(i);
            best_len = plen;
        }
    }
    std::vector<uint8_t> payload;
    payload.push_back(best_code);
    payload.insert(payload.end(), uri.begin() + best_len, uri.end());
    return build_single(0x01, "U", payload);
}

const char *tag_type_name(uint16_t atqa, uint8_t sak) {
    (void)atqa;
    switch (sak) {
        case 0x09: return "MIFARE Mini";
        case 0x08: return "MIFARE Classic 1K";
        case 0x18: return "MIFARE Classic 4K";
        case 0x00: return "MIFARE Ultralight / NTAG";
        case 0x20: return "MIFARE DESFire / ISO14443-4";
        case 0x10: return "MIFARE Plus 2K";
        case 0x11: return "MIFARE Plus 4K";
        default: return "ISO14443-A tag (unknown SAK)";
    }
}

const char *const kNfcParserNames[] = {
    "MIFARE Classic", "MIFARE Ultralight", "NTAG21x", "MIFARE DESFire",
    "EMV bank card", "PicoPass / iCLASS", "FeliCa", "Type V / ISO15693",
    "HID access credential", "Gallagher Cardax", "Paxton Net2",
    "Indala proximity", "AWID proximity", "EM4100 LF", "HID Prox LF",
    "T5577 LF", "Metro / transit card", "Amiibo (NTAG215)",
    "NFC Forum Type 1", "NFC Forum Type 2", "NFC Forum Type 3",
    "NFC Forum Type 4", "NFC Forum Type 5", "Smart Poster RTD",
    "URI RTD", "Text RTD", "Access-control Wiegand",
};
const std::size_t kNfcParserCount =
    sizeof(kNfcParserNames) / sizeof(kNfcParserNames[0]);

const uint8_t kMifareDictKeys[][6] = {
    {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF},  // transport default
    {0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5},  // MAD key A
    {0xD3, 0xF7, 0xD3, 0xF7, 0xD3, 0xF7},  // NDEF key
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    {0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5},
    {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF},
    {0x4D, 0x3A, 0x99, 0xC3, 0x51, 0xDD},
    {0x1A, 0x98, 0x2C, 0x7E, 0x45, 0x9A},
    {0x71, 0x4C, 0x5C, 0x88, 0x6E, 0x97},
    {0x58, 0x7E, 0xE5, 0xF9, 0x35, 0x0F},
    {0xA0, 0x47, 0x8C, 0xC3, 0x90, 0x91},
    {0x53, 0x3C, 0xB6, 0xC7, 0x23, 0xF6},
    {0x8F, 0xD0, 0xA4, 0xF2, 0x56, 0xE9},
};
const std::size_t kMifareDictKeyCount =
    sizeof(kMifareDictKeys) / sizeof(kMifareDictKeys[0]);

bool hardnested_applicable(bool any_sector_key_found) {
    return any_sector_key_found;
}

bool mifare_access_bits_valid(uint8_t b6, uint8_t b7, uint8_t b8) {
    // Each access bit must appear once true and once complemented
    // across the three bytes (sector-trailer redundancy rule).
    return ((b6 & 0x0F) == ((~b7 >> 4) & 0x0F)) &&
           ((b6 >> 4) == ((~b8) & 0x0F)) &&
           ((b7 & 0x0F) == ((~b8 >> 4) & 0x0F));
}

bool em4100_parity_ok(uint64_t frame) {
    if ((frame >> 55) != 0x1FF) return false;  // 9 header ones
    if (frame & 0x1) return false;             // stop bit 0
    int bit = 63;
    auto take = [&]() { return static_cast<int>((frame >> bit--) & 0x1); };
    for (int i = 0; i < 9; ++i) take();         // header
    int col_parity[4] = {0, 0, 0, 0};
    for (int row = 0; row < 10; ++row) {
        int row_parity = 0;
        for (int col = 0; col < 4; ++col) {
            const int b = take();
            row_parity ^= b;
            col_parity[col] ^= b;
        }
        if (take() != row_parity) return false;  // even row parity
    }
    for (int col = 0; col < 4; ++col)
        if (take() != col_parity[col]) return false;
    return true;
}

uint64_t em4100_id(uint64_t frame) {
    if (!em4100_parity_ok(frame)) return 0;
    uint64_t id = 0;
    int bit = 63 - 9;
    for (int row = 0; row < 10; ++row) {
        for (int col = 0; col < 4; ++col) {
            id = (id << 1) | ((frame >> bit--) & 0x1);
        }
        --bit;  // skip row parity
    }
    return id;
}

const char *const kChameleonOps[] = {
    "HF scan (M327)", "LF scan (M327)", "Reader mode", "Emulation slots",
    "Slot upload / download", "Dictionary run", "BLE control link",
    "UART control link", "Device info", "Battery status",
};
const std::size_t kChameleonOpCount =
    sizeof(kChameleonOps) / sizeof(kChameleonOps[0]);

const char *pn532_mode_name(Pn532Mode m) {
    switch (m) {
        case Pn532Mode::kI2c: return "PN532 I2C (board #1 fit)";
        case Pn532Mode::kUart: return "PN532 UART";
        case Pn532Mode::kBle: return "PN532 BLE (PN532Killer)";
        case Pn532Mode::kCount: break;
    }
    return "?";
}

bool pn532_mode_fits_board1(Pn532Mode m) { return m == Pn532Mode::kI2c; }

}  // namespace rednfc
