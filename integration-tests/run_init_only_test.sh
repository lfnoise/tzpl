#!/usr/bin/env bash
# Init-only inputs (synthdef's initControl): newNode's initial values reach
# the plugin's init, size a delay ring there, pass through a graph def's
# inlets to its inner nodes, set where an ordinary control's value is read
# at init, and bundles that set or connect an init-only
# input are refused (scripts/init_only_check.x).
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
APP="${TZPL_BUILD_DIR:-$ROOT/build}/app/tzpl_app"
SCRIPTS="$ROOT/integration-tests/scripts"
MODS=(-I "$ROOT/lang/modules" -I "$ROOT/bridge/modules")
EXPECTED=16
WORK="${INIT_ONLY_WORK:-/tmp/tzpl_init_only}"

[ -x "$APP" ] || { echo "tzpl_app not built at $APP"; exit 1; }
rm -rf "$WORK"; mkdir -p "$WORK"

FAILED=0
WAV="$WORK/init_only.wav"
LOG="$WORK/init_only.log"
"$APP" --nogui --nrt "$WAV" --duration 0.06 "${MODS[@]}" "$SCRIPTS/init_only_check.x" >"$LOG" 2>&1 || true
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

n = len(frames) // ch
check('render is long enough (%d frames)' % n, n > 5000)
# [lo, hi) windows away from the pulse edges at 1920, 2880, 3840 and 4800
# (linear reads put a sample of ramp on each)
for c, base in ((0, 0.71875), (1, -0.03125)):
    sig = frames[c::ch]
    for lo, hi, add in ((16, 1900, 0.0), (1940, 2860, 1.0), (2900, 3820, 0.0),
                        (3860, 4780, 1.0), (4820, n, 0.0)):
        seg = sig[lo:hi]
        want = base + add
        check('ch %d [%d, %d): %.3f (min %.7f max %.7f)' % (c, lo, hi, want, min(seg), max(seg)),
              all(abs(x - want) < 1e-5 for x in seg))
sys.exit(1 if failures else 0)
PY
then FAILED=1; fi
if [ "$FAILED" -ne 0 ]; then echo "init only test: FAIL"; exit 1; fi
echo "init only test: PASS"
