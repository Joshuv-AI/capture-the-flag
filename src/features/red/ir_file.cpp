#include "features/red/ir_file.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>

namespace redir {

const std::vector<std::string> &ir_protocol_names() {
    static const std::vector<std::string> kNames = {
        "NEC", "NECext", "NEC42", "NEC42ext", "Samsung32", "RC6",
        "RC5", "RC5X",   "SIRC",  "SIRC15",   "SIRC20",    "Kaseikyo",
        "RCA",
    };
    return kNames;
}

bool ir_protocol_known(const std::string &name) {
    for (const auto &n : ir_protocol_names())
        if (n == name) return true;
    return false;
}

namespace {

std::string trim(const std::string &s) {
    std::size_t a = 0, b = s.size();
    while (a < b && std::isspace((unsigned char)s[a])) ++a;
    while (b > a && std::isspace((unsigned char)s[b - 1])) --b;
    return s.substr(a, b - a);
}

bool parse_hex4(const std::string &v, uint32_t &out) {
    // Exactly 4 space-separated hex bytes; first byte is the LSB.
    uint32_t bytes[4];
    int n = 0;
    std::size_t i = 0;
    while (i < v.size()) {
        while (i < v.size() && v[i] == ' ') ++i;
        if (i >= v.size()) break;
        std::size_t j = v.find(' ', i);
        std::string tok = v.substr(i, j == std::string::npos ? j : j - i);
        if (tok.size() != 2 || n >= 4) return false;
        char *end = nullptr;
        long val = std::strtol(tok.c_str(), &end, 16);
        if (!end || *end != '\0' || val < 0 || val > 0xFF) return false;
        bytes[n++] = (uint32_t)val;
        i = (j == std::string::npos) ? v.size() : j + 1;
    }
    if (n != 4) return false;
    out = bytes[0] | (bytes[1] << 8) | (bytes[2] << 16) | (bytes[3] << 24);
    return true;
}

std::string hex4(uint32_t v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%02X %02X %02X %02X", v & 0xFF,
                  (v >> 8) & 0xFF, (v >> 16) & 0xFF, (v >> 24) & 0xFF);
    return buf;
}

}  // namespace

bool ir_file_parse(const std::string &text, IrFile &out, std::string &err) {
    if (text.size() > kIrFileMaxBytes) {
        err = ".ir file over the 512 KiB cap";
        return false;
    }
    IrFile result;
    bool have_filetype = false, have_version = false;
    IrSignal cur;
    bool in_signal = false, have_name = false, have_type = false;
    auto flush = [&]() -> bool {
        if (!in_signal) return true;
        if (!have_name) { err = "signal without a name"; return false; }
        if (!have_type) { err = "signal '" + cur.name + "' without a type"; return false; }
        if (cur.raw) {
            if (cur.data.empty()) { err = "raw signal '" + cur.name + "' without data"; return false; }
        } else {
            if (!ir_protocol_known(cur.protocol)) {
                err = "signal '" + cur.name + "' has unknown protocol '" + cur.protocol + "'";
                return false;
            }
        }
        result.signals.push_back(cur);
        cur = IrSignal{};
        in_signal = false; have_name = false; have_type = false;
        return true;
    };

    std::size_t pos = 0;
    while (pos <= text.size()) {
        std::size_t nl = text.find('\n', pos);
        std::string line = trim(text.substr(
            pos, nl == std::string::npos ? std::string::npos : nl - pos));
        pos = (nl == std::string::npos) ? text.size() + 1 : nl + 1;
        if (line.empty()) continue;
        if (line[0] == '#') {
            if (!flush()) return false;
            continue;
        }
        std::size_t colon = line.find(':');
        if (colon == std::string::npos) { err = "line without 'key:': " + line; return false; }
        std::string key = trim(line.substr(0, colon));
        std::string val = trim(line.substr(colon + 1));
        if (!in_signal && (key == "Filetype" || key == "Version")) {
            if (key == "Filetype") {
                if (val == "IR signals file") result.library = false;
                else if (val == "IR library file") result.library = true;
                else { err = "unsupported Filetype: " + val; return false; }
                have_filetype = true;
            } else {
                if (val != "1") { err = "unsupported .ir Version: " + val; return false; }
                have_version = true;
            }
            continue;
        }
        // Any signal field starts (or continues) a signal block.
        in_signal = true;
        if (key == "name") {
            if (have_name) { err = "duplicate name in one signal"; return false; }
            if (val.empty()) { err = "empty signal name"; return false; }
            for (char c : val)
                if (c < 0x20 || c > 0x7E) { err = "signal name not printable ASCII"; return false; }
            cur.name = val; have_name = true;
        } else if (key == "type") {
            if (have_type) { err = "duplicate type in one signal"; return false; }
            if (val == "parsed") cur.raw = false;
            else if (val == "raw") cur.raw = true;
            else { err = "signal type must be parsed or raw, got: " + val; return false; }
            have_type = true;
        } else if (key == "protocol") {
            cur.protocol = val;
        } else if (key == "address") {
            if (!parse_hex4(val, cur.address)) { err = "address must be 4 hex bytes: " + val; return false; }
        } else if (key == "command") {
            if (!parse_hex4(val, cur.command)) { err = "command must be 4 hex bytes: " + val; return false; }
        } else if (key == "frequency") {
            char *end = nullptr;
            long f = std::strtol(val.c_str(), &end, 10);
            if (!end || *end != '\0' || f <= 0) { err = "bad frequency: " + val; return false; }
            cur.frequency = (uint32_t)f;
        } else if (key == "duty_cycle") {
            char *end = nullptr;
            double d = std::strtod(val.c_str(), &end);
            if (!end || *end != '\0' || d <= 0.0 || d >= 1.0) { err = "bad duty_cycle: " + val; return false; }
            cur.duty_cycle = (float)d;
        } else if (key == "data") {
            std::size_t i = 0;
            while (i < val.size()) {
                while (i < val.size() && val[i] == ' ') ++i;
                if (i >= val.size()) break;
                std::size_t j = val.find(' ', i);
                std::string tok = val.substr(i, j == std::string::npos ? j : j - i);
                char *end = nullptr;
                long t = std::strtol(tok.c_str(), &end, 10);
                if (!end || *end != '\0' || t <= 0) { err = "bad raw timing: " + tok; return false; }
                cur.data.push_back((uint32_t)t);
                if (cur.data.size() > kIrRawMaxTimings) {
                    err = "raw signal over 1024 timings";
                    return false;
                }
                i = (j == std::string::npos) ? val.size() : j + 1;
            }
        } else {
            err = "unknown .ir field: " + key;
            return false;
        }
    }
    if (!flush()) return false;
    if (!have_filetype) { err = "missing Filetype header"; return false; }
    if (!have_version) { err = "missing Version header"; return false; }
    if (result.signals.empty()) { err = "no signals in .ir file"; return false; }
    out = result;
    return true;
}

std::string ir_file_write(const IrFile &f) {
    std::string s = "Filetype: ";
    s += f.library ? "IR library file\n" : "IR signals file\n";
    s += "Version: 1\n";
    for (const auto &sig : f.signals) {
        s += "#\nname: " + sig.name + "\n";
        if (sig.raw) {
            s += "type: raw\nfrequency: " + std::to_string(sig.frequency) + "\n";
            char buf[32];
            std::snprintf(buf, sizeof buf, "duty_cycle: %.6f\n", sig.duty_cycle);
            s += buf;
            s += "data:";
            for (uint32_t t : sig.data) s += " " + std::to_string(t);
            s += "\n";
        } else {
            s += "type: parsed\nprotocol: " + sig.protocol + "\n";
            s += "address: " + hex4(sig.address) + "\n";
            s += "command: " + hex4(sig.command) + "\n";
        }
    }
    return s;
}

bool ir_signal_encodable(const IrSignal &s) {
    if (s.raw) return true;
    return s.protocol == "NEC" || s.protocol == "NECext" ||
           s.protocol == "Samsung32" || s.protocol == "SIRC" ||
           s.protocol == "SIRC15" || s.protocol == "SIRC20" ||
           s.protocol == "RC5" || s.protocol == "RC5X" ||
           s.protocol == "RC6";
}

bool ir_signal_encode(const IrSignal &s, Timings &out) {
    out.clear();
    if (s.raw) { out = s.data; return !out.empty(); }
    const uint8_t addr = (uint8_t)(s.address & 0xFF);
    const uint8_t cmd = (uint8_t)(s.command & 0xFF);
    if (s.protocol == "NEC") out = ir_encode_nec(addr, cmd);
    else if (s.protocol == "NECext")
        out = ir_encode_nec_ext((uint16_t)(s.address & 0xFFFF), cmd);
    else if (s.protocol == "Samsung32") out = ir_encode_samsung32(addr, cmd);
    else if (s.protocol == "SIRC") out = ir_encode_sirc(s.address, cmd, 12);
    else if (s.protocol == "SIRC15") out = ir_encode_sirc(s.address, cmd, 15);
    else if (s.protocol == "SIRC20") out = ir_encode_sirc(s.address, cmd, 20);
    else if (s.protocol == "RC5") out = ir_encode_rc5(addr & 0x1F, cmd & 0x3F);
    else if (s.protocol == "RC5X") out = ir_encode_rc5x(addr & 0x1F, cmd & 0x7F);
    else if (s.protocol == "RC6") out = ir_encode_rc6(addr, cmd);
    else return false;
    return !out.empty();
}

}  // namespace redir
