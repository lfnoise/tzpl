#!/usr/bin/env bash
# A remainder taken twice simplifies: (x - f(x)) - g(x - f(x)) becomes
# x - g(x) for f, g in floor, ceil, round (synthc/rewrite.x, issue #17).
# scripts/rounding_rewrite_check.x compiles each of the nine with rewrites
# on and off and counts the rounding calls in the generated C++.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
APP="${TZPL_BUILD_DIR:-$ROOT/build}/app/tzpl_app"
LOG=/tmp/rounding_rewrite.log
EXPECTED=9

[ -x "$APP" ] || { echo "tzpl_app not built at $APP"; exit 1; }
"$APP" --nogui --nrt /tmp/rounding_rewrite.wav --duration 0.01 -I "$ROOT/lang/modules" -I "$ROOT/bridge/modules" \
    "$ROOT/integration-tests/scripts/rounding_rewrite_check.x" >"$LOG" 2>&1 || true
grep -E '^(PASS|FAIL) ' "$LOG" || true
if grep -q '^FAIL ' "$LOG" || [ "$(grep -c '^PASS ' "$LOG")" -ne "$EXPECTED" ]; then
    echo "rounding rewrite test: FAIL (see $LOG)"; exit 1
fi
echo "rounding rewrite test: PASS"
