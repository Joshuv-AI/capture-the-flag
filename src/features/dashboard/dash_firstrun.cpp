// Dashboard mirroring route for the first-run checklist (DC-5 / G8).
// See dash_firstrun.h. One shared record with the device wizard:
// every read renders firstrun::fr_record(), every write settles a
// step in that same record and saves it.

#include "features/dashboard/dash_firstrun.h"

#include <cstdlib>

namespace ctf {
namespace dash {
namespace fr = ctf::firstrun;

namespace {

uint32_t (*g_now_fn)() = nullptr;
uint32_t now() { return g_now_fn ? g_now_fn() : 0; }

HttpResponse json_response(int status, const std::string &body) {
    HttpResponse r;
    r.status = status;
    r.content_type = "application/json";
    r.body = body;
    return r;
}

HttpResponse error_response(int status, const char *msg) {
    return json_response(status,
                         std::string("{\"error\":\"") + msg + "\"}");
}

// Minimal {"step":N} body read — same flat-body style as dash_api.
bool body_step(const std::string &body, int &step) {
    const std::size_t p = body.find("\"step\"");
    if (p == std::string::npos) return false;
    const char *s = body.c_str() + p + 6;
    while (*s == ' ' || *s == ':' || *s == '\t') ++s;
    if (*s < '0' || *s > '9') return false;
    step = std::atoi(s);
    return step >= 0 && step < fr::kStepCount;
}

} // namespace

void dash_firstrun_set_clock(uint32_t (*now_fn)()) { g_now_fn = now_fn; }

HttpResponse dash_firstrun_handle(const HttpRequest &req) {
    if (req.path == "/api/firstrun" && req.method == "GET") {
        // A dashboard session reaching this route is the first-connect
        // event for step 4 (no-op once settled — terminal states never
        // change, so repeat reads never rewrite the timestamp).
        fr::fr_dashboard_connected(fr::fr_record(), now());
        return json_response(200, fr::fr_to_json(fr::fr_record()));
    }
    if (req.path == "/api/firstrun/skip" && req.method == "POST") {
        int step = -1;
        if (!body_step(req.body, step))
            return error_response(400, "step is required");
        if (!fr::fr_skip(fr::fr_record(), static_cast<fr::Step>(step), now()))
            return error_response(409, "step already settled");
        return json_response(200, fr::fr_to_json(fr::fr_record()));
    }
    return error_response(404, "unknown firstrun route");
}

} // namespace dash
} // namespace ctf
