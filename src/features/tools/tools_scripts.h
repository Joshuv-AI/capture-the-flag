#pragma once

// Scripts & Apps integration point (Tools T5) — Lane 4.
//
// The ONE on-device scripting runtime is M246 JavaScript (winner:
// Bruce's JavaScript interpreter, AGPL-3.0; GhostESP's Lua
// "GhostScript" M364 and the Lua binding note deduped into it per
// CR-5 — one runtime ships, JS wins). Bruce's interpreter is built
// on a JS engine whose sources are NOT vendored in this repo, so the
// engine itself is not built here; what IS built is the integration
// point every consumer needs, so the engine drops in without
// touching callers:
//   - a script registry (name/source listing from SD, M359 native
//     SD app system shares the listing),
//   - the JS App Store listing shape (M247: name/version/author
//     parsed from a script header comment),
//   - a run dispatch that reports kRuntimeNotInstalled honestly
//     instead of pretending to execute (status honesty rule).
// When the engine is vendored, script_engine_install() is called at
// boot with the real backend and every surface lights up unchanged.

#include <cstdint>
#include <string>
#include <vector>

#include "tools_storage.h"

namespace ctf {

struct ScriptInfo {
    std::string name;     // from "// @name" header or the filename
    std::string version;  // "// @version"
    std::string author;   // "// @author"
    std::string path;     // storage path
    std::size_t size = 0;
};
// Parse a script's store header (first 2 KiB scanned for @-tags).
ScriptInfo script_info_parse(const std::string &path, const std::string &source);
// List scripts under a directory (default /scripts) on storage.
bool script_list(Storage &st, const std::string &dir,
                 std::vector<ScriptInfo> &out);

enum class ScriptRunStatus : uint8_t {
    kOk = 0,
    kRuntimeNotInstalled,  // engine not vendored yet — said plainly
    kNotFound,
    kEngineError,
};
struct ScriptEngine {
    virtual ~ScriptEngine() = default;
    virtual ScriptRunStatus run(const std::string &source, std::string &output) = 0;
    virtual const char *name() const = 0;  // e.g. "Bruce JavaScript (mJS)"
};
void script_engine_install(ScriptEngine *engine);  // boot-time, device glue
bool script_engine_present();
ScriptRunStatus script_run(Storage &st, const std::string &path,
                           std::string &output);

} // namespace ctf
