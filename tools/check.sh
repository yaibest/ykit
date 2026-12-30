#!/bin/bash
# The check before a push (CLAUDE.md): the dependencies (fetched when YKit is not inside a ycode checkout), a build with
# ASan and UBSan, ctest (the units, the generators, a few pictures, a short fuzz run), the words' tables, the gallery's
# coverage of the parts, the rules, every picture in Release, and a longer fuzz run.
#   tools/check.sh            BUILD (build-check) and REL (build-check-rel) under the YKit folder; FUZZ_FRAMES (20000)
set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd)
BUILD=${BUILD:-$ROOT/build-check}
REL=${REL:-$ROOT/build-check-rel}
FRAMES=${FUZZ_FRAMES:-20000}
PY=${YKIT_TEST_PYTHON:-python3}
cd "$ROOT"
step() { local name=$1; shift; local t0=$SECONDS out; if out=$("$@" 2>&1); then echo "ok    $name ($((SECONDS - t0)) s)"; else echo "FAIL  $name"; tail -20 <<<"$out"; exit 1; fi; }

if [ ! -f "$ROOT/../cui/CMakeLists.txt" ]; then step "dependencies" tools/fetch-deps.sh; fi
SAN="-fsanitize=address,undefined -fno-omit-frame-pointer"
step "build (ASan, UBSan)" sh -c "cmake -S . -B '$BUILD' -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_FLAGS='$SAN' -DCMAKE_EXE_LINKER_FLAGS='-fsanitize=address,undefined' >/dev/null && cmake --build '$BUILD' -j8"
step "ctest" ctest --test-dir "$BUILD" --output-on-failure
step "YKit's words" "$PY" -I tools/gen-i18n.py --check
step "the gallery's words" sh examples/gen.sh --check
step "coverage of the parts" "$PY" -I tools/coverage.py
# the rules: YKit knows no program (it is given its words, marks and data); its sources include no program's headers
rules() {
    local bad
    bad=$(grep -rnE '#include "(ui|core|proto|client)/' src include examples tests | grep -v 'base/\|os/\|text/\|syntax/\|media/')
    [ -z "$bad" ] || { echo "a program's header included:"; echo "$bad" | head -5; return 1; }
    bad=$(grep -rnE '"(ycode|YCode|yremote|YRemote)' src include | grep -v '^\s*/\?\*')
    [ -z "$bad" ] || { echo "a program's name in a string:"; echo "$bad" | head -5; return 1; }
}
step "rules" rules
# inside a checkout YKit is built with the CUI beside it, its CI with deps.lock's: the same one, or CI is red after the push
lock() {
    [ -d "$ROOT/../cui" ] || return 0
    local here there
    here=$(git -C "$ROOT/../cui" rev-parse HEAD) there=$(awk '$1 == "cui" { print $3 }' deps.lock)
    [ "$here" = "$there" ] || { echo "deps.lock names CUI $there, checked here with $here: put that one in (and push CUI first)"; return 1; }
}
step "deps.lock names this CUI" lock
step "every picture (Release)" sh -c "rm -rf '$REL/shots' && mkdir -p '$REL/shots' && cmake -S . -B '$REL' -DCMAKE_BUILD_TYPE=Release >/dev/null && cmake --build '$REL' -j8 --target ykit_shots >/dev/null && '$REL/tests/ykit_shots' '$REL/shots' | tail -1 | grep -q '^ok:'"
step "fuzz ($FRAMES frames, ASan)" sh -c "out=\$('$BUILD/tests/ykit_fuzz' $FRAMES 4242 2>&1); echo \"\$out\" | tail -3; ! echo \"\$out\" | grep -qE 'share id|Sanitizer|runtime error'"
