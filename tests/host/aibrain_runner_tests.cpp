// Runner state-machine tests (stub kernel path): params plumbing,
// generate lifecycle, pump semantics, cancel. Konan lane, Dec 24, 2026.
#include "features/aibrain_runner.h"

#include <cstdio>
#include <cstring>
#include <string>

static int failures = 0;
static void expect(bool cond, const char *what) {
    if (!cond) { std::printf("FAIL: %s\n", what); ++failures; }
    else std::printf("ok: %s\n", what);
}

using namespace aibrain;

int main() {
    BoardClass ok{};
    ok.psram_ok = true;
    ok.psram_kb = 8192;
    board_class_override_for_test(ok);

    LlamaRunner &r = bundled_runner();
    expect(std::string(r.desc().backend_name).find("llamacpp-bundled") == 0,
           "runner backend identifies bundled");

    // fit-gated load: too-big model refuses with honest note
    ModelEntry big{};
    big.size_mb = 64;
    char note[128];
    expect(!r.load(big, 1024, note, sizeof(note)),
           "oversize model refused at runner gate");
    expect(std::string(note).find("does not fit") != std::string::npos,
           "refusal note truthful");

    ModelEntry m{};
    m.size_mb = 2;
    expect(r.load(m, 2048, note, sizeof(note)), "fits -> loads");
    expect(std::string(note).find("loaded") != std::string::npos,
           "load note set");

    // dashboard params plumbed
    LlamaRunner::Params p;
    p.temperature = 0.6f;
    p.n_predict_max = 8;
    r.set_params(p);
    expect(r.params().temperature == 0.6f, "params recorded");

    // lifecycle: double-start refused, cancel resets
    expect(r.generate_start("hello brain"), "generation starts");
    expect(!r.generate_start("again"), "busy double-start refused");
    IKernel::Event ev;
    int toks = 0, finished = 0;
    for (int i = 0; i < 32; ++i) {
        if (!r.pump(ev)) break;
        if (ev.kind == KernelEvent::kToken) ++toks;
        if (ev.kind == KernelEvent::kFinished) ++finished;
    }
    expect(toks >= 1, "stub tokens flowed");
    expect(finished == 1, "exactly one finish");

    // cancel path
    expect(r.generate_start("next prompt"), "restart after finish");
    r.generate_cancel();
    expect(!r.pump(ev), "pump after cancel quiet");
    expect(!r.generate_start(""), "empty prompt refused");

    if (failures == 0) std::printf("AIBRAIN_RUNNER: ALL OK\n");
    else std::printf("AIBRAIN_RUNNER: %d CHECK(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
