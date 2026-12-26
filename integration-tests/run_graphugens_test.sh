#!/usr/bin/env bash
# graphugens (lang/modules/graphugens.x): graph defs written with its
# wrappers equal the same graphs written by hand with graphdef's ugen and
# named inputs, sample for sample (null); they sound without the hand ones
# (sine); a wrapper graph is within 1e-3 of the same patch compiled by
# defSynth (near); a node's output into a maximum delay is refused
# (scripts/graphugens_check.x).
#
# The plugins are built in a temporary folder (TZPL_BUILD), not the user's.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
APP="${TZPL_BUILD_DIR:-$ROOT/build}/app/tzpl_app"
SCRIPT="$ROOT/integration-tests/scripts/graphugens_check.x"
MODS=(-I "$ROOT/lang/modules" -I "$ROOT/bridge/modules")
WORK="$(mktemp -d /tmp/tzpl_graphugens.XXXXXX)"
EXPECTED=13

[ -x "$APP" ] || { echo "tzpl_app not built at $APP"; exit 1; }

FAILED=0
fail() { echo "FAIL $1"; FAILED=1; }

run_mode() {  # <mode>
    local mode="$1"
    TZPL_UGENLIB_GEN=1 TZPL_BUILD="$WORK/build" TZPL_DEFAULT_TAGS=test TZPL_GU_MODE="$mode" \
        "$APP" --nogui --nrt "$WORK/$mode.wav" --duration 0.2 "${MODS[@]}" "$SCRIPT" \
        >"$WORK/$mode.log" 2>&1 || true
    grep -E '^(PASS|FAIL) ' "$WORK/$mode.log" | sed -E "s/^(PASS|FAIL) /&[$mode] /" || true
    grep -q '^FAIL ' "$WORK/$mode.log" && FAILED=1
    local got
    got="$(grep -c '^PASS ' "$WORK/$mode.log" || true)"
    [ "$got" -eq "$EXPECTED" ] || fail "[$mode] expected $EXPECTED script checks, got $got"
}

run_mode null
run_mode sine
run_mode near

python3 - "$WORK/null.wav" "$WORK/sine.wav" "$WORK/near.wav" <<'PY' || FAILED=1
import struct, sys

def read_wav(path):
    with open(path, 'rb') as f:
        d = f.read()
    i = 12
    while i < len(d):
        cid = d[i:i+4]
        sz = struct.unpack('<I', d[i+4:i+8])[0]
        if cid == b'data':
            return struct.unpack('<%df' % (sz // 4), d[i+8:i+8+sz])
        i += 8 + sz + (sz & 1)
    raise SystemExit('no data chunk in ' + path)

null, sine, near = (read_wav(p) for p in sys.argv[1:4])
failures = 0
def check(text, cond):
    global failures
    print(('PASS ' if cond else 'FAIL ') + text)
    if not cond:
        failures += 1

check('the renders have samples (%d)' % len(null), len(null) > 4096 and len(null) == len(sine) == len(near))
peak = max((abs(v) for v in sine), default=0.0)
check('without the hand graphs the wrapper graphs sound (peak %.4f)' % peak, peak > 0.1)
peak = max((abs(v) for v in null), default=1.0)
check('wrapper graphs equal the hand graphs sample for sample (null peak %g)' % peak, peak == 0.0)
peak = max((abs(v) for v in near), default=1.0)
check('w1 is within 1e-3 of the defSynth version (peak difference %g)' % peak, peak < 1e-3)
sys.exit(1 if failures else 0)
PY

if [ "$FAILED" -eq 0 ]; then echo "graphugens test: PASS"; rm -rf "$WORK"; else echo "graphugens test: FAIL (logs in $WORK)"; fi
exit "$FAILED"
