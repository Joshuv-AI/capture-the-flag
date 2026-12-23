# Contributing

## The merge method

This firmware is built by merging the best of the existing open-source ESP32
security ecosystem, plus original work. The method is not optional:

1. **Every feature is accounted for by name.** The feature matrix
   (docs/MERGE-POOL.md, docs/SPEC-LOCKED.md) names every feature of every
   source project. A feature missing from the matrix is a feature we failed
   to account for.
2. **Best implementation wins.** When two projects implement the same
   feature, compare both implementations, then keep the better one or merge
   the best parts of both. Deduplicate: one feature, one menu entry, one
   code path.
3. **Adopt upstream optimizations.** The incumbents' hard-won fixes are the
   point of the merge. Do not rewrite a working upstream approach into a
   worse one for the sake of originality.
4. **Hardware gates are stated, not hidden.** A feature that needs hardware
   a board lacks (CC1101, PN532, 5 GHz radio, native USB) ships on every
   board/module combination that can run it, and the board matrix says so.

## License provenance

- Every merged or reimplemented module gets a row in docs/PROVENANCE.md in
  the same commit: module, source project, license, merge/reimplement.
- This project is AGPL-3.0. Only merge code whose license permits it.
- **Proprietary sources are inspiration only.** If a source is proprietary,
  closed, or its license cannot be verified (see MERGE-POOL.md for the
  current list), you may study its public feature list and behavior. You may
  not copy, adapt, or paraphrase its code — it isn't public anyway — and any
  feature it inspires is designed and written here, from scratch.

## Code rules

- **No docstring justifications for quick fixes.** Do not leave comments
  defending a shortcut, workaround, or known-bad pattern ("temporary fix",
  "good enough for now", a paragraph explaining why the ugly thing is
  acceptable). A comment that justifies a bad pattern teaches the next
  reader that the pattern is the standard. Fix the pattern, or open an
  issue. Comments exist only where code is genuinely unclear without them.
- **No made-up numbers.** UI copy, docs, and commit messages never state
  counts, speeds, or capabilities that were not measured on real hardware.
- **UI specificity.** Every UI element is specified with parameters (size,
  spacing, radius, timing) before it is built — see docs/UI-REEL-NOTES.md.
  Nested-corner radius rule: inner = outer − border − padding, floored at
  half the outer radius.
- **Red Team actions require hold-to-confirm.** No tap-and-fire execution
  paths for offensive or destructive actions.

## Boards

Board support is deliberately narrow (~10 boards, list in progress). Board
#1 is the Cheap Yellow Display (ESP32-2432S028). New boards slot in through
include/boards/ — one header per board, capabilities as flags, and HAL/app
code must gate on capability flags, never on board names.
