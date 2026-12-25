// ESL write-engine tests (esl_write.{h,cpp}). Konan lane, Dec 24, 2026.
// Build & run: g++ -std=c++17 -g -O1 -Isrc -Isrc/features
//   tests/host/esl_write_tests.cpp src/features/red/esl_write.cpp
//   -o /tmp/esl && /tmp/esl
#include "features/red/esl_write.h"

#include <cstdio>
#include <cstring>
#include <string>

static int failures = 0;
static void expect(bool cond, const char *what) {
    if (!cond) { std::printf("FAIL: %s\n", what); ++failures; }
    else std::printf("ok: %s\n", what);
}

using namespace esl;

static bool fake_encoder(const TagRecord &, double,
                         std::vector<uint8_t> &out) {
    out = {0xAA, 0x55, 0x01};  // deterministic stand-in codec bytes
    return true;
}
static bool failing_encoder(const TagRecord &, double,
                            std::vector<uint8_t> &) {
    return false;
}

int main() {
    store_reset();
    expect(!bind_codec(Vendor::kUnknown, fake_encoder),
           "unknown vendor codec refused");
    expect(!bind_codec(Vendor::kSolum, nullptr), "null codec refused");

    TagRecord t{};
    std::snprintf(t.tag_id, sizeof(t.tag_id), "SOL-04211");
    t.vendor = Vendor::kSolum;
    std::snprintf(t.product, sizeof(t.product), "Whole Milk 1G");
    expect(tag_add(t), "tag added");
    expect(!tag_add(t), "duplicate tag refused");
    expect(tag_count() == 1, "count = 1");

    // Price update queues op; codec unbound => stays pending honestly.
    expect(tag_update_price("SOL-04211", 4.29), "price queued");
    expect(pending_count() == 1, "one pending op");
    expect(pending_at(0)->state == UpdateOp::State::kPendingCodec,
           "pending-codec state (honest)");
    expect(drain_encodable(100) == 0, "unbound codec drains nothing");
    expect(pending_at(0)->state == UpdateOp::State::kPendingCodec,
           "still pending after drain w/o codec");

    // Update replaces rather than duplicates.
    expect(tag_update_price("SOL-04211", 3.99), "price re-queued");
    expect(pending_count() == 1, "still one op (replaced)");
    expect(pending_at(0)->new_price == 3.99, "op carries latest price");

    // Bind codec -> drain encodes.
    expect(bind_codec(Vendor::kSolum, fake_encoder), "codec bound");
    expect(codec_bound(Vendor::kSolum), "bound query");
    expect(!codec_bound(Vendor::kHanshow), "other vendor still unbound");
    expect(drain_encodable(200) == 1, "drain advances one op");
    expect(pending_at(0)->state == UpdateOp::State::kEncoded,
           "op now encoded");
    expect(pending_at(0)->encoded.size() == 3, "encoder bytes attached");
    expect(drain_encodable(300) == 0, "encoded op not re-drained");

    // Validation bounds.
    expect(!tag_update_price("NOPE", 1.0), "unknown tag refused");
    expect(!tag_update_price("SOL-04211", -1.0), "negative price refused");
    expect(!tag_update_price("SOL-04211", 1000000.0), "absurd price refused");

    // Failure path.
    expect(bind_codec(Vendor::kHanshow, failing_encoder),
           "failing codec bound");
    TagRecord h{};
    std::snprintf(h.tag_id, sizeof(h.tag_id), "HAN-01");
    h.vendor = Vendor::kHanshow;
    expect(tag_add(h), "hanshow tag added");
    expect(tag_update_price("HAN-01", 9.99), "hanshow price queued");
    drain_encodable(400);
    expect(pending_at(1)->state == UpdateOp::State::kFailed,
           "encoder failure = kFailed (not fake success)");

    // Pack-line round trip.
    auto line = emit_pack_line(*tag_at(0));
    expect(line.compare(0, 4, "esl|") == 0 &&
               line.find("SoluM|SOL-04211|3.99") != std::string::npos,
           "emit pack line");
    char tg[24], prod[33]; Vendor v; double pr;
    expect(parse_pack_line("esl|Hanshow|H2|12.5|Eggs Dozen", tg,
                           sizeof(tg), v, pr, prod, sizeof(prod)),
           "parse hanshow line");
    expect(v == Vendor::kHanshow && pr == 12.5 &&
               std::strcmp(tg, "H2") == 0 &&
               std::strcmp(prod, "Eggs Dozen") == 0,
           "parsed fields correct");
    expect(!parse_pack_line("nofmt|x|y|1", tg, sizeof(tg), v, pr, prod,
                            sizeof(prod)),
           "wrong-prefix line refused");
    expect(!parse_pack_line("esl|Mystery|T|1.0", tg, sizeof(tg), v, pr,
                            prod, sizeof(prod)),
           "unknown vendor line refused");
    expect(!parse_pack_line("esl|Solum||abc", tg, sizeof(tg), v, pr, prod,
                            sizeof(prod)),
           "bad price refused");

    // Removal drops pending ops (state hygiene).
    expect(tag_remove("SOL-04211"), "tag removed");
    expect(tag_count() == 1, "one tag left");
    expect(pending_count() == 1, "sol op dropped on removal");

    char sb[128];
    summary(sb, sizeof(sb));
    expect(sb[0] != '\0', "summary nonempty");

    if (failures == 0) std::printf("ESL_WRITE: ALL OK\n");
    else std::printf("ESL_WRITE: %d CHECK(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
