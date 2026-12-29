#!/usr/bin/env bash
# The general body of a def with instantiation arguments against the same
# def with the sizes written in (devplans/DYNAMIC_DIMS_DESIGN.md, steps 3,
# 4, 6, 7 and 8).
#
# Four corpora: synthc_dump/dims.x (elementwise defs, state, reductions and
# the operations along an axis, with their analysis dump as a golden),
# scripts/dim_axes_corpus.x (every operation along an axis, along every
# axis of four input shapes), and scripts/dim_voices_corpus.x (voicers
# whose voice count, channel count or both are arguments; step 7), and
# scripts/dim_flow_corpus.x (control flow and spectralChain, in a root
# graph and in a voice; step 8).
#
# For each argument tuple, every def of a corpus that the general body
# compiles is built twice: its general body with the tuple as its default
# arguments (mode compilesym), and as an ordinary def with those numbers in
# place of the arguments (mode compile, SYNTHC_ARGS). forms_equiv requires
# the same samples. Where the tuple breaks one of the def's conditions, the
# general body must refuse it (`shapes`) and the def with the numbers
# written in must not build: REFUSED lines.
#   bash integration-tests/run_dim_bodies_test.sh
#   DIM_BODIES_ARGS="5 3,7" checks other tuples of dims.x;
#   DIM_AXES_ARGS="3,2" of the axis corpus ("" skips it);
#   DIM_VOICES_ARGS="4,2" of the voices corpus (voices,chans);
#   DIM_FLOW_ARGS="2,4" of the flow corpus (chans,voices).
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
APP="${TZPL_BUILD_DIR:-$ROOT/build}/app/tzpl_app"
DRV="${TZPL_BUILD_DIR:-$ROOT/build}/integration-tests/forms_equiv"
MODS=(-I "$ROOT/lang/modules" -I "$ROOT/bridge/modules" -I "$ROOT/examples")

[ -x "$APP" ] || { echo "tzpl_app not built at $APP"; exit 1; }
[ -x "$DRV" ] || { echo "forms_equiv not built at $DRV"; exit 1; }

FAILED=0
# corpus <tag> <source> <min general bodies at a tuple> <tuples...>
corpus() {
    local tag="$1" SRC="$2" MIN="$3"; shift 3
    for a in "$@"; do
        WORK="/tmp/tzpl_dim_bodies_${tag}_$a"
        rm -rf "$WORK"
        for mode in compilesym compile; do
            out="$(SYNTHC_ARGS=$a SYNTHC_CORPUS_MODE=$mode TZPL_LANG_SEED=0x7a91 TZPL_BUILD="$WORK/$mode" \
                   "$APP" --nogui --no-audio "${MODS[@]}" "$SRC" 2>&1)" || true
            # a general body that does not compile as C++ is a failure; a def
            # with numbers written in may fail (a broken condition)
            if [ "$mode" = compilesym ] && echo "$out" | grep -q "COMPILE FAIL"; then
                echo "$out" | grep "COMPILE FAIL" | sed "s/^/[$tag $a] /"; FAILED=1
            fi
        done
        # the references of the defs that have a general body
        mkdir -p "$WORK/ref/dylib"
        for f in "$WORK"/compilesym/dylib/*; do
            stem="$(basename "$f" | sed 's/_r[0-9]*\..*$//')"
            cp "$WORK"/compile/dylib/"$stem"_r* "$WORK/ref/dylib/" 2>/dev/null || true
        done
        res="$(TZPL_RNG_SEED=0x5eed "$DRV" "$WORK/compilesym" "$WORK/ref")" || FAILED=1
        # constant outputs of the general bodies (forms_equiv --constout)
        co="$(TZPL_RNG_SEED=0x5eed "$DRV" --constout "$WORK/compilesym")" || { echo "$co" | grep -v '^CONSTOUT PASS' | sed "s/^/[$tag $a] /"; FAILED=1; }
        echo "$res" | grep -v '^PASS ' | sed "s/^/[$tag $a] /"
        n="$(echo "$res" | grep -c '^PASS ' || true)"
        r="$(echo "$res" | grep -c '^REFUSED ' || true)"
        [ $((n + r)) -ge "$MIN" ] || { echo "FAIL [$tag $a] expected at least $MIN general bodies, got $n and $r refused"; FAILED=1; }
        # CROSS="x=y ...": def x must also give the samples of def y (the fixed build of y)
        for pair in ${CROSS:-}; do
            x="${pair%=*}"; y="${pair#*=}"
            for side in compilesym compile; do
                rm -rf "$WORK/cross"; mkdir -p "$WORK/cross/a/dylib" "$WORK/cross/b/dylib"
                f="$(ls "$WORK/$side"/dylib/corpus_"$x"_synth_r* | head -1)"
                cp "$f" "$WORK/cross/a/dylib/"
                cp "$(ls "$WORK"/compile/dylib/corpus_"$y"_synth_r* | head -1)" "$WORK/cross/b/dylib/$(basename "$f")"
                TZPL_RNG_SEED=0x5eed "$DRV" "$WORK/cross/a" "$WORK/cross/b" > /dev/null \
                    || { echo "FAIL [$tag $a] $x ($side) does not match $y"; FAILED=1; }
            done
        done
    done
}

corpus dims "$ROOT/integration-tests/synthc_dump/dims.x" 50 ${DIM_BODIES_ARGS:-1 2 3 5 6 12 13 3,7 4,6}
corpus axes "$ROOT/integration-tests/scripts/dim_axes_corpus.x" 224 ${DIM_AXES_ARGS-3,2 1,3 2,5 4,4}
corpus voices "$ROOT/integration-tests/scripts/dim_voices_corpus.x" 32 ${DIM_VOICES_ARGS-4,2 1,1 3,3 6,5 2,7 13,4}
CROSS="vvSpec=vvSpecOut" corpus flow "$ROOT/integration-tests/scripts/dim_flow_corpus.x" 50 ${DIM_FLOW_ARGS-2,4 1,1 3,3 5,2 6,5 4,13}

if [ "$FAILED" -eq 0 ]; then echo "dim bodies test: PASS"; else echo "dim bodies test: FAIL"; fi
exit "$FAILED"
