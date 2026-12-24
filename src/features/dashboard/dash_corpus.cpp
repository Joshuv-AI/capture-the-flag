#include "features/dashboard/dash_corpus.h"

#include <algorithm>
#include <map>
#include <tuple>

#include "features/dashboard/dash_export.h"  // sha256_hex

namespace ctf {
namespace dash {

std::vector<CorpusEntry> corpus_build(const std::vector<LogRecord> &records) {
    // Keyed aggregation: the raw subject is used only as map input and
    // as hash input — the stored key is the hash itself.
    std::map<std::tuple<std::string, std::string, std::string>, uint32_t> groups;
    for (const LogRecord &r : records) {
        char hash[65];
        sha256_hex(reinterpret_cast<const uint8_t *>(r.subject.data()),
                   r.subject.size(), hash);
        ++groups[std::make_tuple(r.feature, rec_type_name(r.type),
                                 std::string(hash, 64))];
    }
    std::vector<CorpusEntry> out;
    out.reserve(groups.size());
    for (const auto &kv : groups) {
        CorpusEntry e;
        e.feature = std::get<0>(kv.first);
        e.type = std::get<1>(kv.first);
        e.subject_hash = std::get<2>(kv.first);
        e.count = kv.second;
        out.push_back(e);
    }
    // The map already yields (feature, type, hash) order; sort anyway so
    // the ordering guarantee does not depend on the container choice.
    std::sort(out.begin(), out.end(),
              [](const CorpusEntry &a, const CorpusEntry &b) {
                  if (a.feature != b.feature) return a.feature < b.feature;
                  if (a.type != b.type) return a.type < b.type;
                  return a.subject_hash < b.subject_hash;
              });
    return out;
}

std::string corpus_to_json(const std::vector<CorpusEntry> &entries) {
    // Feature and type are device-generated identifiers and the subject
    // is a hex hash — none can contain quotes or control characters, so
    // they are emitted directly; counts are plain numbers.
    std::string out =
        "{\"kind\":\"corpus-export\","
        "\"carries\":\"patterns, hashes and counts only\","
        "\"coordinates\":\"dropped\",\"peer_ids\":\"sha256-hashed\","
        "\"entries\":[";
    bool first = true;
    for (const CorpusEntry &e : entries) {
        if (!first) out += ',';
        first = false;
        out += "{\"feature\":\"" + e.feature + "\",\"type\":\"" + e.type +
               "\",\"subject_sha256\":\"" + e.subject_hash +
               "\",\"count\":" + std::to_string(e.count) + "}";
    }
    out += "]}";
    return out;
}

} // namespace dash
} // namespace ctf
