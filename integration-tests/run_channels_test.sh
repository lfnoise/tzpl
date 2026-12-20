#!/usr/bin/env bash
# Each channel of a signal is on its own: functions of signals of n channels
# against the same functions made n times of one channel each, with the
# count written in and as an instantiation argument, at 3 and 5 channels
# (scripts/channels_check.x). Each def outputs 0 (forms_equiv --zero).
#   bash integration-tests/run_channels_test.sh
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="${TZPL_BUILD_DIR:-$ROOT/build}"
APP="$BUILD/app/tzpl_app"
DRV="$BUILD/integration-tests/forms_equiv"
WORK="${CHANNELS_WORK:-/tmp/tzpl_channels}"
JOBS="${CHANNELS_JOBS:-8}"
[ -x "$APP" ] || { echo "tzpl_app not built at $APP"; exit 1; }
[ -x "$DRV" ] || { echo "forms_equiv not built at $DRV"; exit 1; }

rm -rf "$WORK"; mkdir -p "$WORK"
shard() {   # mode, channels, shard k/n
    d="$WORK/$1$2_${3%/*}"
    CHANNELS_SHARD="$3" SYNTHC_CORPUS_MODE=$1 SYNTHC_ARGS=$2 TZPL_BUILD="$d" "$APP" --nogui --no-audio \
        -I "$ROOT/lang/modules" -I "$ROOT/bridge/modules" "$ROOT/integration-tests/scripts/channels_check.x" > "$d.log" 2>&1 || true
    "$DRV" --zero "$d" > "$d.zero" 2>&1 || true
}
export -f shard; export WORK APP ROOT DRV
for n in 3 5; do for mode in compile compilesym; do for ((k = 0; k < 4; ++k)); do echo "$mode $n $k/4"; done; done; done |
    xargs -P "$JOBS" -L 1 bash -c 'shard "$0" "$1" "$2"'
FAILED=0
if cat "$WORK"/*.log | grep -E 'COMPILE (FAIL|UNSUPPORTED)|[Ee]rror' | cut -c1-240 | sort -u | head -40 | grep .; then FAILED=1; fi
for n in 3 5; do for mode in compile compilesym; do
    echo "$mode $n: $(cat "$WORK/$mode$n"_*.log | grep -c 'COMPILE OK' || true) defs built"
    for z in "$WORK/$mode$n"_*.zero; do
        if grep -v 'ZERO PASS' "$z"; then FAILED=1; fi
        grep -q 'ZERO PASS' "$z" || FAILED=1
    done
done; done
if [ "$FAILED" -ne 0 ]; then echo "FAIL: channels"; exit 1; fi
echo "PASS: channels"
