#include "features/dashboard/dash_export.h"

#include <cstdio>

#include "features/tools/ctf_crypto.h"

namespace ctf {
namespace dash {

static void json_escape(const std::string &in, std::string &out) {
    for (char c : in) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out += c;
                }
        }
    }
}

static void csv_field(const std::string &in, std::string &out) {
    if (in.find_first_of(",\"\n\r") == std::string::npos) {
        out += in;
        return;
    }
    out += '"';
    for (char c : in) {
        if (c == '"') out += "\"\"";
        else out += c;
    }
    out += '"';
}

static void xml_escape(const std::string &in, std::string &out) {
    for (char c : in) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            default: out += c;
        }
    }
}

static void append_coords_json(const LogRecord &r, std::string &out) {
    if (!r.has_coords) return;
    char buf[64];
    snprintf(buf, sizeof(buf), ",\"lat\":%.6f,\"lon\":%.6f", r.lat, r.lon);
    out += buf;
}

std::string records_to_json(const std::vector<LogRecord> &records) {
    std::string out = "[\n";
    bool first = true;
    for (const auto &r : records) {
        if (!first) out += ",\n";
        first = false;
        std::string esc;
        out += "{\"id\":";
        out += std::to_string(r.id);
        out += ",\"ts\":";
        out += std::to_string(r.ts_unix);
        out += ",\"type\":\"";
        out += rec_type_name(r.type);
        out += "\",\"feature\":\"";
        json_escape(r.feature, esc);
        out += esc;
        esc.clear();
        out += "\",\"subject\":\"";
        json_escape(r.subject, esc);
        out += esc;
        esc.clear();
        out += "\",\"summary\":\"";
        json_escape(r.summary, esc);
        out += esc;
        out += "\"";
        append_coords_json(r, out);
        out += ",\"evidence\":[";
        bool ef = true;
        for (const auto &e : r.evidence) {
            if (!ef) out += ",";
            ef = false;
            esc.clear();
            out += "\"";
            json_escape(e, esc);
            out += esc;
            out += "\"";
        }
        out += "]}";
    }
    out += "\n]\n";
    return out;
}

std::string records_to_csv(const std::vector<LogRecord> &records) {
    std::string out = "id,ts_unix,type,feature,subject,summary,lat,lon,evidence\n";
    for (const auto &r : records) {
        out += std::to_string(r.id);
        out += ',';
        out += std::to_string(r.ts_unix);
        out += ',';
        out += rec_type_name(r.type);
        out += ',';
        std::string f;
        csv_field(r.feature, f);
        out += f;
        out += ',';
        f.clear();
        csv_field(r.subject, f);
        out += f;
        out += ',';
        f.clear();
        csv_field(r.summary, f);
        out += f;
        out += ',';
        if (r.has_coords) {
            char buf[32];
            snprintf(buf, sizeof(buf), "%.6f", r.lat);
            out += buf;
            out += ',';
            snprintf(buf, sizeof(buf), "%.6f", r.lon);
            out += buf;
        } else {
            out += ',';
        }
        out += ',';
        f.clear();
        std::string joined;
        for (std::size_t i = 0; i < r.evidence.size(); ++i) {
            if (i) joined += ';';
            joined += r.evidence[i];
        }
        csv_field(joined, f);
        out += f;
        out += '\n';
    }
    return out;
}

std::string records_to_kml(const std::vector<LogRecord> &records,
                           const std::string &doc_name) {
    std::string out =
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<kml xmlns=\"http://www.opengis.net/kml/2.2\">\n<Document>\n<name>";
    std::string esc;
    xml_escape(doc_name, esc);
    out += esc;
    out += "</name>\n";
    for (const auto &r : records) {
        if (!r.has_coords) continue;
        out += "<Placemark>\n<name>";
        esc.clear();
        xml_escape(r.feature + ": " + r.subject, esc);
        out += esc;
        out += "</name>\n<description>";
        esc.clear();
        xml_escape(r.summary, esc);
        out += esc;
        out += "</description>\n";
        char buf[96];
        snprintf(buf, sizeof(buf),
                 "<Point><coordinates>%.6f,%.6f,0</coordinates></Point>\n",
                 r.lon, r.lat);
        out += buf;
        out += "</Placemark>\n";
    }
    out += "</Document>\n</kml>\n";
    return out;
}

uint32_t crc32(const uint8_t *data, std::size_t n) {
    uint32_t crc = 0xffffffffu;
    for (std::size_t i = 0; i < n; ++i) {
        crc ^= data[i];
        for (int b = 0; b < 8; ++b)
            crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
    }
    return crc ^ 0xffffffffu;
}

static void put16(std::string &s, uint16_t v) {
    s += static_cast<char>(v & 0xff);
    s += static_cast<char>((v >> 8) & 0xff);
}
static void put32(std::string &s, uint32_t v) {
    put16(s, static_cast<uint16_t>(v & 0xffff));
    put16(s, static_cast<uint16_t>((v >> 16) & 0xffff));
}

std::string build_zip(const std::vector<ZipEntry> &entries) {
    std::string out;
    std::string central;
    for (const auto &e : entries) {
        uint32_t crc = crc32(reinterpret_cast<const uint8_t *>(e.data.data()),
                             e.data.size());
        uint32_t offset = static_cast<uint32_t>(out.size());
        put32(out, 0x04034b50u);  // local file header
        put16(out, 20);           // version needed
        put16(out, 0);            // flags
        put16(out, 0);            // method: stored
        put16(out, 0);            // mod time
        put16(out, 0x21);         // mod date: 1980-01-01
        put32(out, crc);
        put32(out, static_cast<uint32_t>(e.data.size()));
        put32(out, static_cast<uint32_t>(e.data.size()));
        put16(out, static_cast<uint16_t>(e.name.size()));
        put16(out, 0);            // extra length
        out += e.name;
        out += e.data;

        put32(central, 0x02014b50u);  // central directory header
        put16(central, 20);
        put16(central, 20);
        put16(central, 0);
        put16(central, 0);
        put16(central, 0);
        put16(central, 0x21);
        put32(central, crc);
        put32(central, static_cast<uint32_t>(e.data.size()));
        put32(central, static_cast<uint32_t>(e.data.size()));
        put16(central, static_cast<uint16_t>(e.name.size()));
        put16(central, 0);  // extra
        put16(central, 0);  // comment
        put16(central, 0);  // disk
        put16(central, 0);  // internal attrs
        put32(central, 0);  // external attrs
        put32(central, offset);
        central += e.name;
    }
    uint32_t central_offset = static_cast<uint32_t>(out.size());
    out += central;
    put32(out, 0x06054b50u);  // end of central directory
    put16(out, 0);
    put16(out, 0);
    put16(out, static_cast<uint16_t>(entries.size()));
    put16(out, static_cast<uint16_t>(entries.size()));
    put32(out, static_cast<uint32_t>(central.size()));
    put32(out, central_offset);
    put16(out, 0);
    return out;
}

void sha256_hex(const uint8_t *data, std::size_t n, char out[65]) {
    uint8_t digest[32];
    ctf::sha256(data, n, digest);
    static const char kHex[] = "0123456789abcdef";
    for (int i = 0; i < 32; ++i) {
        out[i * 2] = kHex[digest[i] >> 4];
        out[i * 2 + 1] = kHex[digest[i] & 0x0f];
    }
    out[64] = '\0';
}

std::string hash_manifest(const std::vector<ManifestEntry> &entries) {
    std::string out;
    for (const auto &e : entries) {
        char hex[65];
        sha256_hex(e.data, e.size, hex);
        out += hex;
        out += "  ";
        out += e.name;
        out += '\n';
    }
    return out;
}

} // namespace dash
} // namespace ctf
