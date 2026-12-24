// Garage Door Control (M682) — engine. See garage_control.h for the
// scope rules and the pooled-source models this implements.

#include "features/garage/garage_control.h"

#include <cstdio>
#include <cstring>

bool garage_own_add(GarageOwnSet &set, const GarageTarget &target) {
    if (set.count >= GARAGE_MAX_TARGETS) return false;
    if (garage_own_find(set, target.id) != nullptr) return false;
    set.targets[set.count++] = target;
    return true;
}

const GarageTarget *garage_own_find(const GarageOwnSet &set, uint8_t id) {
    for (std::size_t i = 0; i < set.count; i++) {
        if (set.targets[i].id == id) return &set.targets[i];
    }
    return nullptr;
}

GarageGate garage_gate(bool wired_adapter_present) {
    GarageGate g{};
    g.ratgdo_enabled = wired_adapter_present;
    g.ratgdo_grayed = !wired_adapter_present;
    g.opengarage_enabled = true;  // LAN channel: no wired adapter
    return g;
}

const char *garage_gate_label() { return "needs a wired opener adapter"; }

// ---- Security+ 2.0 ----

Sp2Command sp2_build(uint32_t client_id, uint16_t type, uint8_t nibble,
                     uint8_t byte1, uint8_t byte2) {
    Sp2Command c{};
    c.type = type;
    c.nibble = nibble;
    c.byte1 = byte1;
    c.byte2 = byte2;
    // esphome-ratgdo secplus2.cpp encode_packet_(): the fixed word
    // carries the command type above its low byte plus the client id;
    // the data word carries byte2, byte1, the nibble and the type's
    // low byte (the wireline parity nibble is added by transport).
    c.fixed = ((static_cast<uint64_t>(type & ~0xffu) << 24) | client_id);
    c.data = (static_cast<uint32_t>(byte2) << 24) |
             (static_cast<uint32_t>(byte1) << 16) |
             (static_cast<uint32_t>(nibble & 0xf) << 8) |
             (type & 0xffu);
    return c;
}

std::size_t sp2_door_action(uint32_t client_id, uint8_t action,
                            Sp2Command out[2]) {
    uint16_t type = 0;
    uint8_t nibble = 0;
    switch (action) {
        case GA_OPEN:
        case GA_CLOSE:
        case GA_TOGGLE:
        case GA_STOP:
            type = SP2_DOOR_ACTION;
            nibble = action;  // DoorAction value rides the nibble
            break;
        case GA_LIGHT_TOGGLE:
            type = 0x281;  // LIGHT, toggle nibble 2
            nibble = 2;
            break;
        case GA_LOCK_TOGGLE:
            type = 0x18c;  // LOCK, toggle nibble 2
            nibble = 2;
            break;
        default:
            return 0;
    }
    if (type == SP2_DOOR_ACTION) {
        // Press then release; byte2 is always 1 on a door action.
        out[0] = sp2_build(client_id, type, nibble, 1, 1);
        out[1] = sp2_build(client_id, type, nibble, 0, 1);
    } else {
        out[0] = sp2_build(client_id, type, nibble, 0, 0);
        out[1] = out[0];
        return 1;
    }
    return 2;
}

bool sp2_decode_status(const Sp2Command &cmd, GarageStatus &st) {
    if (cmd.type == SP2_STATUS) {
        // mqtt-ratgdo readRollingCode() STATUS layout, matching the
        // esphome-ratgdo status handler: door state is the nibble,
        // light is byte2 bit 1, lock is byte2 bit 0.
        st.door = cmd.nibble & 0xf;
        st.light_on = ((cmd.byte2 >> 1) & 1) != 0;
        st.locked = (cmd.byte2 & 1) != 0;
        st.has_light = true;
        st.has_lock = true;
        return true;
    }
    if (cmd.type == SP2_OBST_1) {
        // Beam state rides byte2 (esphome-ratgdo handle_command_).
        st.obstructed = cmd.byte2 != 0;
        st.has_obstruction = true;
        return true;
    }
    return false;
}

// ---- Security+ 1.0 ----

bool sp1_static_code(uint8_t action, uint8_t out[4]) {
    // mqtt-ratgdo getStaticCode(): fixed 4-byte codes, toggle only.
    switch (action) {
        case GA_TOGGLE:
            out[0] = 0x30; out[1] = 0x31; out[2] = 0x31; out[3] = 0xFE;
            return true;
        case GA_LIGHT_TOGGLE:
            out[0] = 0x32; out[1] = 0x33; out[2] = 0x33; out[3] = 0xFE;
            return true;
        case GA_LOCK_TOGGLE:
            out[0] = 0x34; out[1] = 0x35; out[2] = 0x35; out[3] = 0xFE;
            return true;
        default:
            return false;
    }
}

void sp1_decoder_init(Sp1Decoder &d) {
    d.prev_door_raw = 0;
    d.has_prev = false;
}

void sp1_decode_frame(Sp1Decoder &d, uint8_t key, uint8_t val,
                      GarageStatus &st) {
    // mqtt-ratgdo readStaticCode() frame model.
    if (key == 0x38) {
        uint8_t raw = val & 0x7;
        // The pooled model distrusts a single door-state frame: two
        // sequential matching states are required before believing.
        if (!d.has_prev || d.prev_door_raw != raw) {
            d.prev_door_raw = raw;
            d.has_prev = true;
            return;
        }
        switch (raw) {
            case 0x2: st.door = GDS_OPEN; break;
            case 0x5: st.door = GDS_CLOSED; break;
            case 0x0:
            case 0x6: st.door = GDS_STOPPED; break;
            case 0x1: st.door = GDS_OPENING; break;
            case 0x4: st.door = GDS_CLOSING; break;
            default: st.door = GDS_UNKNOWN; break;
        }
    } else if (key == 0x3A) {
        st.light_on = ((val >> 2) & 1) != 0;
        st.locked = ((val >> 3) & 1) == 0;
        st.has_light = true;
        st.has_lock = true;
    } else if (key == 0x39) {
        st.obstructed = val != 0;
        st.has_obstruction = true;
    }
}

// ---- Dry contact ----

bool dry_contact_press(uint8_t action, bool discrete_controls,
                       uint8_t current_door, DryPress &press) {
    press.hold_ms = DRY_PRESS_MS;
    press.release_ms = DRY_PRESS_RELEASE_MS;
    press.discrete = discrete_controls;
    press.use_open_pin = false;
    press.use_close_pin = false;
    switch (action) {
        case GA_TOGGLE:
            return true;  // single-button press
        case GA_OPEN:
            if (current_door == GDS_OPEN || current_door == GDS_OPENING)
                return false;  // already there: no press to send
            press.use_open_pin = discrete_controls;
            return true;
        case GA_CLOSE:
            if (current_door == GDS_CLOSED || current_door == GDS_CLOSING)
                return false;
            press.use_close_pin = discrete_controls;
            return true;
        case GA_STOP:
            // A press stops only a moving door.
            return current_door == GDS_OPENING ||
                   current_door == GDS_CLOSING;
        default:
            return false;  // no light/lock on dry contact
    }
}

uint8_t dry_contact_state(bool open_limit, bool close_limit) {
    if (open_limit && !close_limit) return GDS_OPEN;
    if (close_limit && !open_limit) return GDS_CLOSED;
    if (!open_limit && !close_limit) return GDS_STOPPED;
    return GDS_UNKNOWN;  // both limits at once: contradictory inputs
}

// ---- OpenGarage ----

std::size_t og_build_path(uint8_t action, bool is_status, bool key_present,
                          const char *key, char *out, std::size_t cap) {
    const char *verb = nullptr;
    if (is_status) {
        verb = nullptr;
    } else {
        switch (action) {
            case GA_TOGGLE: verb = "click=1"; break;
            case GA_OPEN: verb = "open=1"; break;
            case GA_CLOSE: verb = "close=1"; break;
            default: return 0;
        }
    }
    int n;
    if (is_status) {
        n = key_present
                ? std::snprintf(out, cap, "/jc?key=%s", key ? key : "")
                : std::snprintf(out, cap, "/jc");
    } else {
        n = key_present
                ? std::snprintf(out, cap, "/cc?%s&key=%s", verb,
                                key ? key : "")
                : std::snprintf(out, cap, "/cc?%s", verb);
    }
    if (n < 0 || static_cast<std::size_t>(n) >= cap) return 0;
    return static_cast<std::size_t>(n);
}

bool og_parse_door(const char *json, uint8_t &door_out) {
    if (json == nullptr) return false;
    const char *p = std::strstr(json, "\"door\"");
    if (p == nullptr) return false;
    p = std::strchr(p + 6, ':');
    if (p == nullptr) return false;
    p++;
    while (*p == ' ' || *p == '\t') p++;
    if (*p < '0' || *p > '9') return false;
    unsigned v = static_cast<unsigned>(*p - '0');
    // OpenGarage defines.h: 0 closed, 1 open, 2 stopped, 3 closing,
    // 4 opening — remapped onto the ratgdo-aligned GarageDoorState.
    switch (v) {
        case 0: door_out = GDS_CLOSED; return true;
        case 1: door_out = GDS_OPEN; return true;
        case 2: door_out = GDS_STOPPED; return true;
        case 3: door_out = GDS_CLOSING; return true;
        case 4: door_out = GDS_OPENING; return true;
        default: door_out = GDS_UNKNOWN; return true;
    }
}

// ---- Verified apply ----

namespace {

// Expected read-back for a door action, judged against the state the
// door was in before the command.
bool expected_change(uint8_t action, uint8_t before, uint8_t after) {
    switch (action) {
        case GA_OPEN:
            return after == GDS_OPEN || after == GDS_OPENING;
        case GA_CLOSE:
            return after == GDS_CLOSED || after == GDS_CLOSING;
        case GA_STOP:
            return after == GDS_STOPPED;
        case GA_TOGGLE:
            // Any movement or end-state different from before counts;
            // sitting in the same state does not.
            return after != before && after != GDS_UNKNOWN;
        default:
            return after != before;
    }
}

}  // namespace

GarageResult garage_control_apply(GarageOwnSet &set, uint8_t target_id,
                                  uint8_t action,
                                  bool wired_adapter_present,
                                  const GarageTransport &tp,
                                  const char *key) {
    GarageTarget *t = nullptr;
    for (std::size_t i = 0; i < set.count; i++) {
        if (set.targets[i].id == target_id) t = &set.targets[i];
    }
    if (t == nullptr) return GC_ERR_NOT_OWN_DEVICE;  // scope refusal

    switch (t->channel) {
        case GCH_SECPLUS3:
        case GCH_MYQ_CLOUD:
        case GCH_ALADDIN_CLOUD:
        case GCH_GENERIC_CLOUD:
            return GC_ERR_NOT_BUILT;  // named, never silently built
        default:
            break;
    }

    const bool ratgdo = t->channel != GCH_OPENGARAGE_LAN;
    if (ratgdo && !wired_adapter_present) return GC_ERR_ADAPTER_ABSENT;
    if (!ratgdo && !t->has_device_key) return GC_ERR_NO_KEY;

    if (tp.read_status == nullptr) return GC_FAILED_READ;
    GarageStatus before{};
    before.door = GDS_UNKNOWN;
    if (!tp.read_status(tp.ctx, *t, before)) return GC_FAILED_READ;

    bool sent = false;
    switch (t->channel) {
        case GCH_RATGDO_SECPLUS2: {
            if (tp.send_sp2 == nullptr) return GC_FAILED_SEND;
            Sp2Command cmds[2];
            std::size_t n = sp2_door_action(t->client_id, action, cmds);
            if (n == 0) return GC_ERR_BAD_ACTION;
            // Rolling codes: press and release consume consecutive
            // codes, counter advanced only on a successful send.
            sent = tp.send_sp2(tp.ctx, *t, cmds, n);
            if (sent) {
                t->rolling_code_counter =
                    (t->rolling_code_counter + static_cast<uint32_t>(n)) &
                    SP2_ROLLING_MASK;
            }
            break;
        }
        case GCH_RATGDO_SECPLUS1: {
            if (tp.send_sp1 == nullptr) return GC_FAILED_SEND;
            // Secplus1 carries toggles; open/close act through the
            // toggle press, judged by read-back like everything else.
            uint8_t code[4];
            uint8_t code_action = action;
            if (action == GA_OPEN || action == GA_CLOSE) code_action = GA_TOGGLE;
            if (!sp1_static_code(code_action, code)) return GC_ERR_BAD_ACTION;
            sent = tp.send_sp1(tp.ctx, *t, code);
            break;
        }
        case GCH_RATGDO_DRY_CONTACT: {
            if (tp.send_dry == nullptr) return GC_FAILED_SEND;
            DryPress press{};
            if (!dry_contact_press(action, false, before.door, press))
                return GC_ERR_BAD_ACTION;
            sent = tp.send_dry(tp.ctx, *t, press);
            break;
        }
        case GCH_OPENGARAGE_LAN: {
            if (tp.send_og == nullptr) return GC_FAILED_SEND;
            char path[128];
            if (og_build_path(action, false, true, key, path,
                              sizeof(path)) == 0)
                return GC_ERR_BAD_ACTION;
            sent = tp.send_og(tp.ctx, *t, path);
            break;
        }
        default:
            return GC_ERR_NOT_BUILT;
    }
    if (!sent) return GC_FAILED_SEND;

    GarageStatus after{};
    after.door = GDS_UNKNOWN;
    if (!tp.read_status(tp.ctx, *t, after)) return GC_FAILED_READ;

    // An exposed obstruction on a close blocks any "applied" claim.
    if (action == GA_CLOSE && after.has_obstruction && after.obstructed &&
        after.door != GDS_CLOSED) {
        return GC_FAILED_OBSTRUCTED;
    }
    if (action == GA_LIGHT_TOGGLE || action == GA_LOCK_TOGGLE) {
        // Verified against the light/lock field itself.
        bool changed = (action == GA_LIGHT_TOGGLE)
                           ? (after.light_on != before.light_on)
                           : (after.locked != before.locked);
        return changed ? GC_APPLIED : GC_FAILED_NO_CHANGE;
    }
    return expected_change(action, before.door, after.door)
               ? GC_APPLIED
               : GC_FAILED_NO_CHANGE;
}

const char *garage_limit_text() {
    return "Own openers only, verified by read-back. "
           "Security+ 3.0 is not supported upstream and is not built. "
           "MyQ and Aladdin Connect clouds are reference-only: no "
           "cloud control ships. Nexx / Tailwind / Meross-class "
           "controllers are not claimed. No sub-GHz opener "
           "transmission: RF stays on the existing RF features.";
}
