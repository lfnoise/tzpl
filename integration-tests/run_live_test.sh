#!/usr/bin/env bash
# The live proxy system (lang/modules/live*): ten stages.
#   1. live.plan  -- pure planning layer (scans, op ordering, quant math)
#   2. live.proxy -- functional choreography, engine stopped (bundles inline)
#   3. live.graph -- graph def sources (`p <- fn() G`, `p <- "name"`), the same way
#   4. live.init  -- init-only inputs: values given at newNode, a changed
#      value makes the source anew
#   5. live.pattern -- pattern proxies (auto-derived Voice, player lifecycle)
#   6. live.freeall -- after "free all nodes": ids forgotten, redefine builds
#      afresh, play makes a lost source anew with the sources it reads
#   7. NRT render -- a full session rendered offline; output must be audible
#   8. NRT null -- one session with synthdef sources and with graph def
#      sources; the two renders must agree
#   9. NRT init level -- an init-only value is heard, before and after a set
#  10. NRT pattern quant -- a pattern player starts and switches on the
#      quant grid, and releases the old sequence there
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
run_stage "live.init"    live_init_check.x    "LIVE INIT ALL PASS"
run_stage "live.pattern" live_pattern_check.x "LIVE PATTERN ALL PASS"
run_stage "live.freeall" live_freeall_check.x "LIVE FREEALL ALL PASS"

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

# An init-only value is heard (scripts/live_init_nrt.x): the source outputs
# its init-only level, 0.25 when defined and 0.5 after a set while it runs.
"$APP" --nogui --nrt /tmp/live_init.wav --duration 2 "${MODS[@]}" \
    "$SCRIPTS/live_init_nrt.x" >/dev/null 2>&1
if command -v python3 >/dev/null; then
    python3 - /tmp/live_init.wav <<'PY' || { echo "FAIL: live init NRT level"; exit 1; }
import struct, sys
d = open(sys.argv[1], 'rb').read()
i, ch, sr, a = 12, 1, 48000, ()
while i < len(d):
    cid, sz = d[i:i+4], struct.unpack('<I', d[i+4:i+8])[0]
    if cid == b'fmt ':
        ch, sr = struct.unpack('<HI', d[i+10:i+16])
    if cid == b'data':
        a = struct.unpack('<%df' % (sz // 4), d[i+8:i+8+sz//4*4])
    i += 8 + sz + (sz & 1)
def at(t): return a[int(t * sr) * ch] if int(t * sr) * ch < len(a) else -1.0
before, after = at(0.6), at(1.6)
print("live init NRT: level %.4f before the set, %.4f after" % (before, after))
ok = abs(before - 0.25) < 1e-4 and abs(after - 0.5) < 1e-4
print("PASS live init NRT level" if ok else "FAIL live init NRT level")
sys.exit(0 if ok else 1)
PY
else
    echo "SKIP: live init NRT level (no python3)"
fi

# Pattern players start and switch on the quant grid
# (scripts/live_pattern_quant_nrt.x): each sequence is a level, A 0.1 from
# beat 3, B 0.3 from beat 5 (A released there), C 0.2 from beat 8 (the
# silo's quant). 120 bpm at 48 kHz is 24000 samples a beat; clock handlers
# fire before the block that holds their beat, so an onset on a beat is
# exact at the default buffer size.
"$APP" --nogui --nrt /tmp/live_pattern_quant.wav --duration 5.5 --sample-rate 48000 \
    "${MODS[@]}" "$SCRIPTS/live_pattern_quant_nrt.x" >/dev/null 2>&1
if command -v python3 >/dev/null; then
    python3 - /tmp/live_pattern_quant.wav <<'PY' || { echo "FAIL: live pattern quant NRT"; exit 1; }
import struct, sys
d = open(sys.argv[1], 'rb').read()
i, ch, sr, a = 12, 1, 48000, ()
while i < len(d):
    cid, sz = d[i:i+4], struct.unpack('<I', d[i+4:i+8])[0]
    if cid == b'fmt ':
        ch, sr = struct.unpack('<HI', d[i+10:i+16])
    if cid == b'data':
        a = struct.unpack('<%df' % (sz // 4), d[i+8:i+8+sz//4*4])
    i += 8 + sz + (sz & 1)
x = [round(v, 4) for v in a[::ch]]
beat = sr // 2
def first(level, frm=0):
    return next((j for j in range(frm, len(x)) if x[j] == level), -1)
fails = []
def check(ok, what):
    print(("PASS " if ok else "FAIL ") + what)
    if not ok: fails.append(what)
check(len(x) >= 10 * beat, "render is 10 beats long (%d samples)" % len(x))
check(set(x) <= {0.0, 0.1, 0.2, 0.3}, "only the three levels and silence: %s" % sorted(set(x)))
check(next((j for j, v in enumerate(x) if v != 0.0), -1) == 3 * beat,
      "play with quant 1 at beat 2.3 starts on beat 3")
check(all(v == 0.1 for v in x[3 * beat:5 * beat]), "A sounds from beat 3 up to the switch")
check(first(0.3) == 5 * beat, "replace with quant 1 at beat 4.3 switches on beat 5")
check(first(0.1, 5 * beat) == -1, "A is released on beat 5")
check(first(0.2) == 8 * beat, "replace with no quant takes the silo's quant(2): beat 8")
check(first(0.3, 8 * beat) == -1, "B stops at beat 8")
sys.exit(1 if fails else 0)
PY
else
    echo "SKIP: live pattern quant NRT (no python3)"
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
