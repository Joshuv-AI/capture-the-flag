#pragma once
#include <cstddef>
#include <cstdint>
// Home navigation — pure logic (no LVGL). Implements the Home category
// from docs/NAVIGATION-MODEL.md "Dec 24, 2026 — HOME category" as
// restructured on lane/nav-home-category @ 120624b (spec referenced
// from that branch; this base @ 967ff5e predates its doc merge):
// Blue -> Home = detection/posture, Red -> Home = own-device control.
// 8 thing tiles per side, in model order. Tiles are destinations/views
// over SHARED census/control engines — no per-tile scanner exists here.
// Re-homed rows (exactly once each):
//   Blue: M54/M55/M56 -> Locks & Doors, M675 -> Lights,
//         M674 -> Registers, M679 -> Fridge (commercial section)
//   Red:  M676 -> Fridge (residential), M678 -> Fridge (flow-step of
//         M676, commercial section), M677 -> Lights
// Cameras is a home-context VIEW over the shared camera engine, not a
// second home for M31/M25 (they keep their locked category homes).
enum HomeSide : uint8_t { HOME_BLUE = 0, HOME_RED = 1 };
enum HomeKind : uint8_t { HOME_TILE = 0, HOME_FLOWSTEP = 1, HOME_VIEW = 2 };
struct HomeThing {
    const char *id;        // "fridge", "locks_doors", ...
    const char *name;      // "Fridge", "Locks & Doors", ...
    HomeSide side;
    const char *screen_id; // registry screen id of the thing screen
    int taps;              // mode-pick home -> team -> Home -> thing = 3
};
struct HomeRow {
    const char *id;             // "M54"
    const char *name;           // our name
    const char *aliases;        // upstream names, ';'-separated
    const char *thing_id;
    HomeSide side;
    HomeKind kind;
    const char *parent_id;      // flow-step parent row id, else nullptr
    const char *section;        // "residential" | "commercial" | "building" | "home"
    const char *engine_screen;  // existing shared-engine screen id, else nullptr (rewire point)
    const char *state;          // "working" (engine exists) | "pending" (sibling lane)
};
std::size_t home_thing_count(HomeSide side);
const HomeThing *home_thing_at(HomeSide side, std::size_t i);
const HomeThing *home_thing_find(HomeSide side, const char *thing_id);
std::size_t home_row_count();
const HomeRow *home_row_at(std::size_t i);
const HomeRow *home_row_find(const char *row_id);
std::size_t home_rows_for_thing(HomeSide side, const char *thing_id, const HomeRow **out, std::size_t cap);
// Search (model §8.2): case-insensitive substring over row name,
// upstream aliases, row id, and thing name. Returns match count;
// fills up to cap row pointers. This is the same index the shell
// search screen carries for Home rows (shell_screens kSearchIndex).
std::size_t home_search(const char *query, const HomeRow **out, std::size_t cap);
bool home_search_hits(const char *query, const char *row_id);
// Honest thing-screen body: sections in model order (detection up
// top, control below on Red; home section before commercial/building),
// rows named, pending rows stated as pending — never fake content.
void home_thing_summary(HomeSide side, const char *thing_id, char *buf, std::size_t n);
constexpr std::size_t kHomeThingsPerSide = 8;
constexpr std::size_t kHomeTileCapPerSide = 8;  // model §9: <=12 visible, <=24 direct tiles; Home uses 8
