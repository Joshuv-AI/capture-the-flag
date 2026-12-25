// Capture-lane tests (ctfcap.{h,cpp}): round-trips, ring overflow,
// console pairing, ATG classification through the importer, codec
// note extraction. Konan lane, Dec 24, 2026.
#include "features/red/ctfcap.h"

#include <cstdio>
#include <cstring>
#include <string>

static int failures = 0;
static void expect(bool cond, const char *what) {
    if (!cond) { std::printf("FAIL: %s\n", what); ++failures; }
    else std::printf("ok: %s\n", what);
}

using namespace ctfcap;

int main() {
    // ---- recorder basics + round trip
    {
        Recorder rec(8);
        rec.add(Medium::kBle, Dir::kIn, 1 /*Solum*/, 1000,
                (const uint8_t *)"\x02\x01\x06SOLM", 6);
        rec.add(Medium::kTcpConsole, Dir::kOut, 0, 1100,
                (const uint8_t *)"I10100\r", 7, "I10100");
        rec.add(Medium::kTcpConsole, Dir::kIn, 0, 1150,
                (const uint8_t *)"I10100\r\n13\r\n", 13);
        expect(rec.count() == 3, "three records held");
        expect(!rec.overflowed(), "no overflow at 3/8");

        auto img = rec.flush_to_ctfcap("CYD-1", "grocery ESL sweep");
        expect(img.compare(0, 7, "CTFCAP1") == 0, "image header");
        expect(img.find("H device=CYD-1") != std::string::npos,
               "device meta");
        expect(img.find("R 1100 tcp-console out 0 4931303130300d") !=
                   std::string::npos,
               "request record hex verbatim (I10100\\r)");
        expect(img.find("# I10100") != std::string::npos,
               "ascii note carried");
        expect(img.find("H note=grocery ESL sweep") != std::string::npos,
               "medium note meta present when set");
    }
    // ---- ring overflow honesty
    {
        Recorder rec(4);
        for (int i = 0; i < 9; ++i) {
            uint8_t b = (uint8_t)i;
            rec.add(Medium::kSubGhz, Dir::kIn, 0, (uint32_t)i, &b, 1);
        }
        expect(rec.count() == 4, "ring capped at capacity");
        expect(rec.overflowed(), "overflow flagged");
        auto img = rec.flush_to_ctfcap("t", "");
        // Oldest (0) dropped; the four newest (5-8) present.
        expect(img.find("R 8 ") != std::string::npos, "newest kept");
        expect(img.find("R 5 ") != std::string::npos, "mid kept");
        expect(img.find("R 0 ") == std::string::npos &&
                   img.find("R 4 ") == std::string::npos,
               "pre-ring records evicted");
    }
    // ---- console logger pairing + transcript
    {
        ConsoleLogger cl;
        cl.log_request("I10200\r", 100);
        cl.log_response("<shift reply bytes>", 150);
        expect(cl.recorder().count() == 2, "paired two records");
        expect(cl.transcript().find("> I10200") != std::string::npos &&
                   cl.transcript().find("< ") != std::string::npos,
               "transcript both directions");
        auto img = cl.recorder().flush_to_ctfcap("forecourt", "");
        expect(img.find("tcp-console out") != std::string::npos &&
                   img.find("tcp-console in") != std::string::npos,
               "direction tagged in image");
    }
    // ---- importer: classify ATG reply captured in the field
    {
        Recorder rec(16);
        rec.add(Medium::kTcpConsole, Dir::kOut, 0, 10,
                (const uint8_t *)"I10100\r", 7, "poll");
        const char *reply =
            "I10100\r\n13\r\n"
            " 1,Diesel,3000.00,2995.00,900.00,55.00,5.00,22.0,OK\r\n";
        rec.add(Medium::kTcpConsole, Dir::kIn, 0, 40,
                (const uint8_t *)reply, strlen(reply), "inventory");
        auto img = rec.flush_to_ctfcap("station-visit", "");
        auto st = ingest_ctfcap(img);
        expect(st.header_ok && st.records == 2, "importer counted records");
        // The reply blob concatenates request+response; parser sees
        // the inventory heading inside, classifies inventory, and
        // the Diesel row must parse as one tank row.
        expect(st.atg_replies_parsed == 1, "ATG reply classified");
        expect(st.atg_tank_rows == 1, "one tank row recognized");
        expect(st.errors == 0, "no errors on clean image");

        auto junk = ingest_ctfcap("GARBAGE HEADER\nR 1 2 3 4 5\n");
        expect(!junk.header_ok, "foreign format refused politely");
    }
    // ---- importer resilience + codec notes
    {
        Recorder rec(16);
        rec.add(Medium::kBle, Dir::kIn, 1, 1,
                (const uint8_t *)"\x1A\xFF\x02SOLM\x07\x08", 8);
        rec.add(Medium::kBle, Dir::kIn, 1, 2,
                (const uint8_t *)"\x1A\xFF\x02SOLM\x09\x0A", 8);
        rec.add(Medium::kIr, Dir::kOut, 3, 3,
                (const uint8_t *)"\x80\x12", 2);
        // corrupt hex line via direct image surgery
        auto img = rec.flush_to_ctfcap("aisle", "");
        std::string tampered = img;
        // Break the LAST record's hex (Pricer "8012" -> "zz12").
        const std::size_t pos = tampered.rfind(" 8012");
        if (pos != std::string::npos) tampered.replace(pos, 5, " zz12");
        auto st = ingest_ctfcap(tampered);
        expect(st.errors >= 1, "junk hex counted, ingest continued");
        auto notes = codec_notes_esl(img);
        expect(notes.size() == 2, "two vendor groups (Solum + Pricer)");
        if (notes.size() == 2) {
            bool solm_has_8 = false;
            for (auto l : notes[0].length_classes)
                if (l == 8) solm_has_8 = true;
            expect(solm_has_8, "SoluM 8-byte class captured");
            expect(notes[0].leading_bytes.size() == 1,
                   "identical prefixes deduped (codec gold)");
        }
    }
    // ---- sanitize paths
    {
        Recorder rec(2);
        rec.add(Medium::kTcpGeneric, Dir::kIn, 0, 1,
                (const uint8_t *)"ctrl\x01chars\x7F ok", 14, "note\x02here");
        auto img = rec.flush_to_ctfcap("d", "");
        expect(img.find("\x01") == std::string::npos &&
                   img.find("\x7F") == std::string::npos &&
                   img.find("\x02") == std::string::npos,
               "control bytes scrubbed from ascii projections");
        // Oversize truncation.
        uint8_t big[600];
        memset(big, 0xAB, sizeof(big));
        rec.add(Medium::kSubGhz, Dir::kIn, 0, 2, big, sizeof(big));
        auto img2 = rec.flush_to_ctfcap("d", "");
        expect(img2.find("R 2 ") != std::string::npos &&
               img2.find("ab") != std::string::npos,
               "oversize frame truncated not dropped");
    }

    if (failures == 0) std::printf("CTFCAP: ALL OK\n");
    else std::printf("CTFCAP: %d CHECK(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
