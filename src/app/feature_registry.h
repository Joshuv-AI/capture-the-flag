#pragma once

#include <lvgl.h>

#include <cstddef>
#include <cstdint>

#include "core/scan_core.h"  // ScanResult, for FeedSourceDef

// Feature-module registry — the extension point that lets parallel
// feature lanes add tiles, screens, feed sources, polls, and settings
// WITHOUT editing src/app/ui.cpp. Full contract:
// docs/FEATURE-MODULE-INTERFACE.md.
//
// A lane defines ONE FeatureModule record in its own translation unit
// (src/features/<area>/) pointing at its own static tables, and
// registers it with CTF_REGISTER_MODULE. Registration is
// self-registration at static-init time (before setup() runs), so no
// shared file lists the modules: ui.cpp consumes whatever registered.
// The registry is a fixed-capacity pointer table — no allocation, no
// init-order dependency beyond zero-initialized static storage.

// Which home grid a tile belongs to (Joshua's layout rule: Blue on
// top / defensive first lives in the home screen, not here).
enum FeatureGrid : uint8_t {
    FEATURE_GRID_BLUE = 0,
    FEATURE_GRID_RED = 1,
    // Tools grid (Lane 4 integration, Dec 23, 2026): the interface
    // doc reserved this extension to a core commit. Tools is a
    // top-level destination beside Blue/Red (docs/NAVIGATION-MODEL
    // SS6); the shell renders FEATURE_GRID_TOOLS tiles on its Tools
    // grid screen ("tools_grid") next to Lane 4's category screens.
    FEATURE_GRID_TOOLS = 2,
};

// One grid tile. `order` is the tile's slot in the navigation model
// (docs/NAVIGATION-ASSIGNMENTS.md): tiles render sorted by `order`
// ascending, stable within equal values, so grid order never depends
// on link/registration order. Convention: assignment index x 10,
// leaving gaps for later insertions. A null `cb` renders a tile with
// no action — pair it with state "planned" (no invented results). `state`
// follows docs/FEATURE-COMPLETENESS.md ("working" renders green).
struct FeatureTile {
    const char *name;
    const char *state;
    lv_event_cb_t cb;
    bool fpv_only;  // tile exists only on boards with the FPV receiver
    FeatureGrid grid;
    uint16_t order;
};

// One full screen owned by a module. `build` creates the screen and
// stores it in *slot (the module's own lv_obj_t*). ui_init() calls
// every registered build() exactly once, after the core screens.
// `id` is a stable lookup name ("atm", "fpv", ...) for cross-module
// navigation via feature_screen().
struct ScreenDef {
    const char *id;
    lv_obj_t **slot;
    void (*build)();
};

// One periodic UI-core callback (an LVGL timer ui_init creates).
// Polls drain producer queues into widgets — the fpv_watch_poll /
// feed_poll pattern. Polls run on the UI core only; producers that
// block or touch radios belong on their own task (scan_core pattern).
struct PollDef {
    const char *name;  // diagnostics only
    lv_timer_cb_t cb;
    uint32_t period_ms;
};

// One scan-result producer feeding the Live Feed. Same shape as
// scan_core_poll(): non-blocking pop, false when empty. The feed
// drains every registered source each tick, so BLE / sub-GHz
// (adapter) lanes add detections by registering a source — they
// never touch the feed screen code.
struct FeedSourceDef {
    const char *name;  // "wifi", "ble", "subghz", ...
    bool (*poll)(ScanResult &out);
};

// One Settings-screen entry. get/set work in the setting's native
// integer unit (document it in the lane header); persistence is the
// lane's job inside set(). The Settings screen (a later lane)
// enumerates these across all modules.
struct SettingDef {
    const char *key;    // stable id, "<area>.<name>", e.g. "fpv.threshold"
    const char *label;  // shown in the Settings UI
    int32_t (*get)();
    void (*set)(int32_t value);
};

// The module record. Any table may be nullptr with count 0. Fill the
// fields positionally, in the order declared here.
struct FeatureModule {
    const char *id;  // "<area>", matches src/features/<area>/
    const FeatureTile *tiles;
    std::size_t tile_count;
    const ScreenDef *screens;
    std::size_t screen_count;
    const PollDef *polls;
    std::size_t poll_count;
    const FeedSourceDef *feed_sources;
    std::size_t feed_source_count;
    const SettingDef *settings;
    std::size_t setting_count;
};

#define CTF_ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))

// Registration. Returns false only when the registry is full
// (kFeatureModuleCapacity in feature_registry.cpp — bump it there).
bool feature_register(const FeatureModule *module);

// Self-registration helper: place at file scope in the lane's .cpp,
// next to its FeatureModule definition.
//   static const FeatureModule kMyModule = {...};
//   CTF_REGISTER_MODULE(kMyModule)
#define CTF_REGISTER_MODULE(module)                                \
    static const bool module##_ctf_registered [[maybe_unused]] =   \
        feature_register(&(module))

// Read side, used by ui.cpp (and later by the Settings screen).
// Registration order is link order — consumers that care about
// order (tiles) sort by their own key, never by this index.
std::size_t feature_module_count();
const FeatureModule *feature_module_at(std::size_t i);

// Screen lookup by ScreenDef::id across all registered modules.
// Returns nullptr when no module registered that id (or its build()
// has not run yet — ui_init builds all screens before loading any).
lv_obj_t *feature_screen(const char *id);
