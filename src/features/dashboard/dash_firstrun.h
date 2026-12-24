#pragma once

// Dashboard mirroring of the first-run checklist (DC-5 / G8).
//
// This is the first-run lane's OWN route code — it deliberately does
// not edit dash_api / dash_update / the tuning panel (a sibling lane
// owns those). It serves the SAME persisted record the device wizard
// renders (features/platform/first_run.h), so the dashboard checklist
// and the device checklist are one state, never two lists.
//
// Routes (to be dispatched from dash_handle_request by the dashboard
// lane — two lines: match the path prefix "/api/firstrun" and return
// dash_firstrun_handle(req)):
//   GET  /api/firstrun         the checklist, exactly as the device
//                              holds it. Serving it IS a dashboard
//                              session connecting, so step 4 (first
//                              dashboard connect) completes here if
//                              still open — that is the spec'd
//                              completion event, not a side effect.
//   POST /api/firstrun/skip    {"step":N} — mark a step skipped from
//                              the dashboard (DC-5: step 4 is
//                              "completable later from the dashboard";
//                              skipping is the same shared state).
//                              Settled steps refuse (409): a done step
//                              cannot be un-done from either surface.
//
// `now` for state timestamps comes from the injectable clock below;
// device glue binds it to the synced device clock (G5). Default 0 —
// timestamps are then honestly 0 rather than invented.

#include "features/dashboard/dash_api.h"
#include "features/platform/first_run.h"

namespace ctf {
namespace dash {

void dash_firstrun_set_clock(uint32_t (*now_fn)());
HttpResponse dash_firstrun_handle(const HttpRequest &req);

} // namespace dash
} // namespace ctf
