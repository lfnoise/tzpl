#!/usr/bin/env bash
# Symbolic dimensions in the front end (devplans/DYNAMIC_DIMS_DESIGN.md step 1):
# graphs built with `arg` carry symbolic shapes, their arguments and the
# recorded conditions; synthc compiles them or says what it does not compile
# yet, and a graph of numbers compiles as before. Output against scripts/dim_shapes_check.expected.
#   bash integration-tests/run_dim_shapes_test.sh [--update]
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
APP="${TZPL_BUILD_DIR:-$ROOT/build}/app/tzpl_app"
SCRIPT="$ROOT/integration-tests/scripts/dim_shapes_check.x"
EXP="$ROOT/integration-tests/scripts/dim_shapes_check.expected"
[ -x "$APP" ] || { echo "tzpl_app not built at $APP"; exit 1; }
out="$("$APP" --nogui --no-audio -I "$ROOT/lang/modules" -I "$ROOT/bridge/modules" "$SCRIPT" 2>&1 \
       | grep -v -e '^mlockall failed' -e '^Failed to change thread priority')" || true
if [ "${1:-}" = "--update" ]; then printf '%s\n' "$out" > "$EXP"; echo "updated"; exit 0; fi
if diff -u "$EXP" <(printf '%s\n' "$out"); then echo "dim shapes test: PASS"; else echo "dim shapes test: FAIL"; exit 1; fi
