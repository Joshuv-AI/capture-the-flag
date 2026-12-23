# Echo Guard — DRFM & replay countermeasures

**Status: locked feature (Dec 23, 2026).** Origin: Joshua asked to explore
DRFM (Digital Radio Frequency Memory) and its countermeasures as a feature.

## What DRFM is

A DRFM system intercepts a radar's transmitted pulse, digitizes and stores
it, then retransmits it with controlled modifications — delay it and the
radar sees a target at the wrong range; replicate it and the radar sees
targets that don't exist; shift it and velocity readings lie. It is the
core deception technology in modern military electronic warfare, and the
reason real radar design is now as much about *resisting* deception
(ECCM) as about seeing far.

## The honest feasibility line

A true DRFM needs to capture and re-emit signals with gigahertz of
instantaneous bandwidth, nanosecond timing, high-speed ADC/DAC pairs and
an FPGA fabric. **Nothing in this project's hardware class — board or
adapter — does that, and this doc will not pretend otherwise.** An
"ESP32 DRFM" would be a fake feature, and fake features are the one
thing this project refuses to ship.

What survives the honesty filter is the *pattern*: capture → store →
retransmit is exactly how replay attacks work at every scale we operate
in — and there, both the attacks' footprints and the countermeasures are
real, buildable, and currently unshipped by every incumbent.

## The buildable countermeasures

### 1. Mesh Anti-Replay — protect our own house first
Our mesh packets are already signed (Ed25519). Signatures stop forgery,
not replay: a captured valid packet re-sent later is still validly
signed. Echo Guard adds monotonic counters and a timestamp acceptance
window to the mesh protocol; a replayed packet fails the window, is
dropped, and is *logged as an event* — someone near you is recording
your mesh. This is textbook anti-DRFM discipline applied at our scale.

### 2. Meaconing Guard — GPS replay detection
Meaconing is DRFM against GPS: receive genuine satellite signals and
rebroadcast them (usually delayed) so receivers compute a false
position. Signatures a cheap receiver can still catch:
- Every satellite suddenly at near-identical power and delay (one
  rebroadcast source) instead of the natural spread.
- Clock discontinuities — GPS time jumping in ways the RTC rules out.
- Position inconsistent with the learned RF environment (you "moved"
  40 km but the same APs and beacons surround you).
Any two together → meaconing suspected, position marked untrusted in
logs and reports. Extends Grid-Down's GPS Jam/Spoof Watch.

### 3. Replay Watch — sub-GHz / Wi-Fi / BLE
With the CC1101 fitted (and natively on Wi-Fi/BLE), the device
fingerprints legitimate recurring signals at a place — your key fob,
garage remote, beacons. Replay leaves two footprints:
- A **bit-identical static-code frame** transmitted at a time or from a
  geometry (RSSI/bearing) that doesn't match its owner.
- The **same frame twice** inside a window where the legitimate device
  transmits once.
Verdicts come with the fix in plain language: this device uses static
codes — replace with rolling-code; this beacon is unauthenticated —
here is what that means. That is a home-security audit nobody's
handheld currently runs.

### 4. Signal Integrity score
Device detail views gain a live-vs-replayed judgment assembled from the
heuristics above (frame history, geometry consistency, timing
regularity), shown like the posture grades: a word, a reason, no fake
precision.

### 5. EW intel in the definition packs
The intel library gains concept-level entries: how DRFM deception
works, and how real radars resist it — frequency agility, pulse
repetition jitter, sidelobe blanking, monopulse angle tracking,
coherence checks. The point of the library is that the user learns the
actual discipline.

## FPGA note (Dec 23, 2026)
An FPGA changes the compute fabric, not the physics: an FPGA paired
with an ESP32 still needs the wideband RF front end and high-speed
converters in front of it, and the ESP32's role in such a stack would
only ever be the screen and controls. That stack is a laboratory
instrument program, not an adapter — and the offensive deception side
of DRFM is not a feature this project builds, FPGA or not.

## Paired Red counterpart — Replay Lab (Paired-Feature Rule, Dec 23, 2026)
Echo Guard's pair under the standing rule is a Red **self-test** bench:
synthetic replay and spoof attempts generated against the user's own
inventoried devices and our own mesh — behind inventory confirmation
and hold-to-confirm — purely to prove the countermeasures catch them.
It replays *our own* signals at *our own* gear, the same pattern as the
Blind Spot Test. It is not a deception transmitter and never touches
radar or third-party signals.

## What this feature is not
It does not capture, store, or retransmit anyone's radar signals, and
it adds no deception capability of any kind. It detects deception —
including against our own mesh — and teaches the countermeasure side of
a technology that is otherwise locked inside military programs. That
side of the fence is the product.
