#!/usr/bin/env bash
# The general body of a def with instantiation arguments against the same
# def with the sizes written in (devplans/DYNAMIC_DIMS_DESIGN.md, steps 3 and 4).
#
# For each argument tuple, every def of synthc_dump/dims.x that the general
# body compiles is built twice: its general body with the tuple as its
# default arguments (mode compilesym), and as an ordinary def with those
# numbers in place of the arguments (mode compile, SYNTHC_ARGS).
# forms_equiv requires the same samples. Where the tuple breaks one of the
# def's conditions, the general body must refuse it (`shapes`) and the def
# with the numbers written in must not build: REFUSED lines.
#   bash integration-tests/run_dim_bodies_test.sh
#   DIM_BODIES_ARGS="5 3,7" checks other tuples.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
APP="${TZPL_BUILD_DIR:-$ROOT/build}/app/tzpl_app"
DRV="${TZPL_BUILD_DIR:-$ROOT/build}/integration-tests/forms_equiv"
MODS=(-I "$ROOT/lang/modules" -I "$ROOT/bridge/modules" -I "$ROOT/examples")
SRC="$ROOT/integration-tests/synthc_dump/dims.x"
MIN=30    # general bodies expected at a tuple that breaks no condition

[ -x "$APP" ] || { echo "tzpl_app not built at $APP"; exit 1; }
[ -x "$DRV" ] || { echo "forms_equiv not built at $DRV"; exit 1; }

FAILED=0
for a in ${DIM_BODIES_ARGS:-1 2 3 5 6 12 13 3,7 4,6}; do
    WORK="/tmp/tzpl_dim_bodies_$a"
    rm -rf "$WORK"
    for mode in compilesym compile; do
        out="$(SYNTHC_ARGS=$a SYNTHC_CORPUS_MODE=$mode TZPL_LANG_SEED=0x7a91 TZPL_BUILD="$WORK/$mode" \
               "$APP" --nogui --no-audio "${MODS[@]}" "$SRC" 2>&1)" || true
        # a general body that does not compile as C++ is a failure; a def
        # with numbers written in may fail (a broken condition)
        if [ "$mode" = compilesym ] && echo "$out" | grep -q "COMPILE FAIL"; then
            echo "$out" | grep "COMPILE FAIL" | sed "s/^/[$a] /"; FAILED=1
        fi
    done
    # the references of the defs that have a general body
    mkdir -p "$WORK/ref/dylib"
    for f in "$WORK"/compilesym/dylib/*; do
        stem="$(basename "$f" | sed 's/_r[0-9]*\..*$//')"
        cp "$WORK"/compile/dylib/"$stem"_r* "$WORK/ref/dylib/" 2>/dev/null || true
    done
    res="$(TZPL_RNG_SEED=0x5eed "$DRV" "$WORK/compilesym" "$WORK/ref")" || FAILED=1
    echo "$res" | grep -v '^PASS ' | sed "s/^/[$a] /"
    n="$(echo "$res" | grep -c '^PASS ' || true)"
    r="$(echo "$res" | grep -c '^REFUSED ' || true)"
    [ $((n + r)) -ge "$MIN" ] || { echo "FAIL [$a] expected at least $MIN general bodies, got $n and $r refused"; FAILED=1; }
done

if [ "$FAILED" -eq 0 ]; then echo "dim bodies test: PASS"; else echo "dim bodies test: FAIL"; fi
exit "$FAILED"
