#pragma once

#include <cstddef>
#include <cstdint>

// Outage Sentinel (M39, flow-step of the Grid-Down hub M38) — pure
// software on the scan core + Baseline infrastructure set. Blue
// original per docs/GRID-DOWN.md §1; no upstream winner.
//
// Spec: FT-61/FT-62/FT-63 with the Lane 6 DECIDED block (gap #4):
// infrastructure = the place baseline's persistent APs and persistent
// beacons (own/trusted and client devices excluded by Baseline's set
// construction). Collapse threshold = >= 50% of the infrastructure
// set unseen inside a 60 s window; floor: baseline >= 8 devices for
// the % rule, below 8 an event needs >= 4 gone AND >= 50%. Trend
// confirmation: at the next scan 30 s after the window closes the
// missing fraction is still >= 50%, else no event (a single device
// dropping or rebooting can never trigger — FT-62 by construction).
// The event records collapse order and recovery order (FT-63).
// Alert paths (FT-64): local screen/tone is the UI layer's job on
// outage_event_active(); the LoRa relay is adapter-gated and out of
// this software slice.

constexpr uint32_t kOutageWindowS = 60;
constexpr uint32_t kOutageConfirmDelayS = 30;
constexpr std::size_t kOutageOrderCap = 24;

struct OutageEvent {
    bool active;
    uint32_t start_s;
    uint16_t total_infra;
    char collapse_order[kOutageOrderCap][18];
    std::size_t collapse_count;
    char recovery_order[kOutageOrderCap][18];
    std::size_t recovery_count;
};

// The threshold rule alone, exposed for direct testing.
bool outage_qualifies(uint16_t total_infra, uint16_t missing);

void outage_reset(uint16_t total_infra);

// One scan epoch at a fixed post: the ids of infrastructure devices
// currently missing (unseen). Call once per scan while posted.
void outage_scan(uint32_t now_s, const char *const *missing_ids, std::size_t missing_count);

bool outage_pending();        // collapse seen, awaiting trend confirm
bool outage_event_active();   // confirmed event in progress
const OutageEvent &outage_event();
void outage_clear();          // event fully recovered / acknowledged

void outage_summary(char *buf, std::size_t n);
