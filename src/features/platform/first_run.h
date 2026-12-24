#pragma once

// First-run checklist (Decisions Closeout DC-5 / G8, Dec 24, 2026 —
// SPEC-LOCKED; NAVIGATION-MODEL §10 as amended there).
//
// One checklist, five steps, per-step completed/skipped state persisted
// on device in the platform settings store. The SAME record backs the
// on-device wizard screens (src/app/first_run_screens.cpp) and the
// dashboard mirroring route (src/features/dashboard/dash_firstrun.cpp)
// — one state, never two lists, so the two surfaces cannot disagree.
//
// Rules (DC-5):
//   - A skipped step shows as skipped, never as done.
//   - Nothing blocks on the checklist and nothing is unlocked by it;
//     it is ordering and emphasis only (§10 disclosure rule).
//   - A completed or deliberately skipped step is never re-nagged:
//     the open-steps line names open steps only.
//   - Step 2 (first pack) completes ONLY on a verified load. An
//     unverified pack, a failed load, or an unbound verifier leaves
//     the step open — honestly incomplete.
//   - Step 1's card-prep format runs only through the press-and-hold
//     confirm machine (HoldGate below mirrors the dashboard Wipe /
//     hold_confirm widget semantics: fill while held, drain on early
//     release, fire exactly once at full hold).
//
// This file is pure logic (no LVGL, no hardware) so host tests drive
// the whole state machine directly.

#include <cstddef>
#include <cstdint>
#include <string>

namespace ctf {
namespace firstrun {

// Step indices, in DC-5 checklist order.
enum Step : uint8_t {
    kStepSdCard = 0,        // insert SD + card-prep (hold-confirm format)
    kStepFirstPack = 1,     // first definition pack, verified load only
    kStepSentryWindow = 2,  // Sentry learning-window explanation (ack)
    kStepDashConnect = 3,   // first dashboard connect (QR + URL)
    kStepAgentPair = 4,     // optional agent pairing — explicitly optional
    kStepCount = 5,
};

enum class StepState : uint8_t {
    kOpen = 0,       // not done, not skipped — the only state that surfaces
    kCompleted = 1,
    kSkipped = 2,    // a complete, honest state — never rendered as done
};

// The persisted record: 5 step states + the timestamp each step left
// the open state (device-clock seconds; 0 while open).
struct Record {
    uint8_t state[kStepCount];
    uint32_t at[kStepCount];
};

// The live record, owned here. Device glue loads the persisted blob
// into it at boot (fr_record_load) and saves on every change
// (fr_record_save). Until glue binds a real store, the blob lives in
// memory — the same honesty posture as the shell settings store in
// this build (persistence across a real reboot is bench-owed).
Record &fr_record();
void fr_reset_fresh(Record &rec);  // every step open, timestamps 0

// Persistence blob for the platform settings store: fixed layout,
// magic + version, so a corrupt or foreign blob is refused, never
// half-applied. Returns bytes written (0 if `cap` too small).
constexpr std::size_t kBlobSize = 4 + kStepCount * (1 + 4);
std::size_t fr_serialize(const Record &rec, uint8_t *out, std::size_t cap);
bool fr_deserialize(Record &rec, const uint8_t *in, std::size_t len);
bool fr_record_save();              // serialize fr_record() to the blob
bool fr_record_load();              // deserialize the blob into fr_record()
const uint8_t *fr_record_blob();    // the stored blob (kBlobSize bytes)

// State transitions. Completed/skipped are terminal: a settled step
// never changes state again (no re-nag, no silent un-skip). Both
// return true only when the transition actually happened.
bool fr_complete(Record &rec, Step step, uint32_t now);
bool fr_skip(Record &rec, Step step, uint32_t now);
StepState fr_state(const Record &rec, Step step);

// --- Step 1: SD card + card-prep -------------------------------------

// Press-and-hold gate for the card-prep format. Mirrors the LVGL
// hold_confirm widget / dashboard Wipe hold: fill while pressed,
// drain (faster) when released early, fire exactly once when the full
// hold elapses. Format may run only in the tick where fired() first
// becomes true.
class HoldGate {
public:
    explicit HoldGate(uint32_t hold_ms) : hold_ms_(hold_ms) {}
    void press() { pressing_ = true; }
    void release() { pressing_ = false; }
    // Advance by dt_ms; returns true exactly once, on the tick the
    // full hold completes.
    bool tick(uint32_t dt_ms);
    bool fired() const { return fired_; }
    int fill_pct() const;  // 0..100, for the progress bar

private:
    uint32_t hold_ms_;
    int32_t elapsed_ms_ = 0;
    bool pressing_ = false;
    bool fired_ = false;
};
constexpr uint32_t kCardPrepHoldMs = 3000;  // same hold as dashboard Wipe

// Card-prep flow state for step 1's screen.
enum class SdPhase : uint8_t {
    kNoCard,      // nothing inserted — step cannot complete
    kReady,       // card present and usable — step can complete
    kNeedsPrep,   // card present but blank / wrong format
    kFormatted,   // prep ran (via the hold gate) — card now usable
};
SdPhase fr_sd_phase(bool card_present, bool card_usable, bool prep_done);
// Completes step 1 iff a usable card is in place (inserted ready, or
// prepped through the hold gate). No card / unusable card: the step
// stays open and this returns false.
bool fr_sd_try_complete(Record &rec, bool card_present, bool card_usable,
                        bool prep_done, uint32_t now);

// --- Step 2: first definition pack ------------------------------------

// Outcome of one pack-load attempt, as reported by the pack pipe
// (DC-2). Only kVerifiedLoaded completes the step.
enum class PackOutcome : uint8_t {
    kVerifiedLoaded = 0,   // signature verified AND pack loaded
    kUnverified = 1,       // pack failed verification — refused
    kLoadFailed = 2,       // verified or not, the load itself failed
    kVerifierUnbound = 3,  // no verifier bound — nothing was checked
};
bool fr_pack_attempt(Record &rec, PackOutcome outcome, uint32_t now);

// --- Steps 3–5 ----------------------------------------------------------

// Step 3 is informational: it completes on acknowledgement.
bool fr_sentry_ack(Record &rec, uint32_t now);
// Step 4 completes when a dashboard session first connects (which also
// silently syncs the clock, G5). Called by device glue on connect and
// by the dashboard mirroring route when it serves the checklist.
bool fr_dashboard_connected(Record &rec, uint32_t now);
// Step 5 completes on a successful pairing; skipping it is equally
// final (agent control stays off — a complete state, per DC-5).
bool fr_agent_paired(Record &rec, uint32_t now);

// --- Surfacing ----------------------------------------------------------

// Open steps only. When nothing is open there is nothing to surface:
// fr_open_count()==0 means the checklist never appears again.
int fr_open_count(const Record &rec);
bool fr_any_open(const Record &rec, Step step);  // == state is kOpen
// The open-steps line for the Sentry Status / Logs & Reports surface
// and the dashboard control room: names the open steps, or "" when
// none are open. Skipped steps are NOT named (no re-nagging) but stay
// visible on the checklist itself as skipped.
std::string fr_open_steps_line(const Record &rec);

// Display metadata (plain words, no filler — the copy names the job).
const char *fr_step_name(Step step);
const char *fr_step_blurb(Step step);
const char *fr_state_word(StepState s);  // "open" / "done" / "skipped"

// The one JSON form of the record. The dashboard mirroring route
// serves exactly this; the device screens render the same record, so
// both surfaces agree by construction.
std::string fr_to_json(const Record &rec);
// Reads one step's state back out of fr_to_json output (host tests use
// this to prove the dashboard's view equals the device record).
bool fr_json_step_state(const std::string &json, Step step, StepState &out);

} // namespace firstrun
} // namespace ctf
