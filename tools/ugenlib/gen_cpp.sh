#!/usr/bin/env bash
# Regenerate the ugen library's C++ (app/ugenlib/u_<name>_static.cpp), which
# is checked in so that one configure builds the apps with the library
# linked in, with or without a compiler at run time.
#
#   tools/ugenlib/gen_cpp.sh           regenerate (after ugens.x, if stale)
#   tools/ugenlib/gen_cpp.sh --check   exit 1 if the checked-in C++ is not
#                                      what the current modules generate
#
# Needs a built tzpl_app (synthc itself is Tzopilotl, in lang/modules). Run
# it after changing a ugen, the ugen library, or synthc's code generation:
# run_ugenlib_cpp_test.sh fails until the C++ is regenerated. The language's
# random generator is seeded, since some defs (granulator) bake in values
# drawn when their graph is built.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
APP="${TZPL_BUILD_DIR:-$ROOT/build}/app/tzpl_app"
DEST="$ROOT/app/ugenlib"
CHECK=0
[ "${1:-}" = "--check" ] && CHECK=1

[ -x "$APP" ] || { echo "tzpl_app not built at $APP"; exit 1; }
WORK="$(mktemp -d /tmp/tzpl_ugenlib_cpp.XXXXXX)"
trap 'rm -rf "$WORK"' EXIT
mkdir -p "$WORK/src"

if [ "$CHECK" -eq 1 ]; then
    python3 "$ROOT/tools/ugenlib/gen_manifest.py" --check
else
    python3 "$ROOT/tools/ugenlib/gen_manifest.py"
fi

TZPL_LANG_SEED=0x7a91 TZPL_UGENLIB_GEN=1 TZPL_STATIC_PLUGIN_OUT="$WORK/src" TZPL_BUILD="$WORK/build" \
    "$APP" --nogui --no-audio -I "$ROOT/lang/modules" -I "$ROOT/bridge/modules" \
    "$ROOT/tools/ugenlib/export.x" >"$WORK/export.log" 2>&1 || true
if ! grep -q '^UGENLIB EXPORT OK' "$WORK/export.log"; then
    grep -E 'UGENLIB (FAIL|EXPORT)|rror' "$WORK/export.log" | head -20
    echo "the ugen library did not export"
    exit 1
fi
n="$(ls "$WORK/src" | wc -l | tr -d ' ')"

if [ "$CHECK" -eq 1 ]; then
    mkdir -p "$WORK/have"
    cp "$DEST"/*_static.cpp "$WORK/have/" 2>/dev/null || true
    if diff -rq "$WORK/have" "$WORK/src" >"$WORK/diff.txt"; then
        echo "app/ugenlib is up to date ($n defs)"
        exit 0
    fi
    head -20 "$WORK/diff.txt"
    echo "app/ugenlib differs from what the modules generate ($(wc -l < "$WORK/diff.txt" | tr -d ' ') files): run tools/ugenlib/gen_cpp.sh"
    exit 1
fi

mkdir -p "$DEST"
rm -f "$DEST"/*_static.cpp
cp "$WORK/src"/*_static.cpp "$DEST/"
echo "wrote $n defs to app/ugenlib"
