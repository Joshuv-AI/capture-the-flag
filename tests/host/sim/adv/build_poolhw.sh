#!/usr/bin/env bash
# Build the pool high-water demo: real ui.cpp + polite stubs, with
# LVGL allocations routed through the hw_track wrappers via the
# sim-only config in poolhw/ (prepended to the include path so its
# lv_conf.h wins, same mechanism as ../build_sim.sh's SIM_CONF_DIR).
# Output: ${POOLHW_OUT:-/tmp/ctf-sim-poolhw}/poolhw_demo
set -euo pipefail
cd "$(dirname "$0")"
ADV_DIR="$PWD"
SIM_DIR=$(cd .. && pwd)
REPO=$(cd ../../../.. && pwd)
LVGL="$REPO/.pio/libdeps/cyd_2432s028/lvgl"
OUT="${POOLHW_OUT:-/tmp/ctf-sim-poolhw}"
CONF_DIR="$ADV_DIR/poolhw"
mkdir -p "$OUT/obj"
export SIM_REPO="$REPO" SIM_LVGL="$LVGL" SIM_DIR="$SIM_DIR" SIM_OUT="$OUT" SIM_CONF_DIR="$CONF_DIR" SIM_ADV_DIR="$ADV_DIR"

if [ ! -d "$LVGL/src" ]; then
    echo "LVGL not found at $LVGL — run a PlatformIO build first (pio run) to populate libdeps." >&2
    exit 2
fi

python3 - <<'PYEOF'
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

repo, lvgl, sim, out = (os.environ[k] for k in ("SIM_REPO", "SIM_LVGL", "SIM_DIR", "SIM_OUT"))
conf_dir = os.environ["SIM_CONF_DIR"]
conf = [f"-I{conf_dir}", "-DLV_CONF_INCLUDE_SIMPLE", '-DLV_ASSERT_HANDLER_INCLUDE="sim_assert.h"',
        f"-I{repo}/include", f"-I{lvgl}", f"-I{sim}", f"-I{os.environ['SIM_ADV_DIR']}"]
san = ["-fsanitize=address,undefined", "-fno-sanitize-recover=all"]
lib = os.path.join(out, "liblvgl.a")

srcs = []
for root, _dirs, files in os.walk(os.path.join(lvgl, "src")):
    for f in files:
        if f.endswith(".c"):
            srcs.append(os.path.join(root, f))

def obj_for(src):
    return os.path.join(out, "obj", hashlib.md5(src.encode()).hexdigest()[:16] + ".o")

hdr_deps = [os.path.join(sim, "sim_assert.h"), os.path.join(conf_dir, "lv_conf.h")]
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

echo "building poolhw_demo..."
g++ -O1 -g -std=gnu++17 -Wall -Wextra -Wno-unused-parameter \
    -I"$CONF_DIR" \
    -DLV_CONF_INCLUDE_SIMPLE \
    "-DLV_ASSERT_HANDLER_INCLUDE=\"sim_assert.h\"" \
    -I"$REPO/include" -I"$LVGL" -I"$SIM_DIR" -I"$ADV_DIR" -I"$REPO/src" \
    -DBOARD_CYD_2432S028=1 \
    -fsanitize=address,undefined -fno-sanitize-recover=all \
    "$ADV_DIR/poolhw_demo.cpp" \
    "$ADV_DIR/hw_track.cpp" \
    "$SIM_DIR/stubs.cpp" \
    "$REPO/src/app/ui.cpp" \
    "$REPO/src/app/hold_confirm.cpp" \
    "$REPO/src/features/atm_wall.cpp" \
    "$OUT/liblvgl.a" -lm \
    -o "$OUT/poolhw_demo"
echo "built: $OUT/poolhw_demo"
