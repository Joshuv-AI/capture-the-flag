// ESL write-engine — implementation (see esl_write.h). Konan lane,
// Dec 24, 2026. The radio codecs stay unbound by design until
// captured-session grounding lands per vendor (Confidence Rule); the
// store/queue/pack schema here are the protocol-agnostic skeleton
// those codecs plug into.
#include "features/red/esl_write.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cstdlib>

namespace esl {

const char *vendor_name(Vendor v) {
    switch (v) {
        case Vendor::kSolum: return "SoluM";
        case Vendor::kHanshow: return "Hanshow";
        case Vendor::kPricer: return "Pricer";
        case Vendor::kSes: return "SES-imagotage";
        default: return "unknown";
    }
}

namespace {
TagRecord g_tags[kMaxTags];
std::size_t g_tag_n = 0;
std::vector<UpdateOp> g_pending;
EncodeFn g_codec[5] = {nullptr, nullptr, nullptr, nullptr, nullptr};

std::size_t vendor_index(Vendor v) { return static_cast<std::size_t>(v); }

int find_tag(const char *id) {
    for (std::size_t i = 0; i < g_tag_n; ++i)
        if (std::strcmp(g_tags[i].tag_id, id) == 0) return static_cast<int>(i);
    return -1;
}
}  // namespace

void store_reset() {
    g_tag_n = 0;
    g_pending.clear();
}

bool tag_add(const TagRecord &t) {
    if (t.tag_id[0] == '\0') return false;
    if (find_tag(t.tag_id) >= 0) return false;      // no duplicate ids
    if (g_tag_n >= kMaxTags) return false;
    g_tags[g_tag_n++] = t;
    return true;
}

bool tag_update_price(const char *tag_id, double price) {
    const int idx = find_tag(tag_id);
    if (idx < 0) return false;
    if (price < 0.0 || price > 999999.99) return false;
    TagRecord &t = g_tags[idx];
    t.price = price;
    t.price_set = true;
    // One pending op per tag (replace any earlier pending one).
    for (auto &op : g_pending) {
        if (std::strcmp(op.tag_id, tag_id) == 0 &&
            op.state == UpdateOp::State::kPendingCodec) {
            op.new_price = price;
            op.queued_s = op.queued_s;  // original enqueue time kept
            std::snprintf(op.product, sizeof(op.product), "%s", t.product);
            return true;
        }
    }
    UpdateOp op{};
    std::snprintf(op.tag_id, sizeof(op.tag_id), "%s", tag_id);
    op.vendor = t.vendor;
    op.new_price = price;
    std::snprintf(op.product, sizeof(op.product), "%s", t.product);
    g_pending.push_back(op);
    return true;
}

bool tag_remove(const char *tag_id) {
    const int idx = find_tag(tag_id);
    if (idx < 0) return false;
    for (std::size_t i = idx; i + 1 < g_tag_n; ++i) g_tags[i] = g_tags[i + 1];
    --g_tag_n;
    // Drop pending ops for it (state hygiene).
    g_pending.erase(std::remove_if(g_pending.begin(), g_pending.end(),
                                   [&](const UpdateOp &op) {
                                       return std::strcmp(op.tag_id,
                                                          tag_id) == 0;
                                   }),
                    g_pending.end());
    return true;
}

std::size_t tag_count() { return g_tag_n; }
const TagRecord *tag_at(std::size_t i) {
    return i < g_tag_n ? &g_tags[i] : nullptr;
}
std::size_t pending_count() { return g_pending.size(); }
const UpdateOp *pending_at(std::size_t i) {
    return i < g_pending.size() ? &g_pending[i] : nullptr;
}

bool bind_codec(Vendor v, EncodeFn fn) {
    if (v == Vendor::kUnknown || fn == nullptr) return false;
    g_codec[vendor_index(v)] = fn;
    return true;
}

bool codec_bound(Vendor v) {
    return v != Vendor::kUnknown && g_codec[vendor_index(v)] != nullptr;
}

std::size_t drain_encodable(uint32_t now_s) {
    (void)now_s;
    std::size_t advanced = 0;
    for (auto &op : g_pending) {
        if (op.state != UpdateOp::State::kPendingCodec) continue;
        const int idx = find_tag(op.tag_id);
        if (idx < 0) { op.state = UpdateOp::State::kFailed; continue; }
        EncodeFn fn = g_codec[vendor_index(op.vendor)];
        if (fn == nullptr) continue;   // stays pending: honest state
        if (fn(g_tags[idx], op.new_price, op.encoded)) {
            op.state = UpdateOp::State::kEncoded;
            ++advanced;
        } else {
            op.state = UpdateOp::State::kFailed;
        }
    }
    return advanced;
}

bool parse_pack_line(const std::string &line, char *tag_out,
                     std::size_t tag_out_n, Vendor &v, double &price,
                     char *product_out, std::size_t product_out_n) {
    // Shape: esl|<vendor>|<tag>|<price>|<product>
    if (line.compare(0, 4, "esl|") != 0) return false;
    std::vector<std::string> cols;
    std::size_t pos = 4;
    while (pos <= line.size()) {
        std::size_t bar = line.find('|', pos);
        if (bar == std::string::npos) bar = line.size();
        cols.push_back(line.substr(pos, bar - pos));
        if (bar == line.size()) break;
        pos = bar + 1;
        if (cols.size() > 6) return false;
    }
    if (cols.size() < 3) return false;
    if (cols[0] == "Solum") v = Vendor::kSolum;
    else if (cols[0] == "Hanshow") v = Vendor::kHanshow;
    else if (cols[0] == "Pricer") v = Vendor::kPricer;
    else if (cols[0] == "SES") v = Vendor::kSes;
    else return false;
    if (cols[1].empty() || cols[1].size() >= tag_out_n) return false;
    std::snprintf(tag_out, tag_out_n, "%s", cols[1].c_str());
    char *end = nullptr;
    price = std::strtod(cols[2].c_str(), &end);
    if (end == cols[2].c_str()) return false;
    if (cols.size() > 3 && product_out != nullptr && product_out_n > 0) {
        std::snprintf(product_out, product_out_n, "%.*s",
                      static_cast<int>(product_out_n - 1), cols[3].c_str());
    } else if (product_out != nullptr && product_out_n > 0) {
        product_out[0] = '\0';
    }
    return true;
}

std::string emit_pack_line(const TagRecord &t) {
    char b[128];
    std::snprintf(b, sizeof(b), "esl|%s|%s|%.2f|%s", vendor_name(t.vendor),
                  t.tag_id, t.price, t.product);
    return std::string(b);
}

void summary(char *buf, std::size_t n) {
    std::size_t pend = 0, enc = 0, sent = 0, failed = 0;
    for (const auto &op : g_pending) {
        switch (op.state) {
            case UpdateOp::State::kPendingCodec: ++pend; break;
            case UpdateOp::State::kEncoded: ++enc; break;
            case UpdateOp::State::kSent: ++sent; break;
            case UpdateOp::State::kFailed: ++failed; break;
        }
    }
    std::snprintf(buf, n,
                  "tags %zu | pending-codec %zu, encoded %zu, sent %zu, "
                  "failed %zu",
                  g_tag_n, pend, enc, sent, failed);
}

}  // namespace esl
