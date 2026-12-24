#pragma once

#include <cstdint>

#include "features/platform/first_run.h"

// First-run wizard screens (DC-5 / G8): the five-step checklist that
// follows the §10 setup wizard, one screen per step plus the checklist
// itself. Registered as their own feature module
// (first_run_screens.cpp) — screens: "firstrun", "fr_sd", "fr_pack",
// "fr_sentry", "fr_dash", "fr_agent".
//
// Hardware/pack actions go through bindable hooks. Unbound hooks are
// honest: the SD step cannot complete without a card probe, the pack
// step reports an unbound verifier and stays open, pairing reports
// agent control off. Device glue binds the real probes at integration.

// Refresh the checklist from the shared record and load it.
void shell_show_firstrun();

// The open-steps line for the Sentry Status / Logs & Reports surface
// (DC-5: the checklist resurfaces only as this line — never a gate,
// never a re-nag of settled steps). "" when no step is open. Points
// to a static buffer overwritten on each call.
const char *shell_firstrun_open_line();

struct FirstRunHooks {
    bool (*sd_present)();   // a card is inserted
    bool (*sd_usable)();    // inserted card is readable / right format
    bool (*sd_format)();    // device-side format; true on success
    ctf::firstrun::PackOutcome (*load_starter_pack)();
    bool (*agent_pair)();   // true when a client paired
    uint32_t (*now_s)();    // device clock seconds (0 = unsynced)
};

void firstrun_set_hooks(const FirstRunHooks &hooks);
