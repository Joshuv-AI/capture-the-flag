#include "feature_registry.h"

#include <cstring>

// Fixed-capacity module table. Registration happens from static
// initializers across translation units; the table and count are
// plain static storage, so they are zero-initialized before any
// constructor runs and feature_register() has no init-order hazard.
// Capacity is generous for the 381-feature union: modules are per
// AREA (one per src/features/<area>/), not per feature.
namespace {
constexpr std::size_t kFeatureModuleCapacity = 48;
const FeatureModule *g_modules[kFeatureModuleCapacity];
std::size_t g_module_count = 0;
}  // namespace

bool feature_register(const FeatureModule *module) {
    if (module == nullptr || g_module_count >= kFeatureModuleCapacity) {
        return false;
    }
    g_modules[g_module_count++] = module;
    return true;
}

std::size_t feature_module_count() { return g_module_count; }

const FeatureModule *feature_module_at(std::size_t i) {
    return i < g_module_count ? g_modules[i] : nullptr;
}

lv_obj_t *feature_screen(const char *id) {
    if (id == nullptr) return nullptr;
    for (std::size_t m = 0; m < g_module_count; ++m) {
        const FeatureModule &mod = *g_modules[m];
        for (std::size_t s = 0; s < mod.screen_count; ++s) {
            const ScreenDef &scr = mod.screens[s];
            if (scr.slot != nullptr && std::strcmp(scr.id, id) == 0) {
                // LAZY BUILD (boot-QA Dec 24): screens with a build fn
                // and an empty slot construct on FIRST ACCESS instead
                // of all-at-once in ui_init - the eager prebuild
                // exhausted internal heap (146K boot pool, 49-tile
                // unions) and froze at device_detail.
                if (scr.build != nullptr && *scr.slot == nullptr) {
                    scr.build();
                }
                return *scr.slot;
            }
        }
    }
    return nullptr;
}
