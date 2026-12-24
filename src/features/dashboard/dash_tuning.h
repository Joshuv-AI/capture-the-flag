#pragma once

// Dashboard tuning: knobs, profiles, and per-feature file uploads.
// Approved in full by Joshua, Dec 24, 2026 (4:46 AM ET), including the
// acceptance gate (4:41 AM): a tuning surface that only changes
// dashboard state is NOT landed. Every write in this module follows
// the same rule — write to the device-side store, then READ BACK from
// the store and compare; the dashboard may only show a value as
// applied when the read-back matches. A store whose write silently
// does something else produces a failed verification, stated plainly.
//
// Layers:
//   * Declarations (this file): the firmware-side catalog — knobs per
//     feature (name, type, range, recommended default), profiles
//     (each profile is a FULL tune set: it names a value for every
//     declared knob), and per-feature upload capability (accepted
//     formats, action, size cap — see docs/TUNING-FORMATS-MAP.md).
//   * KnobStore: the device seam. Device glue binds it to the real
//     settings backend; the default is an in-memory store. Read-back
//     always goes through the store, never through the request echo.
//   * Uploads ride ctf::Storage + verified_write (Lane 4 storage:
//     write, re-read, SHA-256 compare) and run through the M246 script
//     engine seam (tools_scripts.h). A failed verification stores
//     nothing and lists nothing — never half-loaded.
//
// NOT M629: user-supplied scripts on the existing M246 interpreter
// seam are a user-content feature. M629 (payload scripting) was CUT
// under the Confidence Rule and stays cut; nothing here revives it.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "features/tools/tools_storage.h"

namespace ctf {
namespace dash {

// ---- knob declarations -------------------------------------------------

enum class KnobType : uint8_t { kInt = 0, kBool };

struct KnobDecl {
    const char *feature;
    const char *name;
    KnobType type;
    int32_t min_v;
    int32_t max_v;
    int32_t recommended;  // the shipped default; Revert restores this
    const char *label;    // specific plain-words label for the panel
    // DC-3 (G4): label-stats scope for this knob. nullptr = no stats
    // line; "" = stats over all Sentry detection classes; any other
    // value = stats for that one detection class only. Display-only:
    // stats never change a knob value.
    const char *label_class = nullptr;
};

const KnobDecl *knob_decls(std::size_t &count);
const KnobDecl *find_knob(const std::string &feature, const std::string &name);

// ---- profiles ------------------------------------------------------------
// A profile is a full tune set: one value for EVERY declared knob, so
// switching profiles changes everything on the device, deterministically.

struct ProfileEntry {
    const char *feature;
    const char *name;
    int32_t value;
};

struct ProfileDecl {
    const char *name;
    const char *blurb;
    const ProfileEntry *entries;
    std::size_t count;
};

const ProfileDecl *profile_decls(std::size_t &count);
const ProfileDecl *find_profile(const std::string &name);

// ---- knob store seam -----------------------------------------------------

class KnobStore {
public:
    virtual ~KnobStore() = default;
    virtual bool write_knob(const std::string &feature, const std::string &name,
                            int32_t value) = 0;
    virtual bool read_knob(const std::string &feature, const std::string &name,
                           int32_t &out) const = 0;
};

class MemoryKnobStore : public KnobStore {
public:
    bool write_knob(const std::string &feature, const std::string &name,
                    int32_t value) override;
    bool read_knob(const std::string &feature, const std::string &name,
                   int32_t &out) const override;

private:
    std::vector<std::pair<std::string, int32_t>> values_;  // "feature/name"
};

KnobStore &tuning_store();
void tuning_set_store(KnobStore *store);  // device glue / tests

// ---- verified write paths --------------------------------------------------

struct SetResult {
    bool ok = false;        // write accepted AND read-back matched
    bool verified = false;  // read-back performed and equal
    int32_t readback = 0;
    std::string message;
};

// One knob: validate against the declaration (exists, in range), write,
// read back, compare. Anything else is a failure with a plain reason.
SetResult tuning_set_knob(KnobStore &store, const std::string &feature,
                          const std::string &name, int32_t value);

// Current value read FROM the store (recommended default when unset).
bool tuning_current(KnobStore &store, const KnobDecl &decl, int32_t &out,
                    bool &was_set);

struct ProfileReport {
    bool ok = false;  // true only when every knob verified
    std::size_t verified = 0;
    std::size_t total = 0;
    std::vector<std::string> failures;  // "feature/name: reason"
    std::string active_profile;         // set only on full success
};

// Apply a full profile: write every entry, then read back EVERY entry.
// The profile becomes the active profile only if all verify; a partial
// apply is reported per-knob and the active profile does not change.
ProfileReport tuning_apply_profile(KnobStore &store, const std::string &name);

// Revert one feature to the recommended settings: writes the ACTIVE
// profile's value for each of that feature's knobs where the profile
// names one, else the declaration recommended value — verified by
// read-back like every tuning write. Other features are untouched.
ProfileReport tuning_revert_feature(KnobStore &store, const std::string &feature);

// The active profile name ("" until a profile fully verifies).
const std::string &tuning_active_profile();

// ---- per-feature upload capability -----------------------------------------
// Grounded in the pooled community ecosystems — see
// docs/TUNING-FORMATS-MAP.md for the survey and the per-format notes,
// including what is deliberately NOT honored yet.

enum class AssetAction : uint8_t { kRun = 0, kLoadData, kDeploy };
const char *asset_action_name(AssetAction a);

struct AssetFormat {
    const char *ext;  // lowercase, with dot, e.g. ".sub"
    AssetAction action;
    uint32_t max_bytes;
    const char *note;  // what the device does with this format
};

struct FeatureAssets {
    const char *feature;
    bool accepts;              // false = no drop zone, ever
    const AssetFormat *formats;
    std::size_t count;
    const char *no_accept_reason;  // plain reason when accepts == false
};

const FeatureAssets *feature_assets(std::size_t &count);
const FeatureAssets *find_feature_assets(const std::string &feature);
const AssetFormat *find_asset_format(const FeatureAssets &fa,
                                     const std::string &ext);

// ---- upload pipeline ---------------------------------------------------------

struct StoredAsset {
    std::string feature;
    std::string name;  // basename as uploaded
    std::string ext;
    AssetAction action = AssetAction::kLoadData;
    uint32_t size = 0;
    char sha256[65] = "";
    std::string last_run;  // honest run state; "" = never run
};

struct UploadResult {
    bool ok = false;
    std::string message;
    StoredAsset asset;
};

// JS syntax check seam: the default is a structural check (delimiter
// balance outside strings/comments). When the M246 engine is vendored
// its real parser can replace this via tuning_set_js_syntax_check().
using JsSyntaxCheck = bool (*)(const std::string &source, std::string &why);
void tuning_set_js_syntax_check(JsSyntaxCheck fn);

// The asset store: registry + ctf::Storage backend (tools_storage() by
// default — SD on device, in-memory on host, same verified-write path).
class AssetStore {
public:
    explicit AssetStore(Storage &st) : st_(st) {}
    // drop -> validate -> verified-write -> listed. Any failure stores
    // and lists nothing.
    UploadResult upload(const std::string &feature, const std::string &name,
                        const std::vector<uint8_t> &bytes);
    bool list(const std::string &feature, std::vector<StoredAsset> &out) const;
    // Run: only kRun assets (.js) execute, through the M246 seam, and
    // the engine's own status is reported verbatim (including
    // "runtime not installed"). Other actions report what deploy/load
    // means for them instead of pretending to run.
    bool run(const std::string &feature, const std::string &name,
             std::string &status_out);
    bool remove(const std::string &feature, const std::string &name);
    bool export_bytes(const std::string &feature, const std::string &name,
                      std::vector<uint8_t> &out) const;
    std::string path_for(const std::string &feature, const std::string &name) const;

private:
    Storage &st_;
    std::vector<StoredAsset> registry_;
    StoredAsset *find(const std::string &feature, const std::string &name);
    const StoredAsset *find(const std::string &feature,
                            const std::string &name) const;
};

AssetStore &tuning_assets();
void tuning_set_assets(AssetStore *store);  // device glue / tests

} // namespace dash
} // namespace ctf
