#!/usr/bin/env bash
# The ugen library (lang/modules/ugenlib): scripts/ugenlib_check.x.
#
#   guard  without TZPL_UGENLIB_GEN: defSynth and defGraph refuse u_ names.
#   ugens  lang/modules/ugenlib/ugens.x and wrappers.x are what tools/ugenlib/gen_manifest.py
#          writes (generated from the ugen modules' signatures).
#   null   with TZPL_UGENLIB_GEN=1: every manifest entry compiles as u_<name>
#          with the manifest's ports and a chans argument, and every whole
#          def (the fx* effects, the instruments) is registered; six graph defs
#          patched from library defs (filters and delays, widths 1, 2 and 3,
#          the last the general body) play with the same expressions fused into one def, negated:
#          the render must be exactly silent.
#   sine   the same without the fused defs: not silent, so the null is not
#          just silence.
#
# The plugins are built in a temporary folder (TZPL_BUILD), not the user's.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
APP="${TZPL_BUILD_DIR:-$ROOT/build}/app/tzpl_app"
SCRIPT="$ROOT/integration-tests/scripts/ugenlib_check.x"
MODS=(-I "$ROOT/lang/modules" -I "$ROOT/bridge/modules")
WORK="$(mktemp -d /tmp/tzpl_ugenlib.XXXXXX)"

[ -x "$APP" ] || { echo "tzpl_app not built at $APP"; exit 1; }

FAILED=0
fail() { echo "FAIL $1"; FAILED=1; }

run_mode() {  # <mode> <expected PASS count> [env...]
    local mode="$1" want="$2"
    shift 2
    env "$@" TZPL_BUILD="$WORK/build" TZPL_DEFAULT_TAGS=test TZPL_UGENLIB_MODE="$mode" \
        "$APP" --nogui --nrt "$WORK/$mode.wav" --duration 0.2 "${MODS[@]}" "$SCRIPT" \
        >"$WORK/$mode.log" 2>&1 || true
    grep -E '^(PASS|FAIL) |^UGENLIB FAIL ' "$WORK/$mode.log" | sed -E "s/^(PASS|FAIL) /&[$mode] /" || true
    grep -q '^FAIL ' "$WORK/$mode.log" && FAILED=1
    local got
    got="$(grep -c '^PASS ' "$WORK/$mode.log" || true)"
    [ "$got" -eq "$want" ] || fail "[$mode] expected $want script checks, got $got"
}

# ugenlib/ugens.x is generated from the signatures of common_ugens.x,
# effects.x and instruments.x: it must be what the generator writes now
python3 "$ROOT/tools/ugenlib/gen_manifest.py" --check || fail "ugenlib/ugens.x is stale: run tools/ugenlib/gen_manifest.py"

run_mode guard 5
run_mode null 14 TZPL_UGENLIB_GEN=1
run_mode sine 14 TZPL_UGENLIB_GEN=1

python3 - "$WORK/null.wav" "$WORK/sine.wav" <<'PY' || FAILED=1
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

null, sine = read_wav(sys.argv[1]), read_wav(sys.argv[2])
failures = 0
def check(text, cond):
    global failures
    print(('PASS ' if cond else 'FAIL ') + text)
    if not cond:
        failures += 1

check('both renders have samples (%d, %d)' % (len(null), len(sine)), len(null) > 4096 and len(null) == len(sine))
peak = max((abs(v) for v in sine), default=0.0)
check('without the fused defs the library graphs sound (peak %.4f)' % peak, peak > 0.1)
peak = max((abs(v) for v in null), default=1.0)
check('library graphs equal the fused defs sample for sample (null peak %g)' % peak, peak == 0.0)
sys.exit(1 if failures else 0)
PY

if [ "$FAILED" -eq 0 ]; then echo "ugenlib test: PASS"; rm -rf "$WORK"; else echo "ugenlib test: FAIL (logs in $WORK)"; fi
exit "$FAILED"
