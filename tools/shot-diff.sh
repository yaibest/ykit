#!/bin/bash
# The gallery's pages pictured (tests/shots.c) before and after a change, compared byte for byte (docs: ycode's
# docs/design/libs/ykit-gallery.md KG4). A pure refactor changes no picture; a change that alters one says so.
#
#   tools/shot-diff.sh capture <dir> [build dir] [filter]   pictures into <dir> (builds ykit_shots in Release first)
#   tools/shot-diff.sh compare <a> <b>                      every picture of <a> the same in <b>; a difference image
#                                                           per differing one in <b>/diff/ (when Python has PIL)
#   tools/shot-diff.sh base <ref> <dir> [filter]            capture at another commit (a worktree of it, removed after)
#
# Typical: tools/shot-diff.sh base HEAD /tmp/a && (change) && tools/shot-diff.sh capture /tmp/b && \
#          tools/shot-diff.sh compare /tmp/a /tmp/b
# The pictures are taken the same day: CUI's calendars ring today (the date range's).
set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd)
PY=${YKIT_TEST_PYTHON:-python3}

capture() {
    local out=$1 build=${2:-${TMPDIR:-/tmp}/ykit-shots-build} filter=${3:-}
    cmake -S "$ROOT" -B "$build" -DCMAKE_BUILD_TYPE=Release -DYKIT_BUILD_EXAMPLES=OFF -DYKIT_BUILD_TESTS=ON > "$build.log" 2>&1 \
        && cmake --build "$build" -j8 --target ykit_shots >> "$build.log" 2>&1 || { echo "FAIL  build (see $build.log)"; return 1; }
    rm -rf "$out" && mkdir -p "$out"
    "$build/tests/ykit_shots" "$out" $filter > "$out.log" 2>&1
    local rc=$?
    tail -1 "$out.log"
    return $rc
}

compare() {
    local a=$1 b=$2 bad=0 n=0 f rel
    rm -rf "$b/diff"
    for f in "$a"/*.png; do
        [ -e "$f" ] || continue
        rel=$(basename "$f")
        n=$((n + 1))
        if [ ! -f "$b/$rel" ]; then echo "MISSING $rel"; bad=1; continue; fi
        if ! cmp -s "$f" "$b/$rel"; then
            echo "DIFFERS $rel"
            bad=1
            mkdir -p "$b/diff"
            "$PY" -I - "$f" "$b/$rel" "$b/diff/$rel" <<'EOF' 2>/dev/null
import sys
from PIL import Image, ImageChops
a, b = Image.open(sys.argv[1]).convert("RGB"), Image.open(sys.argv[2]).convert("RGB")
if a.size == b.size:
    d = ImageChops.difference(a, b).point(lambda v: 255 if v else 0)
    print("        at", d.getbbox())
    Image.blend(a, d, 0.6).save(sys.argv[3])
else:
    print("        sizes", a.size, b.size)
EOF
        fi
    done
    for f in "$b"/*.png; do [ -e "$f" ] && [ ! -f "$a/$(basename "$f")" ] && echo "NEW     $(basename "$f")"; done
    [ $bad = 0 ] && echo "ok    $n pictures the same"
    return $bad
}

base() {
    local ref=$1 out=$2 filter=${3:-} wt
    wt=$(mktemp -d "${TMPDIR:-/tmp}/ykit-base.XXXXXX")
    git -C "$ROOT" worktree add -q --detach "$wt" "$ref" || return 1
    # (the worktree builds against the same CUI as this checkout: YKIT_CUI_DIR)
    local rc=0
    # (its dependencies: this checkout's, as cmake/deps.cmake found them here; YKIT_CUI_DIR for a commit before 0.17)
    local tp
    tp=$(sed -n 's/^YKIT_THIRD_PARTY:PATH=//p' "${TMPDIR:-/tmp}/ykit-shots-build/CMakeCache.txt" 2>/dev/null)
    [ -n "$tp" ] || tp=$( [ -f "$ROOT/../cui/CMakeLists.txt" ] && cd "$ROOT/.." && pwd || echo "$ROOT/build/deps/third_party")
    (cd "$wt" &&
        cmake -S . -B "$wt/build" -DCMAKE_BUILD_TYPE=Release -DYKIT_BUILD_EXAMPLES=OFF -DYKIT_BUILD_TESTS=ON "-DYKIT_THIRD_PARTY=$tp" "-DYKIT_CUI_DIR=$tp/cui" \
            > "$wt/build.log" 2>&1 && cmake --build "$wt/build" -j8 --target ykit_shots >> "$wt/build.log" 2>&1) || rc=1
    if [ $rc = 0 ]; then
        rm -rf "$out" && mkdir -p "$out"
        "$wt/build/tests/ykit_shots" "$out" $filter > "$out.log" 2>&1 || rc=1
        tail -1 "$out.log"
    else
        echo "FAIL  build at $ref (see $wt/build.log)"; tail -5 "$wt/build.log"
    fi
    git -C "$ROOT" worktree remove --force "$wt"
    return $rc
}

case ${1:-} in
    capture) shift; capture "$@" ;;
    compare) shift; compare "$@" ;;
    base) shift; base "$@" ;;
    *) sed -n '2,13p' "$0"; exit 2 ;;
esac
