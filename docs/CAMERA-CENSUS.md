# Camera Census & Posture — Red Team camera lane

**Status: locked feature (Dec 23, 2026). Discovery core built and tested;
network runner + UI in progress.** Its own Red Team feature, per Joshua's
direction — the offensive mirror of Blue Team's camera detection.

## Why this lane

Camera enumeration and posture auditing is where the community's current
energy is (the same wave that made the anchor reel's detection gadget
spread). Everyone ships camera *detection*; almost nobody ships the full
loop — discover every camera on a network, identify it precisely, grade its
posture, and prove how it fails. That loop is this feature.

## The loop (one flow, per the simplicity directive)

1. **Census.** WS-Discovery (ONVIF) multicast probe + response collection,
   then RTSP/HTTP fingerprint probes per responder. Output per camera:
   IP/MAC, make, model, hardware ID, firmware (where the device reports it),
   ONVIF service URL, stream paths, auth demanded or not.
2. **Posture.** Per-camera checks, graded A–F in plain language:
   unauthenticated RTSP, ONVIF anonymous access, default/unchanged
   credentials (small built-in list, hold-to-confirm, only ever run by the
   owner against an inventory they confirm), stale firmware vs. the
   definition pack, UPnP exposure, cloud-relay (P2P) enabled.
   Planned additions (Dec 23, 2026, from community research — requirements,
   not yet implemented; detection/posture only, read-only checks):
   - **Clock-skew check:** camera clock vs. device time; skew over ~60 s is
     flagged, since it silently breaks ONVIF authentication and timestamps
     (dev.to onvif-scan write-up, CLOCK_SKEW finding).
   - **Unauthenticated device-info exposure check:** whether
     `GetDeviceInformation` (make/model/firmware/serial) answers with no
     credentials at all, reported as an information-disclosure finding
     (dev.to onvif-scan write-up, UNAUTH_INFO_DISCLOSURE finding).
   - **Credentials-tried-once rule:** each credential — owner-supplied, or
     from the small built-in default-check list already specced above — is
     tried exactly once. Never credential-stuff, never retry or expand into
     a dictionary; an inventory tool must never lock the owner out of their
     own cameras (dev.to onvif-scan write-up: "A scanner must never lock you
     out of your own cameras").
3. **Blind Spot Test.** Against an inventoried Wi-Fi camera the user owns:
   brief link drop via the parity-union deauth primitive, timed and logged
   by Overwatch — did it keep recording locally, alert, or go blind?
   Output: seconds of blindness, local-buffer verdict, alert verdict.
4. **Report.** The whole census exports as a signed, plain-language report
   (same pipeline as Blue reports): what was found, what each camera is,
   what to fix first.

## Posture grade rubric — DECIDED Dec 23, 2026 (Lane 6, closes oracle gap #1)

The A–F grade is a pure function of the check outcomes below. No
judgment calls: every check outcome is PASS, FAIL (at a fixed
severity), NOTE (never affects the grade), or NOT CHECKED.

**Check severities (camera):**

| Check | FAIL severity |
|---|---|
| Unauthenticated RTSP (stream needs no password) | **Critical** |
| Default/unchanged credentials accepted | **Critical** |
| ONVIF anonymous access | **Critical** |
| UPnP exposure | Major |
| Unauthenticated device-info exposure (GetDeviceInformation) | Major |
| Stale firmware — 2 or more versions behind the definition pack | Major |
| Stale firmware — exactly 1 version behind | Minor |
| Clock skew > 60 s vs. device time | Minor |
| Cloud-relay (P2P) enabled | Minor |

**The ladder.** Let C = number of Critical FAILs, J = number of Major
FAILs, N = number of Minor FAILs. Evaluate top-down; first match wins:

- **F** — C ≥ 2, or (C = 1 and J ≥ 1), or J ≥ 3.
- **D** — C = 1, or J = 2.
- **C** — J = 1, or N ≥ 3.
- **B** — N = 1 or 2 (and C = J = 0).
- **A** — C = J = N = 0. NOTE findings do not block an A.

**Partial rule.** A check that could not be run (device did not
answer, service absent) is reported NOT CHECKED — never silently
PASS. If any Critical-severity check is NOT CHECKED, the computed
grade is capped at B and displayed with the suffix
"(partial — N checks not run)".

**Worked check against the design record:** screen 19 (Porch Cam)
shows FAIL unauthenticated RTSP (Critical) + FAIL default admin login
(Critical) + firmware 3 versions behind (Major) + PASS no P2P →
C = 2 → **F**. The screen shows F. ✓

The same ladder grades doors; see `DOOR-CENSUS.md` for the door
check severities.

## Implementation state

- `src/features/camera_census.{h,cpp}` — WS-Discovery Probe builder +
  ProbeMatches parser (XAddrs + name/hardware/location scopes).
  **Host-tested Dec 23, 2026:** probe contains the ONVIF
  NetworkVideoTransmitter type; parser extracts address and scopes from a
  representative response and rejects non-device XML.
- Next: UDP multicast runner in the scan core (239.255.255.250:3702),
  RTSP OPTIONS/DESCRIBE prober, posture checks, UI screens 18–19.

## Design screens

- 18 · Camera Census results (docs/screens/screen-18-camera-census.png)
- 19 · Camera Posture detail (docs/screens/screen-19-camera-posture.png)

## Boundaries baked into the design

Posture checks that touch credentials run only from the confirmed inventory
screen, behind hold-to-confirm — the same gate as every Red action — and
under the credentials-tried-once rule above: one attempt per credential, no
stuffing, no dictionary expansion beyond the already-specced small built-in
default-check list. The census itself is passive-standard discovery traffic (the identical probe
the vendors' own apps send); nothing in this lane spoofs, jams, or touches
a camera that hasn't been inventoried by its owner for the active checks.
