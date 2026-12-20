#!/usr/bin/env bash
# Defs with instantiation arguments compiled as one general body
# (devplans/DYNAMIC_DIMS_DESIGN.md, step 3): `arg` in the graph function,
# plain defSynth, the sizes given when a node is made.
#
# scripts/dim_args_check.x prints PASS/FAIL for the definition and
# introspection checks and sets up a render: a 1 channel node (0.05 to both
# outputs) and a 2 channel node (0.1, 0.3) of "gainD", and a 2 channel node
# of "pairD" (0.01, 0.04), and a 2 channel node of "holdD", whose state
# holds (0.02, 0.03); nodes of 5, 13, 6, 4x5 and 2x7 channels run beside
# them.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
APP="${TZPL_BUILD_DIR:-$ROOT/build}/app/tzpl_app"
SCRIPTS="$ROOT/integration-tests/scripts"
MODS=(-I "$ROOT/lang/modules" -I "$ROOT/bridge/modules")
EXPECTED=28

[ -x "$APP" ] || { echo "tzpl_app not built at $APP"; exit 1; }

FAILED=0
WAV=/tmp/dim_args.wav
LOG=/tmp/dim_args.log
"$APP" --nogui --nrt "$WAV" --duration 0.1 "${MODS[@]}" "$SCRIPTS/dim_args_check.x" >"$LOG" 2>&1 || true
grep -E '^(PASS|FAIL) ' "$LOG" || true
if grep -q '^FAIL ' "$LOG"; then FAILED=1; fi
if [ "$(grep -c '^PASS ' "$LOG")" -ne "$EXPECTED" ]; then
    echo "FAIL expected $EXPECTED script checks, got $(grep -c '^PASS ' "$LOG") (see $LOG)"
    FAILED=1
fi
if ! python3 - "$WAV" <<'PY'
import struct, sys

def read_wav(path):
    with open(path, 'rb') as f:
        d = f.read()
    i = 12
    ch = 1
    while i < len(d):
        cid = d[i:i+4]
        sz = struct.unpack('<I', d[i+4:i+8])[0]
        if cid == b'fmt ':
            ch = struct.unpack('<H', d[i+10:i+12])[0]
        if cid == b'data':
            n = sz // 4
            return list(struct.unpack('<%df' % n, d[i+8:i+8+sz])), ch
        i += 8 + sz + (sz & 1)
    raise SystemExit('no data chunk')

frames, ch = read_wav(sys.argv[1])
failures = 0
def check(text, cond):
    global failures
    print(('PASS ' if cond else 'FAIL ') + text)
    if not cond:
        failures += 1

check('render is long enough (%d frames)' % (len(frames) // ch), len(frames) // ch > 2048)
for c, want in ((0, 0.18), (1, 0.42)):
    sig = frames[c::ch][2048:]
    lo, hi = min(sig), max(sig)
    check('ch %d: DC %.2f from the gainD, pairD and holdD nodes (min %.7f max %.7f)' % (c, want, lo, hi),
          abs(lo - want) < 1e-6 and abs(hi - want) < 1e-6)
sys.exit(1 if failures else 0)
PY
then
    FAILED=1
fi

if [ "$FAILED" -eq 0 ]; then echo "dim args test: PASS"; else echo "dim args test: FAIL"; fi
exit "$FAILED"
