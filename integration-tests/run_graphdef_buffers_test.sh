#!/usr/bin/env bash
# Buffers, sample banks and voices in graph defs
# (scripts/graphdef_buffers_check.x): two readers share a buffer of the
# graph def (exact values); two oscillators share a wavetable and null
# against a defSynth with a buffer each; a voiced graph def plays a whole
# sample-player def through its own bank, sample for sample as the defSynth
# version does.
#
# The plugins are built in a temporary folder (TZPL_BUILD), not the user's.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
APP="${TZPL_BUILD_DIR:-$ROOT/build}/app/tzpl_app"
SCRIPT="$ROOT/integration-tests/scripts/graphdef_buffers_check.x"
MODS=(-I "$ROOT/lang/modules" -I "$ROOT/bridge/modules")
WORK="$(mktemp -d /tmp/tzpl_graphdef_buffers.XXXXXX)"
EXPECTED=6

[ -x "$APP" ] || { echo "tzpl_app not built at $APP"; exit 1; }

FAILED=0
fail() { echo "FAIL $1"; FAILED=1; }

# The sample: a 440 Hz sine with a decay, mono float, 48 kHz.
python3 - "$WORK/fix.wav" <<'PY'
import math, struct, sys
sr, n = 48000, 9600
data = b''.join(struct.pack('<f', 0.5 * math.sin(2 * math.pi * 440 * i / sr) * math.exp(-3 * i / n)) for i in range(n))
fmt = struct.pack('<HHIIHH', 3, 1, sr, sr * 4, 4, 32)
with open(sys.argv[1], 'wb') as f:
    f.write(b'RIFF' + struct.pack('<I', 4 + 8 + len(fmt) + 8 + len(data)) + b'WAVE')
    f.write(b'fmt ' + struct.pack('<I', len(fmt)) + fmt)
    f.write(b'data' + struct.pack('<I', len(data)) + data)
PY

run_mode() {  # <mode>
    local mode="$1"
    TZPL_UGENLIB_GEN=1 TZPL_BUILD="$WORK/build" TZPL_DEFAULT_TAGS=test TZPL_GB_MODE="$mode" \
        TZPL_GB_FIXTURE="$WORK/fix.wav" \
        "$APP" --nogui --nrt "$WORK/$mode.wav" --duration 0.2 "${MODS[@]}" "$SCRIPT" \
        >"$WORK/$mode.log" 2>&1 || true
    grep -E '^(PASS|FAIL) ' "$WORK/$mode.log" | sed -E "s/^(PASS|FAIL) /&[$mode] /" || true
    grep -q '^FAIL ' "$WORK/$mode.log" && FAILED=1
    local got
    got="$(grep -c '^PASS ' "$WORK/$mode.log" || true)"
    [ "$got" -eq "$EXPECTED" ] || fail "[$mode] expected $EXPECTED script checks, got $got"
}

for m in values osc bank bankref; do run_mode "$m"; done

python3 - "$WORK" <<'PY' || FAILED=1
import struct, sys

def read_wav(path):
    with open(path, 'rb') as f:
        d = f.read()
    i, chans = 12, 1
    while i < len(d):
        cid = d[i:i+4]
        sz = struct.unpack('<I', d[i+4:i+8])[0]
        if cid == b'fmt ':
            chans = struct.unpack('<H', d[i+10:i+12])[0]
        if cid == b'data':
            v = struct.unpack('<%df' % (sz // 4), d[i+8:i+8+sz])
            return [v[c::chans] for c in range(chans)]
        i += 8 + sz + (sz & 1)
    raise SystemExit('no data chunk in ' + path)

w = sys.argv[1]
failures = 0
def check(text, cond):
    global failures
    print(('PASS ' if cond else 'FAIL ') + text)
    if not cond:
        failures += 1

v = read_wav(w + '/values.wav')
ok = len(v) >= 2 and len(v[0]) > 4096
check('the renders have samples', ok)
if ok:
    got = (v[0][1000], v[1][1000])
    check('two readers share the buffer: [31, 42] (got %g, %g)' % got, got == (31.0, 42.0))
o = read_wav(w + '/osc.wav')
peak = max(abs(x) for ch in o for x in ch)
check('two oscillators on one wavetable equal two with their own (null peak %g)' % peak, peak == 0.0)
b, r = read_wav(w + '/bank.wav'), read_wav(w + '/bankref.wav')
peak = max(abs(x) for x in r[0])
check('the defSynth sample player sounds (peak %.3f)' % peak, peak > 0.1)
diff = max(abs(x - y) for cb, cr in zip(b, r) for x, y in zip(cb, cr))
check('the voiced graph def plays its bank as the defSynth version does (peak difference %g)' % diff, diff == 0.0)
sys.exit(1 if failures else 0)
PY

if [ "$FAILED" -eq 0 ]; then echo "graphdef buffers test: PASS"; rm -rf "$WORK"; else echo "graphdef buffers test: FAIL (logs in $WORK)"; fi
exit "$FAILED"
