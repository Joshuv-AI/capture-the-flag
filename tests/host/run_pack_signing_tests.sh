#!/usr/bin/env bash
# Host tests for DC-2 pack-signing tools (tools/pack_sign +
# tools/pack_verify). Covers the four test additions named in
# SPEC-LOCKED DC-2:
#   1. sign->verify round-trip
#   2. tampered-payload rejection
#   3. non-monotonic version rejection
#   4. unbound-verifier loads nothing
# plus wrong-key rejection and the private-key-in-repo refusal.
# Exit code = number of failures.
set -uo pipefail
cd "$(dirname "$0")"
REPO=$(cd ../.. && pwd)
OUT="${PACK_SIGN_TEST_OUT:-/tmp/ctf-pack-signing-tests}"
rm -rf "$OUT"; mkdir -p "$OUT/bin" "$OUT/work"
BIN="$OUT/bin"

g++ -O1 -g -std=c++17 -Wall -Wextra -Wno-unused-parameter \
    -I"$REPO/src" -I"$REPO/tools" \
    "$REPO/tools/pack_sign.cpp" \
    "$REPO/src/features/tools/ctf_crypto.cpp" \
    "$REPO/src/features/tools/ctf_hashes.cpp" \
    "$REPO/src/features/tools/tools_files.cpp" \
    "$REPO/src/features/tools/tools_storage.cpp" \
    -o "$BIN/pack_sign" || { echo "BUILD FAIL pack_sign"; exit 1; }
g++ -O1 -g -std=c++17 -Wall -Wextra -Wno-unused-parameter \
    -I"$REPO/src" -I"$REPO/tools" \
    "$REPO/tools/pack_verify.cpp" \
    "$REPO/src/features/tools/ctf_crypto.cpp" \
    "$REPO/src/features/tools/ctf_hashes.cpp" \
    "$REPO/src/features/tools/tools_files.cpp" \
    "$REPO/src/features/tools/tools_storage.cpp" \
    -o "$BIN/pack_verify" || { echo "BUILD FAIL pack_verify"; exit 1; }

PASS=0; FAIL=0
check() { # check <0|1> <label>
    if [ "$1" -eq 0 ]; then PASS=$((PASS+1)); echo "ok - $2";
    else FAIL=$((FAIL+1)); echo "FAIL - $2"; fi
}
expect_ok()   { local label="$1"; shift; "$@" >/dev/null 2>&1; check $? "$label"; }
expect_fail() { local label="$1"; shift; "$@" >/dev/null 2>&1; [ $? -ne 0 ]; check $? "$label"; }

W="$OUT/work"
# Maintainer seed kept OUTSIDE the repo (in the test tmp dir).
printf '000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f' > "$W/maintainer.seed"
printf 'fffefdfcfbfaf9f8f7f6f5f4f3f2f1f0e0e1e2e3e4e5e6e7e8e9eaebecedeeef' > "$W/other.seed"
printf 'oui|AABBCC|Acme\noui|112233|Globex\n' > "$W/payload.txt"
STATE="$W/verified.state"

# --- 1. sign->verify round-trip -------------------------------------------
SIGN_OUT=$("$BIN/pack_sign" --payload "$W/payload.txt" --name oui-spy \
    --version 2 --notes "reviewed oui additions" --key "$W/maintainer.seed" \
    --out "$W/oui-spy-v2.ctfpack" 2>&1)
check $? "pack_sign emits a signed pack"
PUB=$(printf '%s' "$SIGN_OUT" | sed -n 's/^signer_pub: //p')
[ -n "$PUB" ]; check $? "pack_sign reports the maintainer public key"
expect_ok "round-trip: pack_verify accepts the freshly signed pack" "$BIN/pack_verify" --pack "$W/oui-spy-v2.ctfpack" --pubkey-hex "$PUB" --state "$STATE"
"$BIN/pack_verify" --pack "$W/oui-spy-v2.ctfpack" --pubkey-hex "$PUB" \
    --extract-payload "$W/extracted.txt" >/dev/null 2>&1
cmp -s "$W/extracted.txt" "$W/payload.txt"
check $? "round-trip: extracted payload is byte-identical to the signed payload"

# --- 2. tampered-payload rejection -----------------------------------------
python3 - "$W/oui-spy-v2.ctfpack" "$W/tampered.ctfpack" <<'EOF'
import sys
d = bytearray(open(sys.argv[1], 'rb').read())
d[-65] ^= 1  # last payload byte, just before the 64-byte signature
open(sys.argv[2], 'wb').write(d)
EOF
expect_fail "tampered-payload rejection: flipped payload byte fails verification" "$BIN/pack_verify" --pack "$W/tampered.ctfpack" --pubkey-hex "$PUB" --state "$W/state2"

# --- 3. non-monotonic version rejection ------------------------------------
# v2 is already the last verified version in $STATE: same and lower
# versions must be rejected, a higher version accepted.
expect_fail "non-monotonic: equal version (v2 again) rejected" "$BIN/pack_verify" --pack "$W/oui-spy-v2.ctfpack" --pubkey-hex "$PUB" --state "$STATE"
expect_ok "sign the older v1 pack (for monotonic test)" "$BIN/pack_sign" --payload "$W/payload.txt" --name oui-spy \
    --version 1 --notes "older" --key "$W/maintainer.seed" --out "$W/oui-spy-v1.ctfpack"
expect_fail "non-monotonic: lower version (v1 after v2) rejected" "$BIN/pack_verify" --pack "$W/oui-spy-v1.ctfpack" --pubkey-hex "$PUB" --state "$STATE"
expect_ok "sign the newer v3 pack" "$BIN/pack_sign" --payload "$W/payload.txt" --name oui-spy \
    --version 3 --notes "newer" --key "$W/maintainer.seed" --out "$W/oui-spy-v3.ctfpack"
expect_ok "monotonic: higher version (v3) accepted" "$BIN/pack_verify" --pack "$W/oui-spy-v3.ctfpack" --pubkey-hex "$PUB" --state "$STATE"
grep -q '^oui-spy 3$' "$STATE"; check $? "state file advanced only to the newest verified version"
# A different pack name has its own monotonic track.
expect_ok "sign a different pack at v1 (per-pack track)" "$BIN/pack_sign" --payload "$W/payload.txt" --name karr-verdicts \
    --version 1 --notes "first verdict pack" --key "$W/maintainer.seed" --out "$W/karr-v1.ctfpack"
expect_ok "monotonic is per pack name: karr-verdicts v1 accepted beside oui-spy v3" "$BIN/pack_verify" --pack "$W/karr-v1.ctfpack" --pubkey-hex "$PUB" --state "$STATE"

# --- 4. unbound-verifier loads nothing --------------------------------------
"$BIN/pack_verify" --pack "$W/oui-spy-v3.ctfpack" --extract-payload "$W/should-not-exist.txt" >/dev/null 2>&1
[ $? -ne 0 ] && [ ! -e "$W/should-not-exist.txt" ]
check $? "unbound verifier (no public key): rejects and extracts nothing"
expect_fail "unbound verifier: all-zero public key loads nothing" "$BIN/pack_verify" --pack "$W/oui-spy-v3.ctfpack" \
    --pubkey-hex "0000000000000000000000000000000000000000000000000000000000000000"

# --- extra: wrong-key rejection ----------------------------------------------
OTHER_OUT=$("$BIN/pack_sign" --payload "$W/payload.txt" --name other-pack \
    --version 1 --notes "signed by someone else" --key "$W/other.seed" \
    --out "$W/other.ctfpack" 2>&1)
OTHER_PUB=$(printf '%s' "$OTHER_OUT" | sed -n 's/^signer_pub: //p')
expect_fail "wrong-key rejection: pack signed by another key fails under the maintainer key" "$BIN/pack_verify" --pack "$W/other.ctfpack" --pubkey-hex "$PUB"
expect_ok "the other pack verifies under its own key (wrong-key test is not a broken pack)" "$BIN/pack_verify" --pack "$W/other.ctfpack" --pubkey-hex "$OTHER_PUB"

# --- extra: private key inside the repo is refused ----------------------------
cp "$W/maintainer.seed" "$REPO/maintainer.seed.tmp"
expect_fail "private key inside the repo tree is refused" "$BIN/pack_sign" --payload "$W/payload.txt" --name oui-spy \
    --version 9 --notes "must refuse" --key "$REPO/maintainer.seed.tmp" \
    --out "$W/should-not-sign.ctfpack"
rm -f "$REPO/maintainer.seed.tmp"
[ ! -e "$W/should-not-sign.ctfpack" ]; check $? "in-repo private key: no pack emitted"

echo "pack_signing_tests: $PASS passed, $FAIL failed"
exit $FAIL
