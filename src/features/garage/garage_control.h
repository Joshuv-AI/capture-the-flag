#pragma once

#include <cstddef>
#include <cstdint>

// Garage Door Control (M682) — control of the user's OWN opener only.
// Spec: lane/thermostat-garage-prep @ 6c4970a
// (docs/ADOPTION-BRIEFS-2026-12-24.md, M682 brief). Detection is NOT
// here: M54 Door Census already censuses openers; this engine only
// controls openers the user paired into the own-device set below.
//
// SCOPE, enforced in code (not just stated):
//  - Targets come ONLY from the own-device set (M54 census records the
//    user paired, or explicit user pairing): garage_control_apply()
//    refuses any target id not in the set (GC_ERR_NOT_OWN_DEVICE) and
//    sends nothing.
//  - The ratgdo channels are wired-adapter channels: the adapter
//    wires to the opener's own wall-control terminals. Absent
//    adapter -> channel grayed (garage_gate()) and apply() refuses
//    with GC_ERR_ADAPTER_ABSENT. The gate label uses general words
//    only ("needs a wired opener adapter"), never a part number.
//  - Every command is VERIFIED BY READ-BACK from the channel's own
//    state source: a command whose resulting state does not change
//    as expected returns GC_FAILED_NO_CHANGE and is never shown as
//    done. An exposed obstruction on a close blocks an applied claim
//    (GC_FAILED_OBSTRUCTED).
//  - NO sub-GHz opener transmission exists in this engine. RF stays
//    on M105/M56 under their existing scopes.
//
// Channel models are original implementations from the pooled
// sources' code-read models (no upstream code copied):
//  - Security+ 2.0 per esphome-ratgdo (GPL-2.0) secplus2_command.h /
//    secplus2.cpp: a command is {12-bit type, nibble, byte1, byte2};
//    DOOR_ACTION=0x280 is a press (byte1=1, byte2=1, nibble=action)
//    then its release (byte1=0); fixed word = ((type & ~0xff) << 24)
//    | client_id; data word carries byte2/byte1/nibble/type-low.
//    Rolling code is 28 bits. STATUS=0x081 carries door state in the
//    nibble, light = byte2 bit1, lock = byte2 bit0; OBST_1=0x084
//    carries the beam state in byte2. (The final wireline bit packing
//    with its parity nibble is the transport seam — upstream puts it
//    in the external `secplus` library, not in the pooled code.)
//  - Security+ 1.0 + dry contact per esphome-ratgdo secplus1 /
//    dry_contact (GPL-2.0), corroborated by mqtt-ratgdo (GPL-2.0)
//    static_code.cpp: fixed 4-byte static codes (door 30 31 31 FE,
//    light 32 33 33 FE, lock 34 35 35 FE) — toggle semantics only;
//    status frames key 0x38 = door state (val & 7, two sequential
//    matches required), key 0x3A = light (bit2) / lock (!bit3),
//    key 0x39 = obstruction. Dry contact: a press holds the output
//    500 ms and releases 100 ms before the next press counts; door
//    state comes from the open/close limit (reed) switches.
//  - OpenGarage per OpenGarage-Firmware (GPL-3.0) main.cpp: status
//    GET /jc returns JSON with "door" (0 closed, 1 open, 2 stopped,
//    3 closing, 4 opening); control GET /cc?click=1 | open=1 |
//    close=1 with the device key as key=. The vendor-cloud path in
//    that ecosystem is NOT used.
//
// NOT BUILT, named plainly (also in garage_limit_text()):
//  - Security+ 3.0 — upstream states unsupported, no pooled code
//    implements it -> GC_ERR_NOT_BUILT.
//  - MyQ cloud / Genie Aladdin Connect cloud — reference-only, no
//    cloud path ships -> GC_ERR_NOT_BUILT.
//  - Nexx / Tailwind / Meross-class controllers — no verified local
//    code pooled -> GC_ERR_NOT_BUILT.

enum GarageChannel : uint8_t {
    GCH_RATGDO_SECPLUS2 = 0,
    GCH_RATGDO_SECPLUS1,
    GCH_RATGDO_DRY_CONTACT,
    GCH_OPENGARAGE_LAN,
    GCH_SECPLUS3,       // named, not built
    GCH_MYQ_CLOUD,      // named, reference-only
    GCH_ALADDIN_CLOUD,  // named, reference-only
    GCH_GENERIC_CLOUD,  // Nexx/Tailwind/Meross-class, not claimed
};

// Door states, values aligned with the ratgdo DoorState model.
enum GarageDoorState : uint8_t {
    GDS_UNKNOWN = 0,
    GDS_OPEN = 1,
    GDS_CLOSED = 2,
    GDS_STOPPED = 3,
    GDS_OPENING = 4,
    GDS_CLOSING = 5,
};

// Door actions, values aligned with the ratgdo DoorAction model.
enum GarageAction : uint8_t {
    GA_CLOSE = 0,
    GA_OPEN = 1,
    GA_TOGGLE = 2,
    GA_STOP = 3,
    GA_LIGHT_TOGGLE = 4,  // secplus channels only
    GA_LOCK_TOGGLE = 5,   // secplus channels only
};

enum GarageResult : uint8_t {
    GC_APPLIED = 0,          // sent AND read back as the expected change
    GC_FAILED_NO_CHANGE,     // sent, read-back state did not change as expected
    GC_FAILED_OBSTRUCTED,    // close blocked by an exposed obstruction
    GC_FAILED_SEND,
    GC_FAILED_READ,          // state source unreadable around the command
    GC_ERR_NOT_OWN_DEVICE,   // scope refusal: target not in the own-device set
    GC_ERR_ADAPTER_ABSENT,   // wired opener adapter missing (channel grayed)
    GC_ERR_NOT_BUILT,        // named not-built channel (see header)
    GC_ERR_NO_KEY,           // OpenGarage device-key seam not filled
    GC_ERR_BAD_ACTION,       // action the channel does not carry
};

// Live state read from a channel's own source.
struct GarageStatus {
    uint8_t door;         // GarageDoorState
    bool light_on;        // where the channel exposes it
    bool locked;          // where the channel exposes it
    bool obstructed;      // where the channel exposes it
    bool has_light;
    bool has_lock;
    bool has_obstruction;
};

// One paired opener of the user's own. Filled from the M54 census /
// user pairing by the platform; this engine only reads it.
struct GarageTarget {
    uint8_t id;
    uint8_t channel;  // GarageChannel
    // ratgdo Security+ 2.0 seams (values live in platform storage):
    uint32_t client_id;
    uint32_t rolling_code_counter;  // 28-bit; advanced by apply()
    // OpenGarage seam: host text ("192.168.1.50") + key presence only;
    // the key value itself lives in platform credential storage.
    char host[48];
    bool has_device_key;
};

constexpr std::size_t GARAGE_MAX_TARGETS = 8;

struct GarageOwnSet {
    GarageTarget targets[GARAGE_MAX_TARGETS];
    std::size_t count;
};

// Registers one own opener. Returns false when the set is full or
// the id is already present.
bool garage_own_add(GarageOwnSet &set, const GarageTarget &target);
const GarageTarget *garage_own_find(const GarageOwnSet &set, uint8_t id);

// Adapter gate (platform rule): ratgdo channels need the wired
// opener adapter; OpenGarage LAN does not. The label is general
// words only.
struct GarageGate {
    bool ratgdo_enabled;
    bool ratgdo_grayed;
    bool opengarage_enabled;
};
GarageGate garage_gate(bool wired_adapter_present);
const char *garage_gate_label();  // "needs a wired opener adapter"

// ---- Security+ 2.0 command construction (pure, host-testable) ----

// One secplus2 command as the pooled model defines it.
struct Sp2Command {
    uint16_t type;  // 12-bit command type
    uint8_t nibble;
    uint8_t byte1;
    uint8_t byte2;
    uint64_t fixed;  // ((type & ~0xff) << 24) | client_id
    uint32_t data;   // byte2<<24 | byte1<<16 | nibble<<8 | (type & 0xff)
};

constexpr uint16_t SP2_GET_STATUS = 0x080;
constexpr uint16_t SP2_STATUS = 0x081;
constexpr uint16_t SP2_OBST_1 = 0x084;
constexpr uint16_t SP2_DOOR_ACTION = 0x280;
constexpr uint32_t SP2_ROLLING_MASK = 0xfffffff;  // 28 bits

Sp2Command sp2_build(uint32_t client_id, uint16_t type, uint8_t nibble,
                     uint8_t byte1, uint8_t byte2);

// A door action is a press then its release (two commands, byte2
// always 1). Fills out[2]; returns the packet count (2), or 0 for an
// action the channel does not carry.
std::size_t sp2_door_action(uint32_t client_id, uint8_t action,
                            Sp2Command out[2]);

// Decodes a received STATUS / OBST_1 command into status fields.
// Returns false for any other command type.
bool sp2_decode_status(const Sp2Command &cmd, GarageStatus &st);

// ---- Security+ 1.0 static codes (pure, host-testable) ----

// Fills the 4-byte static code for GA_TOGGLE-door / light / lock
// toggle actions. Returns false for actions with no static code
// (secplus1 has toggle semantics only).
bool sp1_static_code(uint8_t action, uint8_t out[4]);

// Stateful secplus1 status decoder: the pooled model requires two
// sequential matching door-state frames before it believes one.
struct Sp1Decoder {
    uint8_t prev_door_raw;
    bool has_prev;
};
void sp1_decoder_init(Sp1Decoder &d);
// Feeds one 2-byte status frame (key, val). Updates st for the keys
// the model defines (0x38 door, 0x3A light/lock, 0x39 obstruction).
void sp1_decode_frame(Sp1Decoder &d, uint8_t key, uint8_t val,
                      GarageStatus &st);

// ---- Dry contact (pure, host-testable) ----

constexpr uint32_t DRY_PRESS_MS = 500;         // output hold per press
constexpr uint32_t DRY_PRESS_RELEASE_MS = 100; // low time before next press

struct DryPress {
    bool discrete;      // discrete open/close outputs fitted
    bool use_open_pin;  // discrete + GA_OPEN
    bool use_close_pin; // discrete + GA_CLOSE
    uint32_t hold_ms;
    uint32_t release_ms;
};
// Builds the press for an action. Single-button openers toggle;
// discrete outputs carry open/close directly. GA_STOP presses only
// while moving (the caller passes the current state).
bool dry_contact_press(uint8_t action, bool discrete_controls,
                       uint8_t current_door, DryPress &press);
// Door state from the limit (reed) switches.
uint8_t dry_contact_state(bool open_limit, bool close_limit);

// ---- OpenGarage LAN (pure, host-testable) ----

// Builds the request path for a status read ("/jc?key=...") or a
// control action ("/cc?click=1&key=..." / open=1 / close=1). The
// device key is appended by the platform seam from credential
// storage; pass key_present=false to build without it (apply()
// refuses that case before sending). Returns the length written,
// or 0 on a bad action / too-small buffer.
std::size_t og_build_path(uint8_t action, bool is_status, bool key_present,
                          const char *key, char *out, std::size_t cap);
// Extracts the "door" value from a /jc JSON body into a
// GarageDoorState. Returns false when the field is absent.
bool og_parse_door(const char *json, uint8_t &door_out);

// ---- Transport seam + verified apply ----

// Platform transport: the only place bytes leave the device. The
// host tests bind fakes. read_status reads the channel's own state
// source (secplus2 GET_STATUS round-trip, secplus1/dry-contact
// inputs, OpenGarage /jc).
struct GarageTransport {
    bool (*send_sp2)(void *ctx, const GarageTarget &t,
                     const Sp2Command *cmds, std::size_t n);
    bool (*send_sp1)(void *ctx, const GarageTarget &t,
                     const uint8_t code[4]);
    bool (*send_dry)(void *ctx, const GarageTarget &t,
                     const DryPress &press);
    bool (*send_og)(void *ctx, const GarageTarget &t, const char *path);
    bool (*read_status)(void *ctx, const GarageTarget &t,
                        GarageStatus &out);
    void *ctx;
};

// Commands one own opener and verifies by read-back. On GC_APPLIED
// the target's rolling counter (secplus2) has advanced past the
// codes used. `key` is the OpenGarage device key value, supplied by
// the platform from credential storage (ignored by other channels).
GarageResult garage_control_apply(GarageOwnSet &set, uint8_t target_id,
                                  uint8_t action, bool wired_adapter_present,
                                  const GarageTransport &tp,
                                  const char *key = nullptr);

// Plain-language limits shown on the Garage screen.
const char *garage_limit_text();
