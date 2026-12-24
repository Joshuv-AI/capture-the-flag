#!/usr/bin/env bash
# Host tests for Lane 3 (USB companion dashboard). See
# tests/host/dashboard_tests.cpp. Exit code = failures.
set -euo pipefail
cd "$(dirname "$0")"
REPO=$(cd ../.. && pwd)
OUT="${DASH_TEST_OUT:-/tmp/ctf-dash-tests}"
mkdir -p "$OUT"
g++ -O1 -g -std=c++17 -Wall -Wextra -Wno-unused-parameter \
    -fsanitize=address,undefined -fno-sanitize-recover=all \
    -I"$REPO/src" -I"$REPO/include" -DBOARD_CYD_2432S028=1 \
    "$REPO/tests/host/dashboard_tests.cpp" \
    "$REPO/src/features/dashboard/dash_log.cpp" \
    "$REPO/src/features/dashboard/dash_logic.cpp" \
    "$REPO/src/features/dashboard/dash_redact.cpp" \
    "$REPO/src/features/dashboard/dash_export.cpp" \
    "$REPO/src/features/dashboard/dash_corpus.cpp" \
    "$REPO/src/features/dashboard/dash_tuning.cpp" \
    "$REPO/src/features/dashboard/dash_agent.cpp" \
    "$REPO/src/features/tools/tools_storage.cpp" \
    "$REPO/src/features/tools/tools_scripts.cpp" \
    "$REPO/src/features/dashboard/dash_update.cpp" \
    "$REPO/src/features/platform/observation_record.cpp" \
    "$REPO/src/features/platform/log_store.cpp" \
    "$REPO/src/features/tools/tools_gps.cpp" \
    "$REPO/src/features/dashboard/dash_api.cpp" \
    "$REPO/src/features/dashboard/dash_packs.cpp" \
    "$REPO/src/features/dashboard/dash_agent_labels.cpp" \
    "$REPO/src/features/dashboard/dash_bugreport.cpp" \
    "$REPO/src/features/dashboard/dash_firstrun.cpp" \
    "$REPO/src/features/platform/first_run.cpp" \
    "$REPO/src/features/tools/tools_files.cpp" \
    "$REPO/src/features/dashboard/dash_http.cpp" \
    "$REPO/src/features/dashboard/dash_server.cpp" \
    "$REPO/src/features/dashboard/dash_transport.cpp" \
    "$REPO/src/features/dashboard/dash_qr.cpp" \
    "$REPO/src/features/dashboard/dash_clock.cpp" \
    "$REPO/src/features/tools/ctf_crypto.cpp" \
    -o "$OUT/dashboard_tests"
"$OUT/dashboard_tests"

# MCP wrapper over the agent contract (tools/agent_mcp.py) against a
# fake device implementing the same contract.
python3 "$REPO/tools/test_agent_mcp.py"

# The generated asset header must be in sync with its source page.
python3 "$REPO/tools/gen_dash_assets.py" > "$OUT/gen.log"
cp "$REPO/src/features/dashboard/dash_assets.h" "$OUT/before.h"
python3 "$REPO/tools/gen_dash_assets.py" > /dev/null
cmp "$OUT/before.h" "$REPO/src/features/dashboard/dash_assets.h"
echo "dashboard assets in sync"
