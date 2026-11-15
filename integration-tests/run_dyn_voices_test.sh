#!/usr/bin/env bash
# Run-time voice counts (defSynthVoices): a voiced def whose voice count is
# given when a node is made (devplans/DYNAMIC_SHAPE_ABI.md, step 3).
#
# 1. scripts/dyn_voices_check.x prints PASS/FAIL for the definition and
#    introspection checks and sets up a render in which each node's DC is
#    (its sounding voices) x (its notes' value); six notes go to nodes of
#    4, 16, 3, 5 (per-voice structs) and 6 (two channels a voice) voices,
#    and three to a node of 3 voices that puts each voice out on its own
#    channel.
# 2. (and 3, below.) Every voiced dump-corpus synth that can have a run-time voice count is
#    built twice, as its general body alone and as an ordinary def with the
#    same count compiled in, and forms_equiv requires the same samples: at
#    the count the graph declares, and at 3 (a count padded to 4).
#    DYN_VOICES_COUNTS="1 3 6" checks other counts.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
APP="${TZPL_BUILD_DIR:-$ROOT/build}/app/tzpl_app"
SCRIPTS="$ROOT/integration-tests/scripts"
MODS=(-I "$ROOT/lang/modules" -I "$ROOT/bridge/modules")
EXPECTED=16

[ -x "$APP" ] || { echo "tzpl_app not built at $APP"; exit 1; }

FAILED=0
WAV=/tmp/dyn_voices.wav
LOG=/tmp/dyn_voices.log
"$APP" --nogui --nrt "$WAV" --duration 0.1 "${MODS[@]}" "$SCRIPTS/dyn_voices_check.x" >"$LOG" 2>&1 || true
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
# 0.004 + 0.06 + 0.3 + 5 + 0.0006 (a channel a voice, summed outside), and the two-channel node: 60 left, 30 right
for c, want in ((0, 65.3646), (1, 35.3646)):
    sig = frames[c::ch][4096:]
    lo, hi = min(sig), max(sig)
    check('ch %d: DC %.4f = 4, 6, 3, 5, 6 and 3 sounding voices of the six nodes (min %.5f max %.5f)' % (c, want, lo, hi),
          abs(lo - want) < 5e-5 and abs(hi - want) < 5e-5)
sys.exit(1 if failures else 0)
PY
then
    FAILED=1
fi

# 2. the general body against the count compiled in
DRV="${TZPL_BUILD_DIR:-$ROOT/build}/integration-tests/forms_equiv"
[ -x "$DRV" ] || { echo "forms_equiv not built at $DRV"; exit 1; }
CORPUS=("$ROOT"/integration-tests/synthc_dump/{voicer,bank,library,shapes,widen}.x "$SCRIPTS/idle_voices_check.x")
for count in declared ${DYN_VOICES_COUNTS:-3}; do
    WORK="/tmp/tzpl_dyn_voices_$count"
    rm -rf "$WORK"
    for mode in compile compiledyn; do
        for x in "${CORPUS[@]}"; do
            out="$(SYNTHC_CORPUS_MODE=$mode SYNTHC_VOICES=$([ "$count" = declared ] && echo 0 || echo "$count") \
                   TZPL_LANG_SEED=0x7a91 TZPL_BUILD="$WORK/$mode" \
                   "$APP" --nogui --no-audio "${MODS[@]}" -I "$ROOT/examples" "$x" 2>&1)" || true
            if echo "$out" | grep -q "COMPILE FAIL"; then echo "$out" | grep "COMPILE FAIL"; FAILED=1; fi
        done
    done
    # compare only the synths that have a general body
    mkdir -p "$WORK/ref/dylib"
    for f in "$WORK"/compiledyn/dylib/*; do cp "$WORK/compile/dylib/$(basename "$f")" "$WORK/ref/dylib/"; done
    res="$(TZPL_RNG_SEED=0x5eed "$DRV" "$WORK/compiledyn" "$WORK/ref")" || FAILED=1
    echo "$res" | grep -v '^PASS ' | sed "s/^/[$count voices] /"
    n="$(echo "$res" | grep -c '^PASS ' || true)"
    [ "$n" -ge 30 ] || { echo "FAIL [$count voices] expected at least 30 synths with a general body, got $n"; FAILED=1; }
done

# 3. A count that depends on an argument takes a stand-in number where a
# count picks the form of the code, and the number must never be written:
# the same text at two stand-ins.
for x in "${CORPUS[@]}"; do
    for si in 20 28; do
        SYNTHC_CORPUS_MODE=cppdyn SYNTHC_VOICE_STANDIN=$si TZPL_LANG_SEED=0x7a91 \
            "$APP" --nogui --no-audio "${MODS[@]}" -I "$ROOT/examples" "$x" >"/tmp/dyn_voices_standin_$si.txt" 2>&1 || true
    done
    if ! cmp -s /tmp/dyn_voices_standin_20.txt /tmp/dyn_voices_standin_28.txt; then
        echo "FAIL $(basename "$x"): the generated code depends on the stand-in voice count"; FAILED=1
    fi
    grep -q '^=== ' /tmp/dyn_voices_standin_20.txt || { echo "FAIL $(basename "$x"): no general bodies printed"; FAILED=1; }
done

if [ "$FAILED" -eq 0 ]; then echo "dyn voices test: PASS"; else echo "dyn voices test: FAIL"; fi
exit "$FAILED"
