#pragma once

// Minimal HTTP/1.1 wire layer for the dashboard: request parsing and
// response serialization, kept pure so host tests exercise the exact
// bytes the USB transport moves. Only what the dashboard needs:
// GET/POST, query strings, a handful of headers, content-length bodies.

#include <cstddef>
#include <string>

#include "features/dashboard/dash_api.h"

namespace ctf {
namespace dash {

// Parses a request head (+body when Content-Length is present and the
// buffer holds it). Returns false on anything malformed — the
// transport answers 400 and closes rather than guessing.
bool dash_parse_request(const char *buf, std::size_t n, HttpRequest &out);

// "HTTP/1.1 <status> ...\r\n" + headers + body. Connection: close —
// the dashboard is a plug-in bench tool, one request per connection
// keeps the device side stateless.
std::string dash_serialize_response(const HttpResponse &r);

} // namespace dash
} // namespace ctf
