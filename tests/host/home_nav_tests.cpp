// Host tests for Home navigation (lane/home-nav-code). Pure logic:
// registry walk, exactly-once re-homes, search by name + upstream
// name, tile caps, <=3 taps, sections / honest pending states.
#include <cstdio>
#include <cstring>
#include "features/home/home_nav.h"
static int g_checks = 0, g_fails = 0;
#define CHECK(c, n) do { ++g_checks; if (!(c)) { ++g_fails; std::printf("FAIL %s\n", n); } } while (0)
static bool has(const char *hay, const char *needle) { return hay && std::strstr(hay, needle); }
int main() {
    // Tile counts vs cap, order, taps
    const char *want[8] = {"Fridge","Thermostat","Lights","Garage","Locks & Doors","Cameras","Remotes","Registers"};
    for (int s = 0; s < 2; ++s) {
        HomeSide side = s ? HOME_RED : HOME_BLUE;
        CHECK(home_thing_count(side) == 8, "8 thing tiles per side");
        CHECK(home_thing_count(side) <= kHomeTileCapPerSide, "tile cap respected");
        for (std::size_t i = 0; i < 8; ++i) {
            const HomeThing *t = home_thing_at(side, i);
            CHECK(t && std::strcmp(t->name, want[i]) == 0, "thing order/name");
            CHECK(t && t->taps <= 3 && t->taps == 3, "thing reachable in <=3 taps");
            CHECK(t && t->screen_id && std::strstr(t->screen_id, "home_") == t->screen_id, "thing screen id");
        }
    }
    // Every re-homed row present exactly once, in its Home location
    struct Exp { const char *id, *thing; HomeSide side; HomeKind kind; const char *parent, *section; };
    const Exp exp[] = {
        {"M54","locks_doors",HOME_BLUE,HOME_TILE,nullptr,"home"},
        {"M55","locks_doors",HOME_BLUE,HOME_FLOWSTEP,"M54","home"},
        {"M56","locks_doors",HOME_BLUE,HOME_FLOWSTEP,"M54","home"},
        {"M675","lights",HOME_BLUE,HOME_TILE,nullptr,"home"},
        {"M674","registers",HOME_BLUE,HOME_TILE,nullptr,"commercial"},
        {"M679","fridge",HOME_BLUE,HOME_TILE,nullptr,"commercial"},
        {"M676","fridge",HOME_RED,HOME_TILE,nullptr,"residential"},
        {"M678","fridge",HOME_RED,HOME_FLOWSTEP,"M676","commercial"},
        {"M677","lights",HOME_RED,HOME_TILE,nullptr,"home"},
        {"M680","thermostat",HOME_BLUE,HOME_TILE,nullptr,"home"},
        {"M681","thermostat",HOME_RED,HOME_TILE,nullptr,"home"},
        {"M682","garage",HOME_RED,HOME_TILE,nullptr,"home"},
    };
    CHECK(home_row_count() == 12, "12 re-homed rows (9 + M680/M681/M682 added by FINAL CONSOLIDATION)");
    for (auto &e : exp) {
        int seen = 0; const HomeRow *found = nullptr;
        for (std::size_t i = 0; i < home_row_count(); ++i) { auto *r = home_row_at(i); if (std::strcmp(r->id, e.id)==0){++seen;found=r;} }
        CHECK(seen == 1, "row exactly once");
        CHECK(found && std::strcmp(found->thing_id, e.thing)==0 && found->side==e.side && found->kind==e.kind, "row home location");
        CHECK(found && ((e.parent==nullptr && found->parent_id==nullptr) || (e.parent && found->parent_id && std::strcmp(found->parent_id,e.parent)==0)), "row parent");
        CHECK(found && std::strcmp(found->section, e.section)==0, "row section");
    }
    // Cross-side pairs stay on their own sides
    CHECK(home_row_find("M675")->side == HOME_BLUE && home_row_find("M677")->side == HOME_RED, "M675 Blue / M677 Red split");
    CHECK(home_row_find("M54")->engine_screen && std::strcmp(home_row_find("M54")->engine_screen,"door_census")==0, "M54 wired to door engine");
    // Search by name AND upstream name (and id / thing)
    CHECK(home_search_hits("Door Census","M54"), "search name M54");
    CHECK(home_search_hits("Door Posture","M55"), "search name M55");
    CHECK(home_search_hits("Threshold Lab","M56"), "search name M56");
    CHECK(home_search_hits("Lighting Census","M675"), "search name M675");
    CHECK(home_search_hits("POS Census","M674"), "search upstream-ish M674");
    CHECK(home_search_hits("Verifone","M674"), "search upstream M674 Verifone");
    CHECK(home_search_hits("Danfoss AK-SM","M679"), "search upstream M679 AK-SM");
    CHECK(home_search_hits("Samsung OCF","M676"), "search upstream M676 Samsung");
    CHECK(home_search_hits("Home Connect","M676"), "search upstream M676 Home Connect");
    CHECK(home_search_hits("Modbus","M678"), "search upstream M678 Modbus");
    CHECK(home_search_hits("Philips Hue","M677"), "search upstream M677 Hue");
    CHECK(home_search_hits("Zigbee","M675"), "search upstream M675 Zigbee");
    CHECK(home_search_hits("M679","M679"), "search by id");
    CHECK(home_search_hits("Venstar","M680"), "search upstream M680 Venstar");
    CHECK(home_search_hits("ratgdo","M682"), "search upstream M682 ratgdo");
    CHECK(home_search_hits("Fridge","M676") && home_search_hits("Fridge","M679"), "search by thing Fridge");
    CHECK(home_search("nonexistent-thing-zzz", nullptr, 0) == 0, "search miss is empty");
    // Sections + honest pending, detection-up-top ordering
    char buf[640];
    home_thing_summary(HOME_BLUE,"fridge",buf,sizeof(buf));
    CHECK(has(buf,"Commercial section") && has(buf,"M679") && has(buf,"working"), "blue fridge commercial section working (rewired)");
    home_thing_summary(HOME_RED,"fridge",buf,sizeof(buf));
    CHECK(has(buf,"Residential section") && has(buf,"Commercial section") && has(buf,"M676") && has(buf,"M678"), "red fridge sections");
    CHECK(std::strstr(buf,"Detection summary") < std::strstr(buf,"M676"), "red fridge detection above control rows");
    home_thing_summary(HOME_BLUE,"locks_doors",buf,sizeof(buf));
    CHECK(has(buf,"M54") && has(buf,"M55") && has(buf,"M56"), "blue locks rows");
    home_thing_summary(HOME_BLUE,"thermostat",buf,sizeof(buf));
    CHECK(has(buf,"M680") && has(buf,"Building section"), "thermostat census row + building section (rewired)");
    home_thing_summary(HOME_RED,"thermostat",buf,sizeof(buf));
    CHECK(has(buf,"M681") && has(buf,"working"), "thermostat control row working (rewired)");
    home_thing_summary(HOME_RED,"garage",buf,sizeof(buf));
    CHECK(has(buf,"M682") && has(buf,"working"), "garage control row working (rewired)");
    // FINAL CONSOLIDATION rewire: every row carries its engine screen
    for (std::size_t i = 0; i < home_row_count(); ++i) { auto *r = home_row_at(i); CHECK(r->engine_screen != nullptr, "row has engine_screen"); CHECK(std::strcmp(r->state,"working")==0, "row state working"); }
    CHECK(std::strcmp(home_row_find("M674")->engine_screen,"pos_census")==0, "M674 wired to pos_census");
    CHECK(std::strcmp(home_row_find("M675")->engine_screen,"lights")==0, "M675 wired to lights");
    CHECK(std::strcmp(home_row_find("M682")->engine_screen,"garage")==0, "M682 wired to garage");
    home_thing_summary(HOME_BLUE,"cameras",buf,sizeof(buf));
    CHECK(has(buf,"Not a second home") && has(buf,"M31"), "cameras view not second home");
    home_thing_summary(HOME_RED,"registers",buf,sizeof(buf));
    CHECK(has(buf,"No Red pair"), "registers no red pair");
    home_thing_summary(HOME_BLUE,"registers",buf,sizeof(buf));
    CHECK(has(buf,"Detection only") && has(buf,"M674"), "registers detection only");
    std::printf("home_nav_tests: %d checks, %d failures\n", g_checks, g_fails);
    return g_fails ? 1 : 0;
}
