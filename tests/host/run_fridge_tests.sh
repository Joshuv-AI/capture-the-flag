#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"; REPO=$(cd ../.. && pwd); OUT="${TMPDIR:-/tmp}/ctf-fridge-tests"; mkdir -p "$OUT"
g++ -O1 -g -std=gnu++17 -Wall -Wextra -Wno-unused-parameter -I"$REPO" -I"$REPO/src" -fsanitize=address,undefined -fno-sanitize-recover=all "$REPO/tests/host/fridge_tests.cpp" "$REPO"/src/features/fridge/fridge_common.cpp "$REPO"/src/features/fridge/fridge_residential.cpp "$REPO"/src/features/fridge/fridge_modbus.cpp "$REPO"/src/features/fridge/fridge_supervisor.cpp -o "$OUT/fridge_tests"
cd "$REPO" && "$OUT/fridge_tests"
