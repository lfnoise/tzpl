#!/usr/bin/env bash
# Signal operators (sign, bit ops, integer ops, bend, cmp, erf, gamma)
# against the interpreter's own functions, over i32, i64, f32 and f64, at 1,
# 5 and 8 channels, folded by the compiler, in scalar loops and in loops of
# 4 lanes. Each def outputs 0 where the two agree (forms_equiv --zero).
#   bash integration-tests/run_ops_test.sh
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="${TZPL_BUILD_DIR:-$ROOT/build}"
APP="$BUILD/app/tzpl_app"
DRV="$BUILD/integration-tests/forms_equiv"
WORK="${OPS_WORK:-/tmp/tzpl_ops}"
N="${OPS_JOBS:-6}"
[ -x "$APP" ] || { echo "tzpl_app not built at $APP"; exit 1; }
[ -x "$DRV" ] || { echo "forms_equiv not built at $DRV"; exit 1; }

rm -rf "$WORK"; mkdir -p "$WORK"
pids=()
for ((k = 0; k < N; ++k)); do
    OPS_SHARD=$k/$N SYNTHC_CORPUS_MODE=compile TZPL_BUILD="$WORK/b$k" "$APP" --nogui --no-audio \
        -I "$ROOT/lang/modules" -I "$ROOT/bridge/modules" "$ROOT/integration-tests/scripts/ops_check.x" > "$WORK/$k.log" 2>&1 &
    pids+=($!)
done
FAILED=0
for p in "${pids[@]}"; do wait "$p" || FAILED=1; done
built="$(cat "$WORK"/*.log | grep -c 'COMPILE OK' || true)"
if cat "$WORK"/*.log | grep -E 'COMPILE (FAIL|UNSUPPORTED)|rror:|Type error' | head -20 | grep .; then FAILED=1; fi
echo "$built defs built"
[ "$built" -gt 0 ] || FAILED=1
for ((k = 0; k < N; ++k)); do "$DRV" --zero "$WORK/b$k" || FAILED=1; done
# the vec defs must really have run 4 lanes
for op in 'sgn(' 'cmp3(' 'bend(' 'erf(' 'erfc(' 'lgamma(' 'tgamma(' 'idiv(' 'gcd(' 'lcm(' 'rol(' 'ror(' 'clo(' 'cto(' 'bitceil(' 'bitfloor(' 'onebit('; do
    grep -rhF "$op" "$WORK"/b*/cpp/*_vec_8_synth.cpp | grep -q 'x4' || { echo "FAIL: no vector form of $op was built"; FAILED=1; }
done
if [ "$FAILED" -ne 0 ]; then echo "FAIL: operators"; exit 1; fi
echo "PASS: operators"
