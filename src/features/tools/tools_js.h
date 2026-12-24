#pragma once

// M246 JavaScript engine — Lane 7 completion (Dec 24, 2026).
//
// PROVENANCE / HONEST SCOPE: the parity winner is Bruce's JavaScript
// interpreter (AGPL-3.0, built on mJS). Bruce's sources are still NOT
// vendored in this repo and no clean fetch exists in the Dec 24
// sources/ pool, so the verbatim Bruce engine remains owed. What this
// file ships instead is an ORIGINAL, dependency-free interpreter for a
// documented JS subset, plugged into the existing ScriptEngine seam
// (tools_scripts.h) so scripts actually execute instead of reporting
// kRuntimeNotInstalled:
//
//   supported: var/let/const declarations, assignment (+= -= *= /=),
//   number + string values, + - * / % (with JS string-concat on +),
//   parentheses, unary -, // and /* */ comments, semicolons/newlines,
//   print(x) / log(x) appending to the run output, string escapes
//   \n \t \\ \" \', String(x) / Number(x) conversion calls.
//   NOT supported (reported as kEngineError, never silently wrong):
//   objects, arrays, functions, loops, conditionals, property access.
//
// When Bruce's engine is vendored it replaces this backend behind the
// same seam and the subset limit disappears; until then the Tools
// screen must keep saying "subset engine" — see tools_js_engine_name().

#include <string>

#include "tools_scripts.h"

namespace ctf {

// A ScriptEngine backed by the built-in subset interpreter.
class SubsetJsEngine : public ScriptEngine {
public:
    ScriptRunStatus run(const std::string &source, std::string &output) override;
    const char *name() const override { return "CTF subset JS (M246)"; }
};

// Human-honest engine label for the Scripts screen.
const char *js_engine_name();
// Run one source string through the subset interpreter directly
// (host-test entry; same code path as SubsetJsEngine::run).
ScriptRunStatus js_subset_run(const std::string &source, std::string &output,
                              std::string &error);

} // namespace ctf
