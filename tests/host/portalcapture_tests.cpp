// Portal-capture backend tests (F1 lane): urlencoded parsing, field
// heuristics, store lifecycle + caps, exporters, pack hints.
#include "features/portalcapture.h"

#include <cstdio>
#include <cstring>
#include <string>

static int failures = 0;
static void expect(bool cond, const char *what) {
    if (!cond) { std::printf("FAIL: %s\n", what); ++failures; }
    else std::printf("ok: %s\n", what);
}

using namespace portalcapture;

int main() {
    // ---- urlencoded parse (incl. + as space, %XX)
    {
        std::vector<std::pair<std::string, std::string>> f;
        expect(parse_urlencoded("user=josh%40mail.com&pass=my+secret", f),
               "parses body");
        expect(f.size() == 2 && f[0].first == "user" &&
                   f[0].second == "josh@mail.com",
               "percent-decode correct");
        expect(f[1].second == "my secret", "+ becomes space");
        expect(!parse_urlencoded("novalue", f), "bare key refused");
        expect(!parse_urlencoded("", f), "empty refused");
        expect(!parse_urlencoded("a=%zz", f), "bad hex refused");
    }

    // ---- heuristics: majority vocabulary
    {
        expect(looks_like_username("username"), "username hits");
        expect(looks_like_username("email_address"), "email variant hits");
        expect(looks_like_username("logIn"), "case-insensitive");
        expect(looks_like_secret("pass"), "pass hits");
        expect(looks_like_secret("Password2"), "compound secret hits");
        expect(!looks_like_username("color"), "non-cred ignored");
        expect(looks_like_secret("password_hint"),
               "contains-semantics documented: any key containing pass hits");
    }

    // ---- store lifecycle + classification
    {
        store_reset();
        CaptureRecord r;
        r.ts_ms = 1000;
        std::snprintf(r.portal_template, sizeof(r.portal_template), "hotel1");
        std::snprintf(r.ssid, sizeof(r.ssid), "Free_Hotel_WiFi");
        std::snprintf(r.client_mac, sizeof(r.client_mac), "aa:bb:cc:11:22:33");
        r.fields = {{"email", "josh@mail.com"}, {"pass", "hunter2"}};
        expect(store_add(r), "record added");
        expect(store_count() == 1, "count 1");
        expect(store_count_with_credentials() == 1, "cred-bearing counted");
        expect(store_at(0)->has_user_field && store_at(0)->has_secret_field,
               "classification flags set");

        // Retention cap FIFO.
        for (int i = 0; i < kMaxRecords + 5; ++i) {
            CaptureRecord rr = r;
            rr.ts_ms = 2000u + i;
            rr.fields = {{"u" + std::to_string(i), "x"}};
            store_add(rr);
        }
        expect(store_count() == kMaxRecords, "cap enforced");
        expect(store_at(0)->ts_ms != 1000, "oldest evicted (FIFO)");
        expect(store_erase(0), "erase works");
        expect(store_count() == kMaxRecords - 1, "erase counts");
    }

    // ---- exporters
    {
        store_reset();
        CaptureRecord r;
        r.ts_ms = 42;
        std::snprintf(r.portal_template, sizeof(r.portal_template), "t1");
        std::snprintf(r.ssid, sizeof(r.ssid), "AP");
        std::snprintf(r.client_mac, sizeof(r.client_mac), "ff:ee:dd:cc:bb:aa");
        r.fields = {{"user", "jo\"hn"}, {"pass", "s<et>"}};
        store_add(r);
        auto js = record_to_json(*store_at(0));
        expect(js.find("\"user\":\"jo\\\"hn\"") != std::string::npos,
               "json escapes quotes");
        expect(js.find("\"has_cred\":true") != std::string::npos,
               "cred flag in json");
        auto all = store_to_json();
        expect(all.front() == '[' && all.back() == ']', "array image");
        auto tri = store_to_triage_text();
        expect(tri.find("user='jo") != std::string::npos &&
                   tri.find("pass=<set>") != std::string::npos,
               "triage lines grep-ready");
    }

    // ---- pack hints extend heuristics (SPACK pipeline)
    {
        TemplateHints h;
        expect(parse_portal_fields_pack_line(
                   "portal-fields|tpl_hotel|user:acct,subscriber secret:pin,"
                   "passcode",
                   h),
               "pack line parses");
        expect(std::string(h.tpl) == "tpl_hotel" &&
                   h.user_keys.size() == 2 && h.secret_keys.size() == 2,
               "hints fields");
        template_hints_apply(h);
        expect(template_hints_count() == 1, "hint stored");
        expect(looks_like_username("subscriber_id"),
               "pack hint extends user detection");
        expect(looks_like_secret("pin_code"),
               "pack hint extends secret detection");
        expect(!parse_portal_fields_pack_line(
                   "nope|x|user:a", h),
               "wrong prefix refused");
        expect(!parse_portal_fields_pack_line(
                   "portal-fields|t|banana:x", h),
               "unknown class refused");
    }

    if (failures == 0) std::printf("PORTALCAPTURE: ALL OK\n");
    else std::printf("PORTALCAPTURE: %d CHECK(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
