# UI Reel Notes — from Joshua's Instagram "AI" saved collection
Pulled Dec 22, 2026. Collection: 170 items listed, 152 retrieved/read. Window: last ~3 weeks (posts dated Dec 1–22, 2026, plus one Nov 29 borderline kept and flagged).
Filter rule (Joshua): this firmware runs on a small ESP32 touchscreen (CYD class: 240×320, resistive touch, no mouse/hover/cursor, tight CPU/RAM, LVGL) — NOT a webpage. Every idea below is judged against that.

## The reels found (the "tell your agent / AI UI" cluster)
1. @theecommguy, Dec 22 — 10 loading states so people don't bounce. https://www.instagram.com/reel/DhROXkSNxSZ/
2. @theecommguy, Dec 15 — 10 high-craft micro-interactions AI won't do unless you ask (Pt 1). https://www.instagram.com/reel/Dg_YniKNg2k/
3. @theecommguy, Dec 16 — 10 high-craft transitions AI won't do unless you ask (Pt 2). https://www.instagram.com/reel/DhB18uut7Kn/
4. @charles.unemployed, Dec 8 — 20 signs a design is AI slop. https://www.instagram.com/reel/DgslyvPszKp/
5. @shortsbycode, Dec 22 — stop prompting "make it realistic," name the 12 specific techniques instead. https://www.instagram.com/reel/DhRIGUrO5hi/
6. @verycoolentrepreneur, Dec 18 — #1 thing that breaks vibe-coded apps: agent docstrings justifying quick fixes. https://www.instagram.com/reel/DhHE6M6Aitg/
7. @ariakitjs, Nov 29 (just outside the 3-week window, kept because it's directly usable) — concentric border radius math, "even Claude gets this wrong." https://www.instagram.com/reel/DgVq7kDSK1N/

Everything else in the window was other-project material (models, clipping, SEO, gov contracts, etc.) — not UI/agent-craft, skipped for this project.

## ADOPT — translated to the ESP32 touchscreen

### From the loading-states reel (#1)
- **Streaming results** → detections appear the instant they're found, never wait for a full sweep to finish. (Core to the live feed, already in spec — this is the named pattern for it.)
- **Honest progress** → scan/flash/export shows a real progress value and stage, never a fake spinner.
- **No white flash** → screen changes never flash a blank/white frame; keep the old frame until the new one is drawn. (Also the literal SquatchWatch white-screen failure mode — ours must never do this.)
- **Reserved space** → fixed layout grid; rows, counters and buttons never jump around when values change.
- **Optimistic UI** → tap feedback is instant, even when the underlying action takes a moment.
- **Leave and get notified** → a background scan/export finishes with an alert (beep/buzzer/screen wake) when a high-priority device is found, even if the user is on another screen.
- **Preload the next batch** → pre-render the likely next screen and pre-sort the detection list while the user is still looking at the current one.

### From micro-interactions Pt 1 (#2)
- **Hold-to-confirm** → the big one for us: destructive / Red Team actions start only on a press-and-hold that fills, and drain back if released early. Perfect on resistive touch, prevents pocket-taps.
- **Tap pill glide** → the Blue Team / Red Team mode selector and tab bars use a gliding pill indicator.
- **Button-to-progress** → flash, export, and log-save buttons morph into their own progress bar, then back.
- **Skeleton handoff** → while a sweep starts, placeholder rows shimmer once and morph into real detections — no hard swap, no empty screen.
- **Origin-aware menu (simplified)** → the device detail view expands from the row you tapped, not from screen center.
- **Toggle squash (lightweight version only)** → toggles get a small stretch/settle animation; cheap in LVGL, skip if it costs frame time while scanning.

### From transitions Pt 2 (#3)
- **Text decode** → boot animation and the Red Team header only: letters scramble and resolve. Thematic, cheap, text-only. Not used anywhere else.
- **Number odometer (simplified)** → headline counters (devices found, trackers found) tick/roll into place instead of hard-swapping.
- **Checkmark draw** → success state after a flash, export, or save completes.
- **Delete collapse** → clearing a log entry / detection folds the row away and the list closes the gap.
- **Toast stack (simplified to a queue)** → new high-priority detections surface as a small toast that queues, never a pile of overlapping popups.

### From the AI-slop reel (#4) — anti-pattern checklist, device UI + repo/flasher pages
None of these tells alone is fatal; piling them up is what screams "AI made this." Ban the pile-up in our design review:
- No sparkle icons, no arrows on every button, no pulsing-green-dot cliché, no blurry decorative glows, no "everything in a card," no colored left-border callouts everywhere.
- **No made-up stats, ever** — on the device (fake counts) or in the README (invented user/test numbers). Our numbers are measured or they're absent.
- No generic two-word-sentence copy and filler words ("quiet," "real") in the repo, docs, or on-screen text. Copy says a specific thing or it gets cut.

### From the specificity reel (#5) — process rule for working with agents (us)
Vague asks ("make it look good / realistic") produce generic output. Every UI element in our spec gets named, with parameters — named animations, exact spacing, exact radius, exact timings — the way that reel names its 12 rendering techniques. This file follows that rule.

### From the docstring reel (#6) — code rule for the merged codebase
Agents (including us) do not leave docstring/comment justifications for quick fixes or hotfixes in the merged code — a comment defending a bad pattern teaches the next agent/human that the bad pattern is the standard, and it propagates. Comments stay minimal and only where code is genuinely unclear; bad patterns get fixed, not documented into permanence. Goes in CONTRIBUTING.

### From the concentric radius reel (#7)
Exact rule for every nested card/button in LVGL:
**inner radius = outer radius − border − padding**, floored at half the outer radius; at large separations (≈2× outer radius) the inner element returns to its own radius. Same-radius nested corners are banned — that's the "always looks slightly off" tell.

## DROP — does not survive the device
- Blur-up images, prefetch-on-hover, magnetic buttons, avatar fan-out, drag-lift, velocity tilt, liquid heart, search-expand, carousel depth/blur, dark-mode wipe — all depend on a mouse/cursor/hover, photos, a GPU, or web layout. None exist on a 240×320 resistive-touch ESP32.
- Swipe actions — unreliable on resistive touch at this size; replaced by tap-and-hold (see hold-to-confirm).
- The 12 shader/rendering terms in #5 — 3D-web specific; only its meta-lesson (specificity) transfers.
