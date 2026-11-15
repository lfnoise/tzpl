#!/usr/bin/env bash
# End-to-end test of static plugins (defs linked into the app; no C++
# compiler at run time). Slow -- it configures and builds a second copy of
# the app -- so it is not one of the run_*_test.sh scripts.
#
#   1. Export: run scripts/static_plugins.x on the normal build with
#      TZPL_STATIC_PLUGIN_OUT set. Each defSynth writes <def>_static.cpp.
#   2. Build the app with TZPL_STATIC_PLUGINS_DIR=<that dir> and
#      TZPL_NO_COMPILER=ON (headless, in $TZPL_STATIC_BUILD_DIR, default
#      build-static/).
#   3. Render the same script on both builds, with an empty plugin build dir
#      for the static one, and require identical samples.
#
# Usage: integration-tests/static_plugins_e2e.sh
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
HOST_APP="${TZPL_BUILD_DIR:-$ROOT/build}/app/tzpl_app"
STATIC_BUILD="${TZPL_STATIC_BUILD_DIR:-$ROOT/build-static}"
SCRIPT="$ROOT/integration-tests/scripts/static_plugins.x"
MODS=(-I "$ROOT/lang/modules" -I "$ROOT/bridge/modules")
WORK="$(mktemp -d /tmp/tzpl_static_plugins.XXXXXX)"
SRC="$WORK/src"
mkdir -p "$SRC" "$WORK/empty-build"

[ -x "$HOST_APP" ] || { echo "tzpl_app not built at $HOST_APP"; exit 1; }

FAILED=0
fail() { echo "FAIL $1"; FAILED=1; }

echo "== 1. export =="
TZPL_STATIC_PLUGIN_OUT="$SRC" "$HOST_APP" --nogui "${MODS[@]}" "$SCRIPT" >"$WORK/export.log" 2>&1 || true
ls "$SRC"
for d in fxEcho fxFilter spShared ksPluck spGainN spGainG spGainD; do
    [ -f "$SRC/${d}_static.cpp" ] || fail "export wrote no ${d}_static.cpp"
done
grep -q 'extern "C" const tzpl_StaticPlugin tzplp_fxEcho' "$SRC/fxEcho_static.cpp" \
    || fail "fxEcho_static.cpp exports no tzplp_fxEcho"
grep -q 'extern "C" const tzpl_StaticPlugin tzplp_spGainN' "$SRC/spGainN_static.cpp" \
    || fail "spGainN_static.cpp exports no tzplp_spGainN"
grep -q 'ksPluck_g_allocArgs' "$SRC/ksPluck_static.cpp" \
    || fail "ksPluck_static.cpp has no general body (a run-time voice count)"
grep -q 'spGainG_allocArgs' "$SRC/spGainG_static.cpp" \
    || fail "spGainG_static.cpp is not a general body (sizes from arguments)"
grep -q 'variant 0: spGainD(1)' "$SRC/spGainD_static.cpp" && grep -q 'the general body' "$SRC/spGainD_static.cpp" \
    || fail "spGainD_static.cpp lacks its body for 1 channel or its general body"
if grep -q '^extern "C" tzpl_SynthDef load' "$SRC/fxEcho_static.cpp"; then
    fail "fxEcho_static.cpp still exports the fixed dylib entry names"
fi
[ "$FAILED" -eq 0 ] || { cat "$WORK/export.log"; exit 1; }

echo "== 2. build the static app ($STATIC_BUILD) =="
cmake -S "$ROOT" -B "$STATIC_BUILD" -DCMAKE_BUILD_TYPE=Release -DTZPL_BUILD_APP=ON \
    -DTZPL_BUILD_GUI=OFF -DTZPL_NO_COMPILER=ON -DTZPL_STATIC_PLUGINS_DIR="$SRC" >"$WORK/cmake.log" 2>&1 \
    || { tail -30 "$WORK/cmake.log"; exit 1; }
grep "Static plugins:" "$WORK/cmake.log" || true
cmake --build "$STATIC_BUILD" --target tzpl_app -j"$(sysctl -n hw.ncpu 2>/dev/null || nproc)" >"$WORK/build.log" 2>&1 \
    || { grep -E "error|Error" -A5 "$WORK/build.log" | head -60; exit 1; }
STATIC_APP="$STATIC_BUILD/app/tzpl_app"

echo "== 3. render on both builds =="
"$HOST_APP" --nogui --nrt "$WORK/ref.wav" --duration 0.5 "${MODS[@]}" "$SCRIPT" >"$WORK/ref.log" 2>&1 || true
# TZPL_BUILD points the plugin build dir at an empty folder: nothing to load.
TZPL_BUILD="$WORK/empty-build" "$STATIC_APP" --nogui --nrt "$WORK/static.wav" --duration 0.5 \
    "${MODS[@]}" "$SCRIPT" >"$WORK/static.log" 2>&1 || true

for run in ref static; do
    grep -E '^(PASS|FAIL) ' "$WORK/$run.log" | sed -E "s/^(PASS|FAIL) /&[$run] /" || true
    grep -q '^FAIL ' "$WORK/$run.log" && FAILED=1
done
[ "$(grep -c '^PASS ' "$WORK/ref.log")" -eq 6 ] || fail "[ref] expected 6 script checks"
[ "$(grep -c '^PASS ' "$WORK/static.log")" -eq 8 ] || fail "[static] expected 8 script checks"
grep -q "using the precompiled def" "$WORK/static.log" || fail "[static] defSynth did not use the precompiled defs"
grep -q "compiled successfully" "$WORK/static.log" && fail "[static] something was compiled at run time"
if [ -n "$(ls -A "$WORK/empty-build")" ]; then fail "[static] the plugin build dir was written to"; fi

python3 - "$WORK/ref.wav" "$WORK/static.wav" <<'PY' || FAILED=1
import struct, sys

def read_wav(path):
    with open(path, 'rb') as f:
        d = f.read()
    i = 12
    while i < len(d):
        cid = d[i:i+4]
        sz = struct.unpack('<I', d[i+4:i+8])[0]
        if cid == b'data':
            n = sz // 4
            return struct.unpack('<%df' % n, d[i+8:i+8+sz])
        i += 8 + sz + (sz & 1)
    raise SystemExit('no data chunk in ' + path)

a, b = read_wav(sys.argv[1]), read_wav(sys.argv[2])
failures = 0
def check(text, cond):
    global failures
    print(('PASS ' if cond else 'FAIL ') + text)
    if not cond:
        failures += 1

check('both renders have samples (%d, %d)' % (len(a), len(b)), len(a) > 4096 and len(a) == len(b))
tail = a[4096:]
check('the reference is not silent (peak %.4f)' % max(abs(v) for v in tail), max(abs(v) for v in tail) > 0.05)
mean = sum(tail) / len(tail)
check('the shared-input defs contribute their DC (mean %.4f, want about 0.2325)' % mean, abs(mean - 0.2325) < 0.02)
diff = max((abs(x - y) for x, y in zip(a, b)), default=1.0)
check('static build is sample-identical to the dylib build (max diff %g)' % diff, diff == 0.0)
sys.exit(1 if failures else 0)
PY

if [ "$FAILED" -eq 0 ]; then echo "static plugins e2e: PASS"; rm -rf "$WORK"; else echo "static plugins e2e: FAIL (logs in $WORK)"; fi
exit "$FAILED"
