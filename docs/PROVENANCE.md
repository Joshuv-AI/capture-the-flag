# Provenance Ledger

Every module in this firmware that derives from an upstream open-source
project is recorded here: what it came from, under what license, and whether
the code was merged (reused under its license) or reimplemented clean
(behavior studied, code written from scratch). No module ships without a row.

Rules (see CONTRIBUTING.md):
- MERGE is allowed only for projects with an open license compatible with
  this project's AGPL-3.0 distribution.
- REIMPLEMENT is the only option for proprietary or license-unverified
  sources — they are inspiration only, and their code is never copied,
  adapted, or paraphrased into this tree.
- Rows are added in the same commit that introduces the module.

| Module | Source project | License | Merge / Reimplement | Notes |
|---|---|---|---|---|
| _(scaffold)_ UI shell, scan core, HAL | Original work, this repo | AGPL-3.0 | — | v0.1 skeleton; no upstream code yet |
| ATM Malware Wall (data pack + UI) | Global ATM Malware Wall, cybercrime-tracker.net (public listing) | Public defensive-research data | Reimplement (data curation) | Family names/dates from the public wall; summaries are original text. Indicators only — no samples, no upstream code. |
