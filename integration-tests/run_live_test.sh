#!/usr/bin/env bash
# The live proxy system (lang/modules/live*): six stages.
#   1. live.plan  -- pure planning layer (scans, op ordering, quant math)
#   2. live.proxy -- functional choreography, engine stopped (bundles inline)
#   3. live.graph -- graph def sources (`p <- fn() G`, `p <- "name"`), the same way
#   4. live.pattern -- pattern proxies (auto-derived Voice, player lifecycle)
#   5. NRT render -- a full session rendered offline; output must be audible
#   6. NRT null -- one session with synthdef sources and with graph def
#      sources; the two renders must agree
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
APP="${TZPL_BUILD_DIR:-$ROOT/build}/app/tzpl_app"
SCRIPTS="$ROOT/integration-tests/scripts"
MODS=(-I "$ROOT/lang/modules" -I "$ROOT/bridge/modules")

[ -x "$APP" ] || { echo "tzpl_app not built at $APP"; exit 1; }

run_stage() {  # <label> <script> <pass-marker>
    local OUT
    OUT="$("$APP" --nogui --no-audio "${MODS[@]}" "$SCRIPTS/$2" 2>/dev/null \
          | grep -E '^(PASS|FAIL|LIVE)')"
    echo "$OUT"
    if ! echo "$OUT" | grep -q "$3"; then
        echo "FAIL: $1"
        exit 1
    fi
}

run_stage "live.plan"    live_plan_check.x    "LIVE PLAN ALL PASS"
run_stage "live.proxy"   live_proxy_check.x   "LIVE PROXY ALL PASS"
run_stage "live.graph"   live_graph_check.x   "LIVE GRAPH ALL PASS"
run_stage "live.pattern" live_pattern_check.x "LIVE PATTERN ALL PASS"

"$APP" --nogui --nrt /tmp/live_nrt.wav --duration 10 "${MODS[@]}" \
    "$SCRIPTS/live_nrt_render.x" >/dev/null 2>&1
run_stage "live NRT render" live_nrt_compare.x "LIVE NRT PASS"

# The same session from synthdef sources and from graph def sources
# (scripts/live_graph_nrt.x): graphugens and common_ugens compute the same
# signals and the swaps are the same bundles, so the renders null.
for m in s g; do
    TZPL_LG_MODE=$m "$APP" --nogui --nrt "/tmp/live_graph_$m.wav" --duration 3 "${MODS[@]}" \
        "$SCRIPTS/live_graph_nrt.x" >/dev/null 2>&1
done
if command -v python3 >/dev/null; then
    python3 - /tmp/live_graph_s.wav /tmp/live_graph_g.wav <<'PY' || { echo "FAIL: live graph NRT null"; exit 1; }
import struct, sys
def samples(path):
    d = open(path, 'rb').read()
    i = 12
    while i < len(d):
        cid, sz = d[i:i+4], struct.unpack('<I', d[i+4:i+8])[0]
        if cid == b'data':
            return struct.unpack('<%df' % (sz // 4), d[i+8:i+8+sz//4*4])
        i += 8 + sz + (sz & 1)
    return ()
a, b = samples(sys.argv[1]), samples(sys.argv[2])
peak = max((abs(x) for x in a), default=0.0)
diff = max((abs(x - y) for x, y in zip(a, b)), default=1.0)
print("live graph NRT: peak %.4f, S vs G max difference %.3g" % (peak, diff))
ok = len(a) == len(b) and len(a) > 0 and peak > 0.05 and diff < 1e-4
print("PASS live graph NRT null" if ok else "FAIL live graph NRT null")
sys.exit(0 if ok else 1)
PY
else
    echo "SKIP: live graph NRT null (no python3)"
fi

# Click regression: render a minimal redefine + stop and assert the
# waveform has no sample-to-sample discontinuities. Guards the fade
# choreography AND the engine's fade curves (the equal-power curve once ran
# backward -- see EqPowFade in engine/src/tzpl_xfader.cpp -- which turned
# every proxy crossfade into a pair of clicks).
if command -v python3 >/dev/null; then
    "$APP" --nogui --nrt /tmp/live_click.wav --duration 8 "${MODS[@]}" \
        "$SCRIPTS/live_click_probe.x" >/dev/null 2>&1
    CLICKS="$(python3 "$ROOT/integration-tests/click_scan.py" /tmp/live_click.wav)"
    echo "$CLICKS" | tail -2
    if ! echo "$CLICKS" | grep -q "CLEAN"; then
        echo "FAIL: crossfade click probe"
        exit 1
    fi
else
    echo "SKIP: click probe (no python3)"
fi

echo "PASS: live proxy system"
