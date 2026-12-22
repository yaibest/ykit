#!/bin/bash
# YKit's dependencies for a build of it alone (deps.lock) into build/deps/third_party: CUI, ybase, and ycode's
# third_party/ (sparse: libuv, yyjson, xz-embedded, wuffs, libghostty-vt), laid out as in a ycode checkout, so
# cmake/deps.cmake finds them the same way. Already there at the right commit: nothing done.
# Inside a ycode checkout this is not needed: YKit uses the copies next to it (../cui, ../ybase, ../libuv...).
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
OUT=$ROOT/build/deps
T=$OUT/third_party
mkdir -p "$T"
read_lock() { awk -v n="$1" '$1 == n { print $2, $3 }' "$ROOT/deps.lock"; }

clone_at() {   # clone_at <dir> <url> <rev> [sparse paths...]
    local dir=$1 url=$2 rev=$3
    shift 3
    if [ "$(git -C "$dir" rev-parse HEAD 2>/dev/null)" = "$rev" ]; then return; fi
    rm -rf "$dir"
    git clone -q --filter=blob:none --no-checkout "$url" "$dir"
    if [ $# -gt 0 ]; then git -C "$dir" sparse-checkout set --no-cone "$@"; fi
    git -C "$dir" checkout -q "$rev"
    echo "deps: $(basename "$dir") $rev"
}

read -r URL REV <<<"$(read_lock cui)";   clone_at "$T/cui" "$URL" "$REV"
read -r URL REV <<<"$(read_lock ybase)"; clone_at "$T/ybase" "$URL" "$REV"
read -r URL REV <<<"$(read_lock ycode)"
clone_at "$OUT/ycode" "$URL" "$REV" /third_party/libuv/ /third_party/yyjson/ /third_party/xz-embedded/ /third_party/wuffs/ \
    /third_party/libghostty-vt/
for d in libuv yyjson xz-embedded wuffs libghostty-vt; do
    rm -rf "${T:?}/$d"
    ln -s "../ycode/third_party/$d" "$T/$d"
done
echo "deps: in $T"
