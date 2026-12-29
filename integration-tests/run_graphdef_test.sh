#!/usr/bin/env bash
# Graph defs from the language (lang/modules/graphdef.x): a graph of
# registered defs, defined once and instantiated as one subgraph node.
#
# scripts/graphdef_check.x prints PASS/FAIL for the definition checks and sets
# up a render with two subgraph nodes: "so" (flat DC 0.35) and "tone" (a
# sinosc inside a graph def). Rendered twice:
#   null  the same sinosc is also patched flat, inverted. The sines cancel, so
#         the subgraph's is sample-identical to the flat one; only DC is left.
#   sine  without the flat one: the sine is there, so the null was not silence.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
APP="${TZPL_BUILD_DIR:-$ROOT/build}/app/tzpl_app"
SCRIPTS="$ROOT/integration-tests/scripts"
MODS=(-I "$ROOT/lang/modules" -I "$ROOT/bridge/modules")

[ -x "$APP" ] || { echo "tzpl_app not built at $APP"; exit 1; }

FAILED=0

run_mode() {  # <mode>
    local mode="$1" wav="/tmp/graphdef_$1.wav" log="/tmp/graphdef_$1.log"
    TZPL_GRAPHDEF_MODE="$mode" "$APP" --nogui --nrt "$wav" --duration 0.1 \
        "${MODS[@]}" "$SCRIPTS/graphdef_check.x" >"$log" 2>&1 || true
    grep -E '^(PASS|FAIL) ' "$log" | sed -E "s/^(PASS|FAIL) /&[$mode] /" || true
    if grep -q '^FAIL ' "$log"; then FAILED=1; fi
    if [ "$(grep -c '^PASS ' "$log")" -ne 15 ]; then
        echo "FAIL [$mode] expected 15 script checks, got $(grep -c '^PASS ' "$log")"
        FAILED=1
    fi
    if ! python3 - "$wav" "$mode" <<'PY'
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
mode = sys.argv[2]
failures = 0
def check(text, cond):
    global failures
    print(('PASS ' if cond else 'FAIL ') + '[%s] %s' % (mode, text))
    if not cond:
        failures += 1

check('render is long enough (%d frames)' % (len(frames) // ch), len(frames) // ch > 2048)
for c in range(2):
    sig = frames[c::ch][2048:]   # past the start and the limiter's held block
    lo, hi = min(sig), max(sig)
    if mode == 'null':
        check('ch %d: flat DC 0.35, the sines cancel (min %.7f max %.7f)' % (c, lo, hi),
              abs(lo - 0.35) < 1e-6 and abs(hi - 0.35) < 1e-6)
    else:
        check('ch %d: DC 0.35 plus a 0.25 sine (min %.4f max %.4f)' % (c, lo, hi),
              abs(lo - 0.10) < 0.005 and abs(hi - 0.60) < 0.005)
sys.exit(1 if failures else 0)
PY
    then
        FAILED=1
    fi
}

run_mode null
run_mode sine

if [ "$FAILED" -eq 0 ]; then echo "graphdef test: PASS"; else echo "graphdef test: FAIL"; fi
exit "$FAILED"
