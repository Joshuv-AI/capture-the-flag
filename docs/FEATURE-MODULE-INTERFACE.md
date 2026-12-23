# Feature-Module Interface — how parallel lanes extend the firmware

Status: implemented Dec 23, 2026 (Wave 0b). Code: `src/app/feature_registry.h`
(+ `feature_registry.cpp`), consumed by `src/app/ui.cpp`. This is the
contract the parallel feature lanes build against so that **no lane ever
needs to edit `ui.cpp`** — the file that used to hold every screen, tile,
and poll, and therefore every merge conflict.

## 0. Port-first rule (Joshua, Dec 23, 2026 — governs every lane)

**This build is a MERGE, not a rewrite.** For each feature, the parity
matrix (`docs/PARITY-MATRIX.md`) already picked a winning upstream
implementation. The lane's job is to **port that winner's actual code in
and keep its optimizations** — not to reimplement the feature from the
spec. Original code is written only for:

- genuine originals — the features in `docs/CURATED-FEATURES.md` with no
  upstream winner;
- glue — the navigation model, the Blue/Red pairing, the UI shell, and
  the registry adapters described in this document;
- Konan improvements — the locked improvements in `docs/SPEC-LOCKED.md`.

Consequences for the registry:

- **Ported upstream modules are first-class citizens.** A lane drops the
  winner's source into `src/features/<area>/` as close to verbatim as the
  port allows, and adapts only its entry points to the registry. The
  module record and tables live in a dedicated adapter file,
  `src/features/<area>/<area>_module.cpp`, so the ported sources
  themselves stay untouched except where the port genuinely requires it
  (hardware APIs, entry points) — which also keeps future upstream syncs
  and license provenance (`docs/PROVENANCE.md`) clean.
- **Testing basis:** ported code is not re-proven from zero. A lane's
  testing obligation is **integration** (the module registers, its tile
  reaches its screen, its producers/polls/settings wire up), the
  **full-surface sim pass**, and the **compile gates** (§4 step 5).
  Upstream behavior is upstream's test burden; behavior a lane *changes*
  while porting is the lane's.

## 1. The pattern in one paragraph

Each feature area owns `src/features/<area>/` and defines **one**
`FeatureModule` record pointing at its own static tables (tiles, screens,
polls, feed sources, settings), normally in a dedicated adapter file
`src/features/<area>/<area>_module.cpp` so ported upstream sources stay
near-verbatim (§0). The record self-registers at static-init
time via `CTF_REGISTER_MODULE` — there is **no central list of modules
anywhere**, so registration itself can never conflict. `ui_init()` consumes
the registry generically: it builds every registered screen, creates every
registered poll timer, and the Blue/Red grids render every registered tile
sorted by its `order` key. Registration order is link order and **nothing
may depend on it**; anything order-sensitive carries its own key.

## 2. Registry structs (`src/app/feature_registry.h`)

| Struct | What it registers | Key fields |
|---|---|---|
| `FeatureTile` | One grid tile | `name`, `state`, `cb` (null = no action), `fpv_only`, `grid` (`FEATURE_GRID_BLUE`/`FEATURE_GRID_RED`), `order` |
| `ScreenDef` | One full screen | `id` (stable lookup name), `slot` (`lv_obj_t**` the module owns), `build()` |
| `PollDef` | One UI-core LVGL timer | `name`, `cb`, `period_ms` |
| `FeedSourceDef` | One Live Feed result producer | `name`, `poll(ScanResult&)` — same shape as `scan_core_poll()` |
| `SettingDef` | One Settings entry | `key` (`"<area>.<name>"`), `label`, `get()`/`set(int32_t)` |
| `FeatureModule` | The bundle | `id` + the five tables above, each as pointer + count (`nullptr, 0` when empty) |

Semantics that matter:

- **Tiles.** Rendered sorted by `order` ascending, stable within equal
  values. `order` = the feature's index in
  `docs/NAVIGATION-ASSIGNMENTS.md` × 10, leaving gaps for insertions.
  `state` follows `docs/FEATURE-COMPLETENESS.md`; `"working"` renders
  green, anything else muted — a tile that does nothing says `"planned"`
  and has a null `cb` (no fake results, as before).
- **Screens.** `ui_init()` calls every `build()` exactly once, after the
  core screens (splash/home/Blue/Red/feed) exist. Navigation to another
  module's screen goes through `feature_screen("<id>")`; navigation to
  core screens stays with the core callbacks. A screen's Back target is
  the grid it was entered from — wire it in the lane's own tile callback.
- **Polls.** Timers are created by `ui_init()` from the registry, never
  inside a screen builder. Polls run on the UI core and must stay
  non-blocking: drain a queue, refresh widgets. Anything that blocks or
  touches a radio belongs on its own task feeding a queue — the
  `scan_core` / `fpv_watch` producer pattern.
- **Feed sources.** The Live Feed drains **every** registered source each
  tick. BLE and sub-GHz (adapter) detection lanes add a `FeedSourceDef`
  and are in the feed without touching feed code.
- **Settings.** No Settings screen exists yet; lanes register entries now
  and the Settings lane enumerates them later. `get`/`set` use the
  setting's native integer unit (document it in the lane header);
  persistence inside `set()` is the lane's job.

Capacity: 48 modules (`kFeatureModuleCapacity` in
`feature_registry.cpp`) — modules are per **area**, not per feature, so
this is headroom for the whole 381-feature union. `feature_register`
returns false only when full; bump the constant there if it ever fills.

## 3. Who owns what file

| File / directory | Owner | Rule |
|---|---|---|
| `src/features/<area>/` (ported winner sources, screen builders, `<area>_module.cpp` adapter) | That feature lane | Lane-private. Nobody else edits it. Ported files stay close to upstream (§0): local changes are the port's, kept minimal and visible, never silent rewrites. |
| `src/app/ui.cpp`, `src/app/ui.h` | UI core (Wave 0b and successors) | **Lanes never edit.** Core changes only to consume the registry or restyle. |
| `src/app/feature_registry.h/.cpp` | UI core | Changed only to extend the interface itself (rare, announced, one lane at a time). |
| `src/app/hold_confirm.*`, `src/core/*`, `src/hal/*`, `include/boards/*` | Platform/core lanes | Features consume their APIs; changes go through their owners. |
| `docs/NAVIGATION-ASSIGNMENTS.md` | Spec | A feature's home + `order` come from here; disputes are spec edits, not code edits. |
| `tests/host/sim/build_sim.sh` | Whoever adds a `.cpp` the sim must link | Add your TU to the source list in the same commit (see §5). |

Transition state (Dec 23, 2026): the `atm_wall` and `fpv_watch` screen
builders still live in `ui.cpp`, so their module records do too (bottom of
`ui.cpp`, marked). When a lane extracts one, the builder **and** its record
move into `src/features/<area>/` in the same commit. The core module in
`ui.cpp` holds the planned tiles of lane-less features; it is **closed** —
the only permitted lane edit there is deleting a planned tile in the commit
where the lane's own module starts providing the real one.

Shared presentation helpers (`make_header`, `make_tile`, tile/list/msgbox
styling, design-token colors) currently live in `ui.cpp`'s anonymous
namespace. A lane whose screen builder moves out needs them exported —
that extraction (a `ui_style.h`) is a UI-core task; request it, don't
copy-paste the helpers into a feature file.

## 4. Adding a feature end-to-end (lane checklist)

Port-first (§0): the five steps are identify → port → adapt → wire →
gate. Do not substitute a from-scratch implementation for any step.

1. **Identify the matrix winner + license; record provenance.** Find the
   feature's row in `docs/PARITY-MATRIX.md`: the winning upstream, the
   repo/commit the port is taken from, and its license. Record all three
   in `docs/PROVENANCE.md` (and the lane header) in the same commit as
   the port. No winner on the row → the feature is a genuine original
   (`docs/CURATED-FEATURES.md`) or a Konan improvement; say which, in the
   header. A license that forbids the merge stops the port — escalate,
   don't quietly reimplement around it.
2. **Port the winner's code, preserving its optimizations.** Copy the
   winning implementation into `src/features/<area>/` as close to
   verbatim as the target allows. Change only what the port requires:
   hardware/board APIs, Arduino/ESP-IDF idioms, entry points. Do not
   "clean up", simplify, or re-derive its algorithms — its optimizations
   are part of why it won. Where a change is unavoidable, keep it local
   and comment it as a port change. (For genuine originals this step is:
   write the feature in the same directory, pure logic host-testable and
   LVGL-free where possible — the `camera_census` shape.)
3. **Adapt to the registry interfaces.** In
   `src/features/<area>/<area>_module.cpp` (the adapter file — ported
   sources stay untouched): define the tables the feature uses
   (`FeatureTile`, `ScreenDef`, `PollDef`, `FeedSourceDef`,
   `SettingDef`), the screen builder glue (an `lv_obj_t *` slot, a
   `build_*()` that creates the screen around the ported code, a tile
   callback that loads it and starts/stops the feature's task), the one
   `FeatureModule`, and `CTF_REGISTER_MODULE(...)` at file scope.
4. **Wire to its navigation home.** Confirm grid + `order` in
   `docs/NAVIGATION-ASSIGNMENTS.md` (no home → spec issue first, not
   code). If the feature replaces a core planned tile, delete that one
   line from `kCoreTiles` in `ui.cpp` in the same commit — the tile
   keeps its grid slot because the `order` matches. If the sim must link
   new code, add the new `.cpp` files to `tests/host/sim/build_sim.sh`
   and extend `stubs.cpp` if the sim now references a device-only
   function.
5. **Integration + sim gates.** Testing is integration, not re-proof
   (§0): the module registers, the tile reaches a working screen, its
   feed sources / polls / settings enumerate. Both gates green before
   the feature counts as done:
   `PLATFORMIO_CORE_DIR=~/.platformio /tmp/pio-venv/bin/pio run -e cyd_2432s028`
   and `tests/host/sim/sim_rounds.sh` (the full-surface pass). Add sim
   assertions for the new screen's integration points (the A-series
   checks in `sim_main.cpp` are the model). Flip the tile's `state` from
   `"planned"` to `"working"` only when the screen works end-to-end —
   status honesty per `docs/FEATURE-COMPLETENESS.md`. One local commit
   per feature (or per coherent slice), message naming the area and the
   upstream winner. **No GitHub push** (standing hold).

## 5. Merge / conflict rules

- **Disjoint by construction:** two lanes' commits touch disjoint file
  sets (their own `src/features/<area>/`, their own docs). Such merges
  are always clean; resolve by taking both sides, never by rewriting the
  other lane's code.
- **The only shared-file edits a lane may make** are single-line and
  append/delete-shaped: one line removed from `kCoreTiles` (§4.5), one
  source line added to `build_sim.sh` (§4.6), one stub added to
  `stubs.cpp`. If two lanes collide on one of these, the fix is mechanical:
  keep both lines. Never restructure a shared file from a feature lane.
- **`feature_registry.h` is interface, not implementation.** Changing a
  struct means every lane recompiles against it — it happens in a
  dedicated core commit, alone, with both gates green, and lanes rebase
  onto it. No lane changes it as a side effect of feature work.
- **Tile `order` collisions** (two lanes picking the same value) are
  resolved against `NAVIGATION-ASSIGNMENTS.md`, not by preference: the
  assignment index wins, the other lane renumbers its own tile.
- **Duplicate `ScreenDef::id` or `SettingDef::key`** is a spec bug:
  `feature_screen()` returns the first registered match. First lane to
  land keeps the id; the second renames in its own files.
- A lane that finds it "needs" to edit `ui.cpp` beyond §4.5 stops and
  escalates to the UI-core owner: the answer is a registry extension or a
  helper extraction, landed as its own core commit first.

## 6. Worked example — the shape a lane ships

`camera_census` is a genuine original, so its core
(`build_onvif_probe` / `parse_onvif_response`) is ours; for a ported
feature the same slot is filled by the winner's sources instead (§0,
§4 step 2). Either way the lane adds one adapter file,
`src/features/<area>/<area>_module.cpp`, containing the screen slot +
builder + tile callback and the module record:

```cpp
static const FeatureTile kTiles[] = {
    {"Camera Census", "working", camera_tile_cb, false, FEATURE_GRID_RED, 20},
};
static const ScreenDef kScreens[] = {
    {"camera_census", &scr_camera, build_camera_screen},
};
static const FeatureModule kCameraCensusModule = {
    "camera_census", kTiles, CTF_ARRAY_LEN(kTiles),
    kScreens, CTF_ARRAY_LEN(kScreens),
    nullptr, 0, nullptr, 0, nullptr, 0,
};
CTF_REGISTER_MODULE(kCameraCensusModule);
```

…plus deleting the `"Camera Census", "planned", …` line from `kCoreTiles`
(order 20 matches, so the tile keeps its grid slot) and adding the new TU
to `build_sim.sh`. Nothing else in the tree changes.
