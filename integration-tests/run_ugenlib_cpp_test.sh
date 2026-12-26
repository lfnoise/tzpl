#!/usr/bin/env bash
# The ugen library's checked-in C++ (app/ugenlib) is what the current
# modules generate: tools/ugenlib/gen_cpp.sh --check. Regenerate with
# tools/ugenlib/gen_cpp.sh after changing a ugen, the library, or synthc's
# code generation.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
if bash "$ROOT/tools/ugenlib/gen_cpp.sh" --check; then
    echo "ugenlib cpp test: PASS"
else
    echo "ugenlib cpp test: FAIL"
    exit 1
fi
