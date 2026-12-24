#pragma once

// QR code generation for the dashboard connect screen (Wave 2-A,
// Dec 24, 2026). The device display shows a QR encoding the dashboard
// URL plus the URL in plain text (SPEC-LOCKED dashboard requirement 1
// as rewritten Dec 24, 5:07-5:08 AM ET: Wi-Fi + QR/URL on board #1).
//
// PROVENANCE: no QR encoder exists in the sources pool (searched
// sources/ for qrcode/qrencode/qrcodegen, Dec 24, 2026 — only PNG
// icons named *_qr_* in the Flipper tree, no encoder). This is an
// ORIGINAL implementation written for this repo from the QR Code
// specification's public algorithm (ISO/IEC 18004): byte mode, error
// correction level M, versions 1-6 (a local dashboard URL is ~20
// characters; version 6-M holds 106). Reed-Solomon over GF(256) with
// primitive polynomial 0x11D, format information via the BCH(15,5)
// code — both computed from the spec formulas, no code copied from
// any existing encoder. Host tests verify the output independently:
// they un-mask the matrix, read the codewords back in placement
// order, check the payload round-trips and the Reed-Solomon syndrome
// is zero.

#include <cstddef>
#include <cstdint>
#include <vector>

namespace ctf {
namespace dash {

// A finished QR matrix. modules is row-major, size*size entries,
// 1 = dark module. The quiet zone is NOT included; renderers add it.
struct QrCode {
    int version = 0;  // 1..6
    int size = 0;     // modules per side = 4*version + 17
    std::vector<uint8_t> modules;
    bool module(int x, int y) const {
        if (x < 0 || y < 0 || x >= size || y >= size) return false;
        return modules[static_cast<std::size_t>(y) * size + x] != 0;
    }
};

// Encodes text (byte mode, ECC level M, smallest fitting version
// 1..6, best-penalty mask). Returns false when the text is empty or
// longer than version 6-M byte capacity (106 bytes).
bool qr_encode_text(const char *text, QrCode &out);

}  // namespace dash
}  // namespace ctf
