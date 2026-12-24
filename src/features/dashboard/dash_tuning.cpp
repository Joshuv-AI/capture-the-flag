#include "features/dashboard/dash_tuning.h"

#include <algorithm>
#include <cctype>
#include <cstring>

#include "features/dashboard/dash_export.h"   // sha256_hex
#include "features/tools/tools_scripts.h"     // M246 seam: script_run

namespace ctf {
namespace dash {

// ---- the catalog (firmware declarations) ----------------------------------
// Recommended values are the shipped defaults. Profiles name a value
// for EVERY knob below — a profile switch is a full tune-set apply.

static const KnobDecl kKnobs[] = {
    {"sentry", "alert_threshold", KnobType::kInt, 0, 100, 70,
     "Sentry alert threshold (score at or above this raises an alert)",
     ""},  // DC-3: label stats over all Sentry classes beside this knob
    {"sentry", "popup_hold_s", KnobType::kInt, 4, 30, 12,
     "Seconds a Sentry alert pop-up stays on screen"},
    {"wardrive", "hop_interval_ms", KnobType::kInt, 50, 2000, 250,
     "Milliseconds between channel hops while wardriving"},
    {"ble", "scan_window_ms", KnobType::kInt, 100, 10000, 1000,
     "BLE scan window per cycle, milliseconds"},
    {"wifi", "probe_interval_s", KnobType::kInt, 5, 300, 30,
     "Seconds between Wi-Fi probe sweeps"},
    {"dashboard", "live_tail_max", KnobType::kInt, 10, 500, 100,
     "Most records the dashboard live view returns per poll"},
};

const KnobDecl *knob_decls(std::size_t &count) {
    count = sizeof(kKnobs) / sizeof(kKnobs[0]);
    return kKnobs;
}

const KnobDecl *find_knob(const std::string &feature, const std::string &name) {
    std::size_t n;
    const KnobDecl *d = knob_decls(n);
    for (std::size_t i = 0; i < n; ++i)
        if (feature == d[i].feature && name == d[i].name) return &d[i];
    return nullptr;
}

static const ProfileEntry kStandard[] = {
    {"sentry", "alert_threshold", 70}, {"sentry", "popup_hold_s", 12},
    {"wardrive", "hop_interval_ms", 250}, {"ble", "scan_window_ms", 1000},
    {"wifi", "probe_interval_s", 30}, {"dashboard", "live_tail_max", 100},
};
static const ProfileEntry kQuietWatch[] = {
    {"sentry", "alert_threshold", 85}, {"sentry", "popup_hold_s", 8},
    {"wardrive", "hop_interval_ms", 500}, {"ble", "scan_window_ms", 2000},
    {"wifi", "probe_interval_s", 60}, {"dashboard", "live_tail_max", 50},
};
static const ProfileEntry kActiveSweep[] = {
    {"sentry", "alert_threshold", 50}, {"sentry", "popup_hold_s", 16},
    {"wardrive", "hop_interval_ms", 100}, {"ble", "scan_window_ms", 500},
    {"wifi", "probe_interval_s", 10}, {"dashboard", "live_tail_max", 200},
};

static const ProfileDecl kProfiles[] = {
    {"Standard", "The shipped defaults, everywhere.", kStandard,
     sizeof(kStandard) / sizeof(kStandard[0])},
    {"Quiet watch", "Fewer, surer alerts; slower sweeps; smaller live tail.",
     kQuietWatch, sizeof(kQuietWatch) / sizeof(kQuietWatch[0])},
    {"Active sweep", "Lower alert threshold; fast hops and probes; big live tail.",
     kActiveSweep, sizeof(kActiveSweep) / sizeof(kActiveSweep[0])},
};

const ProfileDecl *profile_decls(std::size_t &count) {
    count = sizeof(kProfiles) / sizeof(kProfiles[0]);
    return kProfiles;
}

const ProfileDecl *find_profile(const std::string &name) {
    std::size_t n;
    const ProfileDecl *p = profile_decls(n);
    for (std::size_t i = 0; i < n; ++i)
        if (name == p[i].name) return &p[i];
    return nullptr;
}

// ---- upload capability catalog ----------------------------------------------
// Formats grounded in docs/TUNING-FORMATS-MAP.md (survey of the pooled
// Flipper firmware file-format docs, Marauder and Bruce ecosystems).

static const AssetFormat kSubGhzFormats[] = {
    {".sub", AssetAction::kLoadData, 256 * 1024,
     "Flipper Sub-GHz file: parsed by the Sub-GHz stack, ready to replay"},
};
static const AssetFormat kInfraredFormats[] = {
    {".ir", AssetAction::kLoadData, 256 * 1024,
     "Flipper infrared library file: signals load into the IR database"},
};
static const AssetFormat kNfcFormats[] = {
    {".nfc", AssetAction::kLoadData, 64 * 1024,
     "Flipper NFC file: parsed and shown; emulation is not honored yet"},
};
static const AssetFormat kLfRfidFormats[] = {
    {".rfid", AssetAction::kLoadData, 16 * 1024,
     "Flipper LF RFID key file: parsed by the LF stack"},
};
static const AssetFormat kIButtonFormats[] = {
    {".ibtn", AssetAction::kLoadData, 16 * 1024,
     "Flipper iButton key file: parsed by the 1-Wire stack"},
};
static const AssetFormat kBadUsbFormats[] = {
    {".txt", AssetAction::kDeploy, 64 * 1024,
     "DuckyScript payload text (Flipper BadUSB format): deploys over USB HID"},
};
static const AssetFormat kScriptsFormats[] = {
    {".js", AssetAction::kRun, 128 * 1024,
     "JavaScript for the M246 engine, scoped to this feature's own actions"},
};
static const AssetFormat kWifiFormats[] = {
    {".txt", AssetAction::kLoadData, 256 * 1024,
     "Plain-text list, one entry per line (SSIDs / wordlist): loaded as data"},
};

static const FeatureAssets kFeatureAssets[] = {
    {"subghz", true, kSubGhzFormats, 1, nullptr},
    {"infrared", true, kInfraredFormats, 1, nullptr},
    {"nfc", true, kNfcFormats, 1, nullptr},
    {"lfrfid", true, kLfRfidFormats, 1, nullptr},
    {"ibutton", true, kIButtonFormats, 1, nullptr},
    {"badusb", true, kBadUsbFormats, 1, nullptr},
    {"scripts", true, kScriptsFormats, 1, nullptr},
    {"wifi", true, kWifiFormats, 1, nullptr},
    {"sentry", false, nullptr, 0,
     "Sentry takes definition packs through the pack flow, not user files"},
    {"wardrive", false, nullptr, 0,
     "Wardrive writes logs; it does not take user files"},
};

const FeatureAssets *feature_assets(std::size_t &count) {
    count = sizeof(kFeatureAssets) / sizeof(kFeatureAssets[0]);
    return kFeatureAssets;
}

const FeatureAssets *find_feature_assets(const std::string &feature) {
    std::size_t n;
    const FeatureAssets *f = feature_assets(n);
    for (std::size_t i = 0; i < n; ++i)
        if (feature == f[i].feature) return &f[i];
    return nullptr;
}

const AssetFormat *find_asset_format(const FeatureAssets &fa,
                                     const std::string &ext) {
    for (std::size_t i = 0; i < fa.count; ++i)
        if (ext == fa.formats[i].ext) return &fa.formats[i];
    return nullptr;
}

const char *asset_action_name(AssetAction a) {
    switch (a) {
        case AssetAction::kRun: return "run";
        case AssetAction::kDeploy: return "deploy";
        default: return "load as data";
    }
}

// ---- knob store ---------------------------------------------------------------

bool MemoryKnobStore::write_knob(const std::string &feature,
                                 const std::string &name, int32_t value) {
    const std::string key = feature + "/" + name;
    for (auto &kv : values_)
        if (kv.first == key) {
            kv.second = value;
            return true;
        }
    values_.push_back({key, value});
    return true;
}

bool MemoryKnobStore::read_knob(const std::string &feature,
                                const std::string &name, int32_t &out) const {
    const std::string key = feature + "/" + name;
    for (const auto &kv : values_)
        if (kv.first == key) {
            out = kv.second;
            return true;
        }
    return false;
}

static MemoryKnobStore g_memory_store;
static KnobStore *g_store = &g_memory_store;
KnobStore &tuning_store() { return *g_store; }
void tuning_set_store(KnobStore *store) { g_store = store ? store : &g_memory_store; }

static std::string g_active_profile;
const std::string &tuning_active_profile() { return g_active_profile; }

// ---- verified write paths -------------------------------------------------------

SetResult tuning_set_knob(KnobStore &store, const std::string &feature,
                          const std::string &name, int32_t value) {
    SetResult r;
    const KnobDecl *d = find_knob(feature, name);
    if (!d) {
        r.message = "No such knob is declared for that feature.";
        return r;
    }
    if (value < d->min_v || value > d->max_v) {
        r.message = "Value is outside the knob's declared range.";
        return r;
    }
    if (!store.write_knob(feature, name, value)) {
        r.message = "The device refused the write.";
        return r;
    }
    int32_t back = 0;
    if (!store.read_knob(feature, name, back)) {
        r.message = "Written, but the device could not be read back to verify.";
        return r;
    }
    r.readback = back;
    r.verified = (back == value);
    r.ok = r.verified;
    r.message = r.verified
                    ? "Applied and verified on the device."
                    : "Read-back does not match: the device holds a different "
                      "value than the one sent.";
    return r;
}

bool tuning_current(KnobStore &store, const KnobDecl &decl, int32_t &out,
                    bool &was_set) {
    int32_t v = 0;
    if (store.read_knob(decl.feature, decl.name, v)) {
        out = v;
        was_set = true;
        return true;
    }
    out = decl.recommended;
    was_set = false;
    return true;
}

ProfileReport tuning_apply_profile(KnobStore &store, const std::string &name) {
    ProfileReport rep;
    const ProfileDecl *p = find_profile(name);
    if (!p) {
        rep.failures.push_back(name + ": no such profile");
        return rep;
    }
    rep.total = p->count;
    for (std::size_t i = 0; i < p->count; ++i) {
        SetResult s = tuning_set_knob(store, p->entries[i].feature,
                                      p->entries[i].name, p->entries[i].value);
        if (s.ok) {
            ++rep.verified;
        } else {
            rep.failures.push_back(std::string(p->entries[i].feature) + "/" +
                                   p->entries[i].name + ": " + s.message);
        }
    }
    rep.ok = (rep.verified == rep.total);
    if (rep.ok) {
        g_active_profile = p->name;
        rep.active_profile = p->name;
    } else {
        rep.active_profile = g_active_profile;  // unchanged on partial apply
    }
    return rep;
}

ProfileReport tuning_revert_feature(KnobStore &store,
                                    const std::string &feature) {
    ProfileReport rep;
    std::size_t n;
    const KnobDecl *decls = knob_decls(n);
    for (std::size_t i = 0; i < n; ++i) {
        if (feature != decls[i].feature) continue;
        ++rep.total;
        SetResult s = tuning_set_knob(store, decls[i].feature, decls[i].name,
                                      decls[i].recommended);
        if (s.ok) {
            ++rep.verified;
        } else {
            rep.failures.push_back(std::string(decls[i].feature) + "/" +
                                   decls[i].name + ": " + s.message);
        }
    }
    if (rep.total == 0) rep.failures.push_back(feature + ": no knobs declared");
    rep.ok = (rep.total > 0 && rep.verified == rep.total);
    rep.active_profile = g_active_profile;
    return rep;
}

// ---- upload validation ----------------------------------------------------------

static std::string ext_of(const std::string &name) {
    std::size_t dot = name.rfind('.');
    if (dot == std::string::npos) return "";
    std::string ext = name.substr(dot);
    for (char &c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return ext;
}

static bool looks_like_text(const std::vector<uint8_t> &bytes) {
    for (uint8_t b : bytes)
        if (b == 0) return false;
    return true;
}

// Flipper File Format (the pooled flipperzero-firmware file-format
// docs): every native file opens with header lines, one of which is
// "Filetype: ...". That line is the format check we can make with
// code-level confidence for .sub/.ir/.nfc/.rfid/.ibtn.
static bool has_flipper_filetype(const std::vector<uint8_t> &bytes) {
    const std::size_t kHead = 512;
    std::string head(reinterpret_cast<const char *>(bytes.data()),
                     std::min(bytes.size(), kHead));
    return head.find("Filetype:") != std::string::npos;
}

// Default JS check: delimiter balance outside strings and comments.
// Structural only — the M246 engine's own parser is the authority at
// run time; device glue can swap this for the engine's parse.
static bool default_js_check(const std::string &src, std::string &why) {
    int depth_paren = 0, depth_brace = 0, depth_brack = 0;
    bool in_str = false, in_line = false, in_block = false;
    char quote = 0;
    for (std::size_t i = 0; i < src.size(); ++i) {
        char c = src[i];
        char next = i + 1 < src.size() ? src[i + 1] : '\0';
        if (in_line) {
            if (c == '\n') in_line = false;
            continue;
        }
        if (in_block) {
            if (c == '*' && next == '/') {
                in_block = false;
                ++i;
            }
            continue;
        }
        if (in_str) {
            if (c == '\\') {
                ++i;
                continue;
            }
            if (c == quote) in_str = false;
            continue;
        }
        if (c == '/' && next == '/') { in_line = true; ++i; continue; }
        if (c == '/' && next == '*') { in_block = true; ++i; continue; }
        if (c == '"' || c == '\'' || c == '`') { in_str = true; quote = c; continue; }
        if (c == '(') ++depth_paren;
        if (c == ')') --depth_paren;
        if (c == '{') ++depth_brace;
        if (c == '}') --depth_brace;
        if (c == '[') ++depth_brack;
        if (c == ']') --depth_brack;
        if (depth_paren < 0 || depth_brace < 0 || depth_brack < 0) {
            why = "unbalanced delimiters";
            return false;
        }
    }
    if (in_str) { why = "unterminated string"; return false; }
    if (in_block) { why = "unterminated comment"; return false; }
    if (depth_paren || depth_brace || depth_brack) {
        why = "unbalanced delimiters";
        return false;
    }
    return true;
}

static JsSyntaxCheck g_js_check = &default_js_check;
void tuning_set_js_syntax_check(JsSyntaxCheck fn) {
    g_js_check = fn ? fn : &default_js_check;
}

// ---- asset store ------------------------------------------------------------------

std::string AssetStore::path_for(const std::string &feature,
                                 const std::string &name) const {
    return "/assets/" + feature + "/" + name;
}

StoredAsset *AssetStore::find(const std::string &feature, const std::string &name) {
    for (StoredAsset &a : registry_)
        if (a.feature == feature && a.name == name) return &a;
    return nullptr;
}

const StoredAsset *AssetStore::find(const std::string &feature,
                                    const std::string &name) const {
    for (const StoredAsset &a : registry_)
        if (a.feature == feature && a.name == name) return &a;
    return nullptr;
}

UploadResult AssetStore::upload(const std::string &feature,
                                const std::string &name,
                                const std::vector<uint8_t> &bytes) {
    UploadResult r;
    const FeatureAssets *fa = find_feature_assets(feature);
    if (!fa) {
        r.message = "No such feature.";
        return r;
    }
    if (!fa->accepts) {
        r.message = std::string("That feature does not accept uploads: ") +
                    (fa->no_accept_reason ? fa->no_accept_reason : "");
        return r;
    }
    if (name.empty() || name.find('/') != std::string::npos ||
        name.find('\\') != std::string::npos || name.find("..") != std::string::npos) {
        r.message = "The file name is not usable.";
        return r;
    }
    if (bytes.empty()) {
        r.message = "The file is empty.";
        return r;
    }
    const std::string ext = ext_of(name);
    const AssetFormat *fmt = find_asset_format(*fa, ext);
    if (!fmt) {
        r.message = "That file type is not one this feature accepts.";
        return r;
    }
    if (bytes.size() > fmt->max_bytes) {
        r.message = "The file is over this format's size cap.";
        return r;
    }
    // Content validation per format family — a bad file is rejected
    // here, before anything is written.
    if (ext == ".js") {
        if (!looks_like_text(bytes)) {
            r.message = "The script is not text.";
            return r;
        }
        std::string src(bytes.begin(), bytes.end());
        std::string why;
        if (!g_js_check(src, why)) {
            r.message = "The script did not pass the syntax check: " + why + ".";
            return r;
        }
    } else if (ext == ".txt") {
        if (!looks_like_text(bytes)) {
            r.message = "The file is not plain text.";
            return r;
        }
    } else {
        if (!has_flipper_filetype(bytes)) {
            r.message = "Not a Flipper-format file: the Filetype header is missing.";
            return r;
        }
    }
    // Verified write: bytes land only if they read back identical.
    const std::string path = path_for(feature, name);
    StorageProblem prob = verified_write(st_, path, bytes.data(), bytes.size());
    if (prob != StorageProblem::kNone) {
        st_.remove_file(path);  // never leave a half-loaded file listed or stored
        r.message = std::string("Storing the file failed: ") +
                    storage_problem_text(prob) + ".";
        return r;
    }
    StoredAsset a;
    a.feature = feature;
    a.name = name;
    a.ext = ext;
    a.action = fmt->action;
    a.size = static_cast<uint32_t>(bytes.size());
    sha256_hex(bytes.data(), bytes.size(), a.sha256);
    StoredAsset *existing = find(feature, name);
    if (existing) {
        a.last_run = existing->last_run;
        *existing = a;
    } else {
        registry_.push_back(a);
    }
    r.ok = true;
    r.asset = a;
    r.message = "Stored and verified on the device.";
    return r;
}

bool AssetStore::list(const std::string &feature,
                      std::vector<StoredAsset> &out) const {
    out.clear();
    for (const StoredAsset &a : registry_)
        if (a.feature == feature) out.push_back(a);
    return true;
}

bool AssetStore::run(const std::string &feature, const std::string &name,
                     std::string &status_out) {
    StoredAsset *a = find(feature, name);
    if (!a) {
        status_out = "No stored file with that name for that feature.";
        return false;
    }
    if (a->action == AssetAction::kLoadData) {
        status_out = "This file is data for its feature, not something to run; "
                     "it is loaded and in place.";
        a->last_run = status_out;
        return true;
    }
    if (a->action == AssetAction::kDeploy) {
        status_out = "Deploy is a device action: the payload runs when its "
                     "feature deploys it over USB. It is stored and ready.";
        a->last_run = status_out;
        return true;
    }
    // kRun: the M246 engine seam, scoped to this feature's surface.
    std::string output;
    ScriptRunStatus st = script_run(st_, path_for(feature, name), output);
    switch (st) {
        case ScriptRunStatus::kOk:
            status_out = "Ran." + (output.empty() ? std::string() : " Output: " + output);
            break;
        case ScriptRunStatus::kRuntimeNotInstalled:
            status_out = "The script engine is not installed on this device yet, "
                         "so the script was not run.";
            break;
        case ScriptRunStatus::kNotFound:
            status_out = "The stored script could not be found on the device.";
            break;
        default:
            status_out = "The script engine reported an error.";
            break;
    }
    a->last_run = status_out;
    return st == ScriptRunStatus::kOk;
}

bool AssetStore::remove(const std::string &feature, const std::string &name) {
    StoredAsset *a = find(feature, name);
    if (!a) return false;
    st_.remove_file(path_for(feature, name));
    registry_.erase(std::remove_if(registry_.begin(), registry_.end(),
                                   [&](const StoredAsset &x) {
                                       return x.feature == feature && x.name == name;
                                   }),
                    registry_.end());
    return true;
}

bool AssetStore::export_bytes(const std::string &feature, const std::string &name,
                              std::vector<uint8_t> &out) const {
    if (!find(feature, name)) return false;
    return st_.read_file(path_for(feature, name), out);
}

static AssetStore *g_assets_ptr = nullptr;
AssetStore &tuning_assets() {
    if (!g_assets_ptr) {
        static AssetStore g_assets{tools_storage()};
        g_assets_ptr = &g_assets;
    }
    return *g_assets_ptr;
}
void tuning_set_assets(AssetStore *store) {
    g_assets_ptr = store;  // nullptr restores the lazy default
}

} // namespace dash
} // namespace ctf
