#!/usr/bin/env bash
# Host tests for Wave 2-C four locked connections (FA-1/FA-2/FA-4).
# Optional Lane 1B overlay: if wt-obs-record (or an in-tree platform/)
# is present, the obs-adapter conversion is also compiled+checked.
set -euo pipefail
cd "$(dirname "$0")"
REPO=$(cd ../.. && pwd)
OUT="${W2C_TEST_OUT:-/tmp/ctf-w2c-tests}"; mkdir -p "$OUT"
SRCS=(
  "$REPO/tests/host/four_connections_tests.cpp"
  "$REPO/src/features/dashboard/dash_packs.cpp"
  "$REPO/src/features/dashboard/dash_agent_labels.cpp"
  "$REPO/src/features/dashboard/dash_bugreport.cpp"
  "$REPO/src/features/dashboard/dash_export.cpp"
  "$REPO/src/features/dashboard/dash_redact.cpp"
  "$REPO/src/features/dashboard/dash_corpus.cpp"
  "$REPO/src/features/dashboard/dash_log.cpp"
  "$REPO/src/features/tools/tools_files.cpp"
  "$REPO/src/features/tools/tools_storage.cpp"
  "$REPO/src/features/tools/ctf_crypto.cpp"
)
EXTRA_INC=()
OBS_SRC=""
for cand in "$REPO/src/features/platform/observation_record.cpp" \
            "$REPO/../wt-obs-record/src/features/platform/observation_record.cpp" \
            "$HOME/workspace/esp32-firmware-project/wt-obs-record/src/features/platform/observation_record.cpp"; do
  if [ -f "$cand" ]; then OBS_SRC="$cand"; break; fi
done
if [ -n "$OBS_SRC" ]; then
  OBS_DIR=$(dirname "$OBS_SRC")
  # Overlay include tree: symlink the Lane 1B platform headers + log_store.
  mkdir -p "$OUT/overlay/features/platform" "$OUT/overlay/features/tools" "$OUT/overlay/features/dashboard"
  cp "$OBS_DIR"/observation_record.h "$OBS_DIR"/log_store.h "$OUT/overlay/features/platform/" 2>/dev/null || true
  cp "$REPO/src/features/dashboard/dash_agent_labels_obs.h" "$OUT/overlay/features/dashboard/" 2>/dev/null || true
  cat > "$OUT/obs_adapter_check.cpp" <<'EOF'
#include "features/dashboard/dash_agent_labels_obs.h"
#include <cstdio>
int main(){ ctf::dash::AgentRunLabel l; l.run_id="r1"; l.sequence_ref="s:1"; l.checkpoint_ref="cp1"; l.det_class=2;
  l.ground_truth=ctf::dash::AgentGroundTruth::kConfirmed; auto r=ctf::dash::obs_from_agent_label(l);
  bool ok = r.corpus==ctf::ObsCorpus::kSentryLabel && r.outcome==ctf::ObsOutcome::kConfirmed && r.label.find("CONFIRMED")!=std::string::npos;
  l.ground_truth=ctf::dash::AgentGroundTruth::kFalseAlarm; auto r2=ctf::dash::obs_from_agent_label(l);
  ok = ok && r2.label.find("FALSE_ALARM")!=std::string::npos;
  std::printf("obs_adapter_check: %s\n", ok?"PASS":"FAIL"); return ok?0:1; }
EOF
  EXTRA_INC=(-I"$OUT/overlay")
fi
g++ -O1 -g -std=c++17 -Wall -Wextra -Wno-unused-parameter \
  -fsanitize=address,undefined -fno-sanitize-recover=all \
  -I"$REPO/src" -I"$REPO/include" -DBOARD_CYD_2432S028=1 \
  "${SRCS[@]}" -o "$OUT/four_connections_tests"
(cd "$REPO" && "$OUT/four_connections_tests")
if [ -n "$OBS_SRC" ]; then
  OBS_DIR=$(dirname "$OBS_SRC")
  g++ -O1 -g -std=c++17 -Wall -Wextra -Wno-unused-parameter \
    -fsanitize=address,undefined -fno-sanitize-recover=all \
    -I"$OUT/overlay" -I"$REPO/src" -I"$REPO/include" -DBOARD_CYD_2432S028=1 \
    "$OUT/obs_adapter_check.cpp" "$OBS_SRC" "$OBS_DIR/log_store.cpp" \
    "$REPO/src/features/dashboard/dash_agent_labels.cpp" \
    "$REPO/src/features/tools/tools_storage.cpp" \
    "$REPO/src/features/tools/tools_gps.cpp" \
    "$REPO/src/features/tools/ctf_crypto.cpp" \
    -o "$OUT/obs_adapter_check" && "$OUT/obs_adapter_check"
else
  echo "obs adapter check SKIPPED: Lane 1B observation_record not found (integration-owed)"
fi
