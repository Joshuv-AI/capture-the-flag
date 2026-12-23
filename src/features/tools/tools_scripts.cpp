#include "tools_scripts.h"

namespace ctf {
namespace {
ScriptEngine *g_engine = nullptr;

std::string header_tag(const std::string &head, const std::string &tag) {
    const std::string needle = "@" + tag;
    std::size_t pos = 0;
    while ((pos = head.find(needle, pos)) != std::string::npos) {
        std::size_t v = pos + needle.size();
        while (v < head.size() && (head[v] == ' ' || head[v] == '\t')) ++v;
        std::size_t e = v;
        while (e < head.size() && head[e] != '\n' && head[e] != '\r') ++e;
        return head.substr(v, e - v);
    }
    return "";
}
std::string basename_of(const std::string &path) {
    const auto slash = path.find_last_of('/');
    return slash == std::string::npos ? path : path.substr(slash + 1);
}
} // namespace

ScriptInfo script_info_parse(const std::string &path, const std::string &source) {
    ScriptInfo info;
    info.path = path;
    info.size = source.size();
    const std::string head = source.substr(0, 2048);
    info.name = header_tag(head, "name");
    info.version = header_tag(head, "version");
    info.author = header_tag(head, "author");
    if (info.name.empty()) info.name = basename_of(path);
    return info;
}

bool script_list(Storage &st, const std::string &dir,
                 std::vector<ScriptInfo> &out) {
    out.clear();
    std::vector<Storage::Entry> entries;
    if (!st.list_dir(dir, entries)) return false;
    for (const auto &e : entries) {
        if (e.is_dir) continue;
        if (e.name.size() < 3 || e.name.compare(e.name.size() - 3, 3, ".js") != 0) continue;
        std::vector<uint8_t> bytes;
        const std::string path = dir + "/" + e.name;
        std::string source;
        if (st.read_file(path, bytes))
            source.assign(reinterpret_cast<const char *>(bytes.data()), bytes.size());
        out.push_back(script_info_parse(path, source));
    }
    return true;
}

void script_engine_install(ScriptEngine *engine) { g_engine = engine; }
bool script_engine_present() { return g_engine != nullptr; }

ScriptRunStatus script_run(Storage &st, const std::string &path,
                           std::string &output) {
    output.clear();
    if (!g_engine) return ScriptRunStatus::kRuntimeNotInstalled;
    std::vector<uint8_t> bytes;
    if (!st.read_file(path, bytes)) return ScriptRunStatus::kNotFound;
    const std::string source(reinterpret_cast<const char *>(bytes.data()), bytes.size());
    return g_engine->run(source, output);
}

} // namespace ctf
