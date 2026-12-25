#!/usr/bin/env bash
# Build the LVGL host simulation: the project's real UI sources against
# the vendored LVGL from the PlatformIO libdeps (the exact copy the
# device build resolved), headless, ASan/UBSan.
#
# Output: ${SIM_OUT:-/tmp/ctf-sim}/ui_sim  (LVGL objects cached in
# $SIM_OUT/obj; delete $SIM_OUT to force a full rebuild.)
set -euo pipefail
cd "$(dirname "$0")"
SIM_DIR="$PWD"
REPO=$(cd ../../.. && pwd)
LVGL="$REPO/.pio/libdeps/cyd_2432s028/lvgl"
OUT="${SIM_OUT:-/tmp/ctf-sim}"
mkdir -p "$OUT/obj"
export SIM_REPO="$REPO" SIM_LVGL="$LVGL" SIM_DIR="$SIM_DIR" SIM_OUT="$OUT"
# Optional diagnostic config override: SIM_CONF_DIR names a directory
# holding an alternate lv_conf.h which is prepended to the include path
# so it wins over the product config. Measurement builds only (see
# pool256/) — the default build always uses include/lv_conf.h verbatim.
export SIM_CONF_DIR="${SIM_CONF_DIR:-}"

if [ ! -d "$LVGL/src" ]; then
    echo "LVGL not found at $LVGL — run a PlatformIO build first (pio run) to populate libdeps." >&2
    exit 2
fi

python3 - <<'PYEOF'
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

repo, lvgl, sim, out = (os.environ[k] for k in ("SIM_REPO", "SIM_LVGL", "SIM_DIR", "SIM_OUT"))
conf = ["-DLV_CONF_INCLUDE_SIMPLE", '-DLV_ASSERT_HANDLER_INCLUDE="sim_assert.h"',
        f"-I{repo}/include", f"-I{lvgl}", f"-I{sim}"]
conf_dir = os.environ.get("SIM_CONF_DIR", "")
if conf_dir:
    conf.insert(0, f"-I{conf_dir}")
san = ["-fsanitize=address,undefined", "-fno-sanitize-recover=all"]
lib = os.path.join(out, "liblvgl.a")

srcs = []
for root, _dirs, files in os.walk(os.path.join(lvgl, "src")):
    for f in files:
        if f.endswith(".c"):
            srcs.append(os.path.join(root, f))

def obj_for(src):
    return os.path.join(out, "obj", hashlib.md5(src.encode()).hexdigest()[:16] + ".o")

hdr_deps = [os.path.join(sim, "sim_assert.h"), os.path.join(repo, "include", "lv_conf.h")]
if conf_dir:
    hdr_deps.append(os.path.join(conf_dir, "lv_conf.h"))
hdr_mtime = max(os.path.getmtime(h) for h in hdr_deps)
stale = [s for s in srcs
         if not os.path.exists(obj_for(s))
         or os.path.getmtime(obj_for(s)) < max(os.path.getmtime(s), hdr_mtime)
         or (os.path.exists(lib) and os.path.getmtime(lib) < os.path.getmtime(s))]
if stale or not os.path.exists(lib):
    print(f"compiling {len(stale)} LVGL objects (of {len(srcs)})...")
    def build(src):
        cmd = ["gcc", "-O1", "-g", "-std=gnu99", "-w", *conf, *san, "-c", src, "-o", obj_for(src)]
        r = subprocess.run(cmd, capture_output=True, text=True)
        return src, r
    with ThreadPoolExecutor(max_workers=3) as ex:
        for src, r in ex.map(build, stale):
            if r.returncode != 0:
                print("LVGL compile failed:", src)
                print(r.stderr[-3000:])
                sys.exit(1)
    objs = [obj_for(s) for s in srcs]
    if os.path.exists(lib):
        os.unlink(lib)
    subprocess.run(["ar", "rcs", lib, *objs], check=True)
    print("LVGL library built:", lib)
else:
    print("LVGL library up to date")
PYEOF

# Testing lane (Dec 24, 2026): the source list below includes the
# dashboard module + connect-screen chain (dashboard_module.cpp,
# dash_connect_screen.cpp and its deps). Without them screen
# "dash_connect" never registered in the sim and the FA-T16 connect
# screen (QR + printed URL) had no UI coverage at all.
echo "building ui_sim..."
CONFDIR_FLAGS=()
[ -n "${SIM_CONF_DIR:-}" ] && CONFDIR_FLAGS=(-I"$SIM_CONF_DIR")
g++ -O1 -g -std=gnu++17 -Wall -Wextra -Wno-unused-parameter \
    -DLV_CONF_INCLUDE_SIMPLE \
    "-DLV_ASSERT_HANDLER_INCLUDE=\"sim_assert.h\"" \
    "${CONFDIR_FLAGS[@]}" \
    -I"$REPO/include" -I"$LVGL" -I"$SIM_DIR" -I"$REPO/src" -I"$REPO/src/features" \
    -DBOARD_CYD_2432S028=1 \
    -DCTF_HOST_TEST=1 \
    -fsanitize=address,undefined -fno-sanitize-recover=all \
    "$SIM_DIR/sim_main.cpp" \
    "$SIM_DIR/stubs.cpp" \
    "$SIM_DIR/scan_stubs.cpp" \
    "$REPO/src/app/ui.cpp" \
    "$REPO/src/app/alert_bind.cpp" \
    "$REPO/src/app/ui_style.cpp" \
    "$REPO/src/app/shell_screens.cpp" \
    "$REPO/src/app/feature_registry.cpp" \
    "$REPO/src/app/hold_confirm.cpp" \
    "$REPO/src/core/feed_format.cpp" \
    "$REPO/src/core/baseline.cpp" \
    "$REPO/src/features/atm_wall.cpp" \
    "$REPO/src/features/atm_wall_screen.cpp" \
    "$REPO/src/features/fpv_watch_screen.cpp" \
    "$REPO/src/features/blue/alert_io.cpp" \
    "$REPO/src/features/led/led_service.cpp" \
    "$REPO/src/features/led/led_module.cpp" \
    "$REPO/src/features/blue/attack.cpp" \
    "$REPO/src/features/blue/baseline.cpp" \
    "$REPO/src/features/blue/blue_module.cpp" \
    "$REPO/src/features/blue/csi.cpp" \
    "$REPO/src/features/blue/detect.cpp" \
    "$REPO/src/features/blue/door_census.cpp" \
    "$REPO/src/features/blue/echo_guard.cpp" \
    "$REPO/src/features/blue/grid_down.cpp" \
    "$REPO/src/features/blue/locate.cpp" \
    "$REPO/src/features/blue/observe.cpp" \
    "$REPO/src/features/blue/outage.cpp" \
    "$REPO/src/features/blue/sentry.cpp" \
    "$REPO/src/features/blue/spectrum.cpp" \
    "$REPO/src/features/blue/sweeps.cpp" \
    "$REPO/src/features/blue/wardrive.cpp" \
    "$REPO/src/features/home/home_nav.cpp" \
    "$REPO/src/features/blue/pos_census.cpp" \
    "$REPO/src/features/blue/pos_census_log.cpp" \
    "$REPO/src/features/blue/sentry_layer.cpp" \
    "$REPO/src/features/blue/sentry_packs.cpp" \
    "$REPO/src/features/blue/sentry_observe_record.cpp" \
    "$REPO/src/features/blue/sentry_forward.cpp" \
    "$REPO/src/features/blue/notify.cpp" \
    "$REPO/src/features/blue/noise_floor.cpp" \
    "$REPO/src/features/dashboard/dash_export.cpp" \
    "$REPO/src/features/dashboard/dash_log.cpp" \
    "$REPO/src/features/platform/log_store.cpp" \
    "$REPO/src/features/platform/observation_record.cpp" \
    "$REPO/src/features/platform/first_run.cpp" \
    "$REPO/src/app/first_run_screens.cpp" \
    "$REPO/src/features/dashboard/dash_update.cpp" \
    "$REPO/src/features/dashboard/dash_logic.cpp" \
    "$REPO/src/features/dashboard/dashboard_module.cpp" \
    "$REPO/src/features/dashboard/dash_connect_screen.cpp" \
    "$REPO/src/features/dashboard/dash_qr.cpp" \
    "$REPO/src/features/dashboard/dash_transport.cpp" \
    "$REPO/src/features/dashboard/dash_server.cpp" \
    "$REPO/src/features/dashboard/dash_http.cpp" \
    "$REPO/src/features/dashboard/dash_api.cpp" \
    "$REPO/src/features/dashboard/dash_agent.cpp" \
    "$REPO/src/features/dashboard/dash_tuning.cpp" \
    "$REPO/src/features/dashboard/dash_redact.cpp" \
    "$REPO/src/features/dashboard/dash_corpus.cpp" \
    "$REPO/src/features/dashboard/dash_packs.cpp" \
    "$REPO/src/features/dashboard/dash_agent_labels.cpp" \
    "$REPO/src/features/dashboard/dash_bugreport.cpp" \
    "$REPO/src/features/dashboard/dash_firstrun.cpp" \
    "$REPO/src/features/dashboard/dash_clock.cpp" \
    "$REPO/src/features/lighting/lighting_census.cpp" \
    "$REPO/src/features/lighting/lighting_control.cpp" \
    "$REPO/src/features/lighting/lighting_module.cpp" \
    "$REPO/src/features/fridge/fridge_common.cpp" \
    "$REPO/src/features/fridge/fridge_modbus.cpp" \
    "$REPO/src/features/fridge/fridge_residential.cpp" \
    "$REPO/src/features/fridge/fridge_supervisor.cpp" \
    "$REPO/src/features/fridge/fridge_module.cpp" \
    "$REPO/src/features/thermostat/thermostat_census.cpp" \
    "$REPO/src/features/thermostat/thermostat_control.cpp" \
    "$REPO/src/features/thermostat/thermostat_log.cpp" \
    "$REPO/src/features/thermostat/thermostat_module.cpp" \
    "$REPO/src/features/garage/garage_control.cpp" \
    "$REPO/src/features/garage/garage_module.cpp" \
    "$REPO/src/features/blue/cellular_detect.cpp" \
    "$REPO/src/features/blue/sentry_detect.cpp" \
    "$REPO/src/features/blue/sentry_evidence.cpp" \
    "$REPO/src/features/tools/node_link.cpp" \
    "$REPO/src/features/red/lidar_map.cpp" \
    "$REPO/src/features/red/companion_radio.cpp" \
    "$REPO/src/features/red/beacon_response.cpp" \
    "$REPO/src/features/red/evil_enterprise.cpp" \
    "$REPO/src/features/red/wired_eth.cpp" \
    "$REPO/src/features/partl_module.cpp" \
    "$REPO/src/features/partl_obs.cpp" \
    "$REPO/src/features/home/home_module.cpp" \
    "$REPO/src/features/scan/fingerprints.cpp" \
    "$REPO/src/features/scan/subghz_bands.cpp" \
    "$REPO/src/features/scan/scan_module.cpp" \
    "$REPO/src/features/camera_census.cpp" \
    "$REPO/src/features/red/camera_census_module.cpp" \
    "$REPO/src/features/red/selftests.cpp" \
    "$REPO/src/features/red/rf_toolkit.cpp" \
    "$REPO/src/features/red/nfc_tools.cpp" \
    "$REPO/src/features/red/ir_tools.cpp" \
    "$REPO/src/features/red/redrf_module.cpp" \
    "$REPO/src/features/red/ble_attacks.cpp" \
    "$REPO/src/features/red/redble_module.cpp" \
    "$REPO/src/features/red/wifi_frames.cpp" \
    "$REPO/src/features/red/wifi_attacks.cpp" \
    "$REPO/src/features/red/escpos.cpp" \
    "$REPO/src/features/red/atg.cpp" \
    "$REPO/src/features/red/banner.cpp" \
    "$REPO/src/features/red/redpos_module.cpp" \
    "$REPO/src/features/red/esl_write.cpp" \
    "$REPO/src/features/red/ctfcap.cpp" \
    "$REPO/src/features/red/subghz_codec.cpp" \
    "$REPO/src/features/acquire.cpp" \
"$REPO/src/features/red/redwifi_capture_module.cpp" \
"$REPO/src/features/red/redextras_module.cpp" \
    "$REPO/src/features/red/redwifi_module.cpp" \
    "$REPO/src/features/red/lan_attacks.cpp" \
    "$REPO/src/features/red/redlan_module.cpp" \
    "$REPO/src/features/tools/tools_module.cpp" \
    "$REPO/src/features/tools/ctf_crypto.cpp" \
    "$REPO/src/features/tools/ctf_hashes.cpp" \
    "$REPO/src/features/tools/tools_storage.cpp" \
    "$REPO/src/features/tools/tools_identity.cpp" \
    "$REPO/src/features/tools/tools_report.cpp" \
    "$REPO/src/features/tools/tools_files.cpp" \
    "$REPO/src/features/tools/tools_intel.cpp" \
    "$REPO/src/features/tools/tools_gps.cpp" \
    "$REPO/src/features/tools/tools_mesh_bus.cpp" \
    "$REPO/src/features/tools/tools_scripts.cpp" \
    "$REPO/src/features/tools/tools_residual.cpp" \
    "$REPO/src/features/partm/partm_common.cpp" \
    "$REPO/src/features/partm/lfrfid.cpp" \
    "$REPO/src/features/partm/nfc_parity.cpp" \
    "$REPO/src/features/partm/subghz_parity.cpp" \
    "$REPO/src/features/partm/keys_misc.cpp" \
    "$REPO/src/features/partm/apps_parity.cpp" \
    "$REPO/src/features/partm/partm_module.cpp" \
    "$REPO/src/features/upgrades/upgrades.cpp" \
    "$REPO/src/features/upgrades/upgrades_module.cpp" \
    "$OUT/liblvgl.a" -lm \
    -o "$OUT/ui_sim"
echo "built: $OUT/ui_sim"
