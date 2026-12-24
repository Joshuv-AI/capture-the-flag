#include "features/dashboard/dash_http.h"

#include <cctype>
#include <cstdlib>
#include <cstring>

namespace ctf {
namespace dash {

static std::string lower(std::string s) {
    for (auto &c : s)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

static std::string trim(const std::string &s) {
    std::size_t a = s.find_first_not_of(" \t");
    if (a == std::string::npos) return "";
    std::size_t b = s.find_last_not_of(" \t\r");
    return s.substr(a, b - a + 1);
}

static int hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static std::string url_decode(const std::string &in) {
    std::string out;
    for (std::size_t i = 0; i < in.size(); ++i) {
        if (in[i] == '%' && i + 2 < in.size() + 0 && i + 2 <= in.size() - 1) {
            int hi = hexval(in[i + 1]), lo = hexval(in[i + 2]);
            if (hi >= 0 && lo >= 0) {
                out += static_cast<char>(hi * 16 + lo);
                i += 2;
                continue;
            }
        }
        out += (in[i] == '+') ? ' ' : in[i];
    }
    return out;
}

bool dash_parse_request(const char *buf, std::size_t n, HttpRequest &out) {
    std::string s(buf, n);
    std::size_t line_end = s.find("\r\n");
    if (line_end == std::string::npos) return false;
    std::string line = s.substr(0, line_end);
    std::size_t sp1 = line.find(' ');
    std::size_t sp2 = line.rfind(' ');
    if (sp1 == std::string::npos || sp2 == sp1) return false;
    out.method = line.substr(0, sp1);
    if (out.method != "GET" && out.method != "POST") return false;
    std::string target = line.substr(sp1 + 1, sp2 - sp1 - 1);
    if (line.substr(sp2 + 1) != "HTTP/1.1" && line.substr(sp2 + 1) != "HTTP/1.0")
        return false;

    std::size_t q = target.find('?');
    out.path = url_decode(q == std::string::npos ? target : target.substr(0, q));
    if (q != std::string::npos) {
        std::string qs = target.substr(q + 1);
        std::size_t pos = 0;
        while (pos <= qs.size()) {
            std::size_t amp = qs.find('&', pos);
            std::string pair = qs.substr(pos, amp == std::string::npos
                                                  ? std::string::npos
                                                  : amp - pos);
            if (!pair.empty()) {
                std::size_t eq = pair.find('=');
                if (eq == std::string::npos)
                    out.query.push_back({url_decode(pair), ""});
                else
                    out.query.push_back({url_decode(pair.substr(0, eq)),
                                         url_decode(pair.substr(eq + 1))});
            }
            if (amp == std::string::npos) break;
            pos = amp + 1;
        }
    }

    std::size_t pos = line_end + 2;
    std::size_t body_at = std::string::npos;
    long content_length = 0;
    while (pos < s.size()) {
        std::size_t e = s.find("\r\n", pos);
        if (e == std::string::npos) return false;
        if (e == pos) {  // blank line: end of head
            body_at = pos + 2;
            break;
        }
        std::string h = s.substr(pos, e - pos);
        std::size_t colon = h.find(':');
        if (colon == std::string::npos) return false;
        std::string name = lower(trim(h.substr(0, colon)));
        std::string value = trim(h.substr(colon + 1));
        if (name == "content-length")
            content_length = std::strtol(value.c_str(), nullptr, 10);
        out.headers.push_back({name, value});
        pos = e + 2;
    }
    if (body_at == std::string::npos) return false;
    if (content_length < 0 || content_length > 65536) return false;
    if (s.size() - body_at < static_cast<std::size_t>(content_length))
        return false;  // body not fully arrived yet
    out.body = s.substr(body_at, static_cast<std::size_t>(content_length));
    return true;
}

static const char *status_text(int status) {
    switch (status) {
        case 200: return "OK";
        case 400: return "Bad Request";
        case 404: return "Not Found";
        case 409: return "Conflict";
        default: return "Error";
    }
}

std::string dash_serialize_response(const HttpResponse &r) {
    std::string out = "HTTP/1.1 ";
    out += std::to_string(r.status);
    out += ' ';
    out += status_text(r.status);
    out += "\r\nContent-Type: ";
    out += r.content_type;
    out += "\r\nContent-Length: ";
    out += std::to_string(r.body.size());
    if (!r.content_encoding.empty()) {
        out += "\r\nContent-Encoding: ";
        out += r.content_encoding;
    }
    out += "\r\nConnection: close\r\nCache-Control: no-store\r\n\r\n";
    out += r.body;
    return out;
}

} // namespace dash
} // namespace ctf
