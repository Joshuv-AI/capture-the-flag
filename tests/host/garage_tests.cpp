// Host tests for the M682 Garage Door Control engine.
// LVGL-free: exercises command construction against the pooled
// ratgdo / OpenGarage models, the adapter gate, the own-device
// scope refusal, and read-back verification incl. the no-change
// failure case.

#include <cassert>
#include <cstdio>
#include <cstring>

#include "features/garage/garage_control.h"

static int g_checks = 0;
#define CHECK(cond)                                       \
    do {                                                  \
        g_checks++;                                       \
        if (!(cond)) {                                    \
            std::printf("FAIL %s:%d: %s\n", __FILE__,     \
                        __LINE__, #cond);                 \
            return 1;                                     \
        }                                                 \
    } while (0)

// Fake transport: scripted read-back states; counts every send.
struct Fake {
    GarageStatus script[4];
    int script_len = 0;
    int read_idx = 0;
    int sends = 0;
    char last_path[128] = "";
    uint8_t last_code[4] = {0, 0, 0, 0};
    Sp2Command last_sp2[2];
    int last_sp2_n = 0;
};

static bool fake_read(void *ctx, const GarageTarget &, GarageStatus &out) {
    Fake *f = static_cast<Fake *>(ctx);
    if (f->read_idx >= f->script_len) return false;
    out = f->script[f->read_idx++];
    return true;
}
static bool fake_sp2(void *ctx, const GarageTarget &,
                     const Sp2Command *cmds, std::size_t n) {
    Fake *f = static_cast<Fake *>(ctx);
    f->sends++;
    f->last_sp2_n = static_cast<int>(n);
    for (std::size_t i = 0; i < n && i < 2; i++) f->last_sp2[i] = cmds[i];
    return true;
}
static bool fake_sp1(void *ctx, const GarageTarget &,
                     const uint8_t code[4]) {
    Fake *f = static_cast<Fake *>(ctx);
    f->sends++;
    std::memcpy(f->last_code, code, 4);
    return true;
}
static bool fake_dry(void *ctx, const GarageTarget &, const DryPress &) {
    static_cast<Fake *>(ctx)->sends++;
    return true;
}
static bool fake_og(void *ctx, const GarageTarget &, const char *path) {
    Fake *f = static_cast<Fake *>(ctx);
    f->sends++;
    std::snprintf(f->last_path, sizeof(f->last_path), "%s", path);
    return true;
}

static GarageTransport fake_tp(Fake &f) {
    GarageTransport tp{};
    tp.send_sp2 = fake_sp2;
    tp.send_sp1 = fake_sp1;
    tp.send_dry = fake_dry;
    tp.send_og = fake_og;
    tp.read_status = fake_read;
    tp.ctx = &f;
    return tp;
}

static GarageStatus st(uint8_t door) {
    GarageStatus s{};
    s.door = door;
    return s;
}

int main() {
    // ---- Security+ 2.0 frame construction ----
    {
        Sp2Command c = sp2_build(0x12345678, SP2_DOOR_ACTION, GA_OPEN, 1, 1);
        CHECK(c.type == 0x280);
        CHECK(c.fixed == ((0x200ull << 24) | 0x12345678ull));
        CHECK(c.data == 0x01010180u);  // byte2,byte1,nibble,cmd-low
        Sp2Command cmds[2];
        CHECK(sp2_door_action(7, GA_OPEN, cmds) == 2);
        CHECK(cmds[0].byte1 == 1 && cmds[1].byte1 == 0);  // press, release
        CHECK(cmds[0].byte2 == 1 && cmds[1].byte2 == 1);
        CHECK(cmds[0].nibble == GA_OPEN && cmds[1].nibble == GA_OPEN);
        CHECK(sp2_door_action(7, GA_CLOSE, cmds) == 2);
        CHECK(cmds[0].nibble == GA_CLOSE);
        CHECK(sp2_door_action(7, GA_LIGHT_TOGGLE, cmds) == 1);
        CHECK(cmds[0].type == 0x281 && cmds[0].nibble == 2);
        CHECK(sp2_door_action(7, GA_LOCK_TOGGLE, cmds) == 1);
        CHECK(cmds[0].type == 0x18c);
        CHECK(sp2_build(7, SP2_GET_STATUS, 0, 0, 0).type == 0x080);
    }
    // ---- Security+ 2.0 status decode ----
    {
        GarageStatus s = st(GDS_UNKNOWN);
        Sp2Command status = sp2_build(9, SP2_STATUS, GDS_OPEN, 0, 0x3);
        CHECK(sp2_decode_status(status, s));
        CHECK(s.door == GDS_OPEN);
        CHECK(s.light_on && s.locked);
        Sp2Command obst = sp2_build(9, SP2_OBST_1, 0, 0, 1);
        CHECK(sp2_decode_status(obst, s));
        CHECK(s.obstructed && s.has_obstruction);
        Sp2Command other = sp2_build(9, SP2_DOOR_ACTION, 0, 0, 0);
        CHECK(!sp2_decode_status(other, s));
    }
    // ---- Security+ 1.0 static codes + state decode ----
    {
        uint8_t code[4];
        CHECK(sp1_static_code(GA_TOGGLE, code));
        CHECK(code[0] == 0x30 && code[1] == 0x31 && code[2] == 0x31 &&
              code[3] == 0xFE);
        CHECK(sp1_static_code(GA_LIGHT_TOGGLE, code));
        CHECK(code[0] == 0x32 && code[1] == 0x33 && code[3] == 0xFE);
        CHECK(sp1_static_code(GA_LOCK_TOGGLE, code));
        CHECK(code[0] == 0x34 && code[1] == 0x35 && code[3] == 0xFE);
        CHECK(!sp1_static_code(GA_OPEN, code));  // toggle semantics only

        Sp1Decoder d;
        sp1_decoder_init(d);
        GarageStatus s = st(GDS_UNKNOWN);
        sp1_decode_frame(d, 0x38, 0x2, s);  // first match: not believed
        CHECK(s.door == GDS_UNKNOWN);
        sp1_decode_frame(d, 0x38, 0x2, s);  // second sequential match
        CHECK(s.door == GDS_OPEN);
        sp1_decode_frame(d, 0x3A, 0x4, s);  // light bit2 set, lock bit3 clear
        CHECK(s.light_on && s.locked);
        sp1_decode_frame(d, 0x39, 0x1, s);
        CHECK(s.obstructed);
    }
    // ---- Dry contact ----
    {
        DryPress p{};
        CHECK(dry_contact_press(GA_TOGGLE, false, GDS_CLOSED, p));
        CHECK(p.hold_ms == 500 && p.release_ms == 100 && !p.discrete);
        CHECK(dry_contact_press(GA_OPEN, true, GDS_CLOSED, p));
        CHECK(p.use_open_pin && !p.use_close_pin);
        CHECK(!dry_contact_press(GA_OPEN, true, GDS_OPEN, p));
        CHECK(!dry_contact_press(GA_STOP, false, GDS_CLOSED, p));
        CHECK(dry_contact_press(GA_STOP, false, GDS_CLOSING, p));
        CHECK(!dry_contact_press(GA_LIGHT_TOGGLE, false, GDS_CLOSED, p));
        CHECK(dry_contact_state(true, false) == GDS_OPEN);
        CHECK(dry_contact_state(false, true) == GDS_CLOSED);
        CHECK(dry_contact_state(false, false) == GDS_STOPPED);
        CHECK(dry_contact_state(true, true) == GDS_UNKNOWN);
    }
    // ---- OpenGarage command construction + status parse ----
    {
        char path[128];
        CHECK(og_build_path(GA_TOGGLE, false, true, "pw", path,
                            sizeof(path)) > 0);
        CHECK(std::strcmp(path, "/cc?click=1&key=pw") == 0);
        CHECK(og_build_path(GA_OPEN, false, true, "pw", path,
                            sizeof(path)) > 0);
        CHECK(std::strcmp(path, "/cc?open=1&key=pw") == 0);
        CHECK(og_build_path(GA_CLOSE, false, true, "pw", path,
                            sizeof(path)) > 0);
        CHECK(std::strcmp(path, "/cc?close=1&key=pw") == 0);
        CHECK(og_build_path(0, true, true, "pw", path, sizeof(path)) > 0);
        CHECK(std::strcmp(path, "/jc?key=pw") == 0);
        CHECK(og_build_path(GA_STOP, false, true, "pw", path,
                            sizeof(path)) == 0);
        uint8_t door = GDS_UNKNOWN;
        CHECK(og_parse_door("{\"door\":1,\"dist\":42}", door));
        CHECK(door == GDS_OPEN);
        CHECK(og_parse_door("{\"door\":0}", door) && door == GDS_CLOSED);
        CHECK(og_parse_door("{\"door\":3}", door) && door == GDS_CLOSING);
        CHECK(!og_parse_door("{\"dist\":42}", door));
        CHECK(!og_parse_door(nullptr, door));
    }
    // ---- Adapter gate, both ways ----
    {
        GarageGate off = garage_gate(false);
        CHECK(!off.ratgdo_enabled && off.ratgdo_grayed);
        CHECK(off.opengarage_enabled);
        GarageGate on = garage_gate(true);
        CHECK(on.ratgdo_enabled && !on.ratgdo_grayed);
        CHECK(std::strstr(garage_gate_label(), "adapter") != nullptr);
    }
    // ---- Apply: scope refusal sends nothing ----
    {
        GarageOwnSet set{};
        Fake f{};
        GarageTransport tp = fake_tp(f);
        CHECK(garage_control_apply(set, 42, GA_OPEN, true, tp) ==
              GC_ERR_NOT_OWN_DEVICE);
        CHECK(f.sends == 0);
    }
    // ---- Apply: adapter absent refuses ratgdo, OpenGarage unaffected ----
    {
        GarageOwnSet set{};
        GarageTarget t{};
        t.id = 1;
        t.channel = GCH_RATGDO_SECPLUS2;
        t.client_id = 0x55;
        CHECK(garage_own_add(set, t));
        Fake f{};
        GarageTransport tp = fake_tp(f);
        CHECK(garage_control_apply(set, 1, GA_OPEN, false, tp) ==
              GC_ERR_ADAPTER_ABSENT);
        CHECK(f.sends == 0);

        GarageTarget og{};
        og.id = 2;
        og.channel = GCH_OPENGARAGE_LAN;
        og.has_device_key = true;
        std::snprintf(og.host, sizeof(og.host), "192.168.1.50");
        CHECK(garage_own_add(set, og));
        f.script[0] = st(GDS_CLOSED);
        f.script[1] = st(GDS_OPENING);
        f.script_len = 2;
        CHECK(garage_control_apply(set, 2, GA_OPEN, false, tp, "pw") ==
              GC_APPLIED);
        CHECK(std::strcmp(f.last_path, "/cc?open=1&key=pw") == 0);
    }
    // ---- Apply: secplus2 happy path + rolling counter advance ----
    {
        GarageOwnSet set{};
        GarageTarget t{};
        t.id = 3;
        t.channel = GCH_RATGDO_SECPLUS2;
        t.client_id = 0xABC;
        t.rolling_code_counter = 0xFFFFFFEu;
        CHECK(garage_own_add(set, t));
        Fake f{};
        f.script[0] = st(GDS_CLOSED);
        f.script[1] = st(GDS_OPENING);
        f.script_len = 2;
        GarageTransport tp = fake_tp(f);
        CHECK(garage_control_apply(set, 3, GA_OPEN, true, tp) ==
              GC_APPLIED);
        CHECK(f.last_sp2_n == 2);
        const GarageTarget *after = garage_own_find(set, 3);
        CHECK(after != nullptr);
        // 0xFFFFFFE + 2 wraps inside the 28-bit mask.
        CHECK(after->rolling_code_counter == 0u);
    }
    // ---- Apply: no-change read-back is an honest failure ----
    {
        GarageOwnSet set{};
        GarageTarget t{};
        t.id = 4;
        t.channel = GCH_RATGDO_SECPLUS2;
        t.client_id = 1;
        CHECK(garage_own_add(set, t));
        Fake f{};
        f.script[0] = st(GDS_CLOSED);
        f.script[1] = st(GDS_CLOSED);  // command sent, nothing moved
        f.script_len = 2;
        GarageTransport tp = fake_tp(f);
        CHECK(garage_control_apply(set, 4, GA_OPEN, true, tp) ==
              GC_FAILED_NO_CHANGE);
        CHECK(f.sends == 1);
    }
    // ---- Apply: obstruction blocks a close claim ----
    {
        GarageOwnSet set{};
        GarageTarget t{};
        t.id = 5;
        t.channel = GCH_RATGDO_SECPLUS2;
        t.client_id = 1;
        CHECK(garage_own_add(set, t));
        Fake f{};
        f.script[0] = st(GDS_OPEN);
        GarageStatus blocked = st(GDS_CLOSING);
        blocked.obstructed = true;
        blocked.has_obstruction = true;
        f.script[1] = blocked;
        f.script_len = 2;
        GarageTransport tp = fake_tp(f);
        CHECK(garage_control_apply(set, 5, GA_CLOSE, true, tp) ==
              GC_FAILED_OBSTRUCTED);
    }
    // ---- Apply: secplus1 toggle path + dry contact path ----
    {
        GarageOwnSet set{};
        GarageTarget t{};
        t.id = 6;
        t.channel = GCH_RATGDO_SECPLUS1;
        CHECK(garage_own_add(set, t));
        Fake f{};
        f.script[0] = st(GDS_CLOSED);
        f.script[1] = st(GDS_OPENING);
        f.script_len = 2;
        GarageTransport tp = fake_tp(f);
        CHECK(garage_control_apply(set, 6, GA_OPEN, true, tp) ==
              GC_APPLIED);
        CHECK(f.last_code[0] == 0x30 && f.last_code[3] == 0xFE);

        GarageTarget d{};
        d.id = 7;
        d.channel = GCH_RATGDO_DRY_CONTACT;
        CHECK(garage_own_add(set, d));
        Fake f2{};
        f2.script[0] = st(GDS_OPEN);
        f2.script[1] = st(GDS_CLOSED);
        f2.script_len = 2;
        GarageTransport tp2 = fake_tp(f2);
        CHECK(garage_control_apply(set, 7, GA_CLOSE, true, tp2) ==
              GC_APPLIED);
    }
    // ---- Apply: not-built channels named, OpenGarage key gate ----
    {
        GarageOwnSet set{};
        GarageTarget t{};
        t.id = 8;
        t.channel = GCH_SECPLUS3;
        CHECK(garage_own_add(set, t));
        GarageTarget m{};
        m.id = 9;
        m.channel = GCH_MYQ_CLOUD;
        CHECK(garage_own_add(set, m));
        GarageTarget og{};
        og.id = 10;
        og.channel = GCH_OPENGARAGE_LAN;  // no device key filled
        CHECK(garage_own_add(set, og));
        Fake f{};
        GarageTransport tp = fake_tp(f);
        CHECK(garage_control_apply(set, 8, GA_TOGGLE, true, tp) ==
              GC_ERR_NOT_BUILT);
        CHECK(garage_control_apply(set, 9, GA_TOGGLE, true, tp) ==
              GC_ERR_NOT_BUILT);
        CHECK(garage_control_apply(set, 10, GA_TOGGLE, true, tp, "pw") ==
              GC_ERR_NO_KEY);
        CHECK(f.sends == 0);
        CHECK(std::strstr(garage_limit_text(), "Security+ 3.0") !=
              nullptr);
        CHECK(std::strstr(garage_limit_text(), "sub-GHz") != nullptr);
    }

    std::printf("garage_tests: all %d checks passed\n", g_checks);
    return 0;
}
