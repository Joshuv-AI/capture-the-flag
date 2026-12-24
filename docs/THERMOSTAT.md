# Thermostat — M680 Census + M681 Control (code lane, Dec 24, 2026)

Built on `lane/thermostat-code` off `lane/merge-staging` @ 967ff5e.
Spec: `docs/ADOPTION-BRIEFS-2026-12-24.md` thermostat+garage code-prep
brief on `lane/thermostat-garage-prep` @ 6c4970a; the M680/M681 rows
in `docs/PARITY-MATRIX.md` and their Home homes in
`docs/NAVIGATION-ASSIGNMENTS.md` live on that prep branch and merge
from there — this lane does not duplicate them.

## What exists

| File | Layer |
|---|---|
| `src/features/thermostat/thermostat_census.{h,cpp}` | M680 engine (LVGL-free): 4-class classification, census store, snapshot diff, adapter gates |
| `src/features/thermostat/thermostat_log.{h,cpp}` | Census-diff logging via the platform LogStore seam (`ctf::LogStore`, detailed tier) |
| `src/features/thermostat/thermostat_control.{h,cpp}` | M681 engine (LVGL-free): per-channel command builders + `thermostat_control_apply()` with scope/gate/credential/bounds checks and read-back verification |
| `src/features/thermostat/thermostat_module.cpp` | The only LVGL file: registry adapter, one "thermostat" screen, Blue + Red tiles |
| `tests/host/thermostat_tests.cpp` + `run_thermostat_tests.sh` | Host tests (ASan/UBSan): 110 checks, 0 fails at build time |

## M680 classes (all code-read in the pool)

1. **HomeKit** — HAP accessory with Thermostat service 0x004A and its
   full required characteristic set (aiohomekit model). Unpaired
   census = presence + service model only.
2. **Venstar ColorTouch** — the local API surface is the fingerprint:
   `/query/info` answered (venstar_colortouch model).
3. **Zigbee** — ZCL Thermostat cluster 0x0201 tell (zigpy hvac.py).
   Adapter-gated: grayed, "needs an 802.15.4 sensor".
4. **BACnet** — Who-Is + Device-object read (bacnet-stack apps).
   "Thermostat" claimed only where the device's own object list says
   so; other BACnet devices record as building devices with
   `thermostat_claimed=false`. BACnet/IP = LAN; MS/TP adapter-gated:
   grayed, "needs a serial building-bus sensor".

Records carry type, make/model where the signals honestly support it,
identifiers (firmware / BACnet device instance), section (home vs
commercial/building), first/last seen. Diffs log through LogStore in
the M54/M55 pattern.

## M681 channels (own thermostats only, read-back verified)

1. **Venstar local REST** — POST `/control`; the pooled model's legal
   operations enforced (fan alone; heattemp+cooltemp together; mode
   writes carry both setpoints; auto-mode setpoint-delta rule).
2. **HomeKit HAP** — writes on Thermostat-service characteristics
   (0x0033 mode, 0x0035 target temperature, 0x0012/0x000D auto
   thresholds). Pair-once seam; single-controller + no-scheduling
   limits stated by `thermostat_hap_limits_text()` and shown on the
   screen. The Thermostat service publishes no fan characteristic in
   the pooled model, so fan on this channel is refused
   (`TC_ERR_UNSUPPORTED_ON_CHANNEL`), never faked.
3. **Zigbee ZCL 0x0201** — attribute writes 0x0011/0x0012 (int16
   centi-°C) + system_mode 0x001C (enum8), own network/key only,
   adapter-gated.
4. **BACnet WriteProperty** — target object/property must have been
   read live from that device first (`BacnetReadProof`); no blind
   writes. MS/TP adapter-gated.

Every write is read back; a disagreeing read-back returns
`TC_FAILED_READBACK` and is never shown applied. Bounds come from the
device (`ThermDeviceInfo.bounds_known`); nothing is hard-coded.

## NOT built, named

Nest SDM API, Ecobee vendor cloud API, Honeywell/Resideo Lyric cloud
API (reference-only — no cloud path ships); Heatcraft intelliGen,
KE2 Therm (docs-only); Radio Thermostat local HTTP (not pooled).
All return `TC_ERR_NOT_BUILT` via `thermostat_not_built()`.

## Integration step (noted, not done here)

Nav target: Blue → Home → Thermostat (M680) and Red → Home →
Thermostat (M681), one screen with home + building sections. The
Home category grids are being built by the sibling nav lane and are
not on this base, so the tiles register in the family locations that
exist here (Blue grid order 120, Red grid order 120) and rewire to
the Home grids when that lane lands — same pattern as the lighting
lane. Platform glue still owed at integration: binding the transport
seam to real sockets/radios, feeding census observations from the
M149/M282 + M74/M527 machinery, and the LogStore instance hookup.
