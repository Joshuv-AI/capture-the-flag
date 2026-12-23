# ESM Daughterboard — receive-only FPGA front end for Echo Guard

**Status: specced Dec 23, 2026.** Origin: Joshua's push to take Echo Guard
further with an FPGA + RF front end on a daughterboard, ESP32 as the face.
The creative version of that idea that this project builds is the
**receive-only** one — an ESM (electronic support measures) board. There
is deliberately **no DAC and no transmit chain on this board**: nothing
to add later, nothing to "unlock." What it hears, it analyzes; it cannot
answer back.

## What it is

A daughterboard that turns the handheld into a real pulse-analysis
instrument:

- **RF front end (receive-only):** preselector + downconversion into a
  sampling band, honest about range — a board in this class covers
  VHF/UHF/L-band-class emitters directly; higher radar bands are a
  front-end variant question, stated in the matrix when real.
- **ADC:** ~125 MSPS-class 12-bit sampling — enough for pulse work, not
  a laboratory oscilloscope, and labeled that way.
- **FPGA (ECP5-class, open toolchain):** the real-time work the ESP32
  can't do — pulse detection and **pulse descriptor words**: time of
  arrival, pulse width, frequency estimate, amplitude, per pulse, at
  line rate.
- **ESP32:** UI, classification, logging, mesh — the face, exactly as in
  every other adapter design.

## What it buys Echo Guard

1. **PRI analysis:** pulse-repetition-interval patterns (fixed, jittered,
   staggered) measured, not guessed — the fingerprint that tells one
   emitter class from another.
2. **Emitter library matching:** descriptor patterns matched against the
   definition packs — "this pulse train looks like X" with the evidence
   shown.
3. **Replay/meaconing analytics at RF level:** a rebroadcast signal
   carries its round trip in its timing; descriptor-level timing is
   where that shows.
4. **A real lab bench for Replay Lab:** our own signal generator, our
   own board, shielded bench — the Red self-tests get an instrument
   worthy of them.

## The line, in the design itself

DRFM's defining half is the retransmit — capture, store, *send back
doctored*. This board omits that half physically. Detection,
classification, and countermeasure analytics get the full creative
treatment; the deception transmitter is not a feature of this project,
on any board, in any revision. That is a design decision, recorded
here so it survives revisions.
