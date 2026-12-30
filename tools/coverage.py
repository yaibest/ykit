#!/usr/bin/env python3
"""Every public part of YKit is in the gallery (docs: ycode's docs/design/libs/ykit-gallery.md KG7): each function the
parts' headers declare is used somewhere in examples/ or tests/ (called, given as a callback, or through its macro:
kit_dialog(...) covers kit_dialog_begin_ex and kit_dialog_end). What is not a part to show is listed below, with why.

    tools/coverage.py          fail (and say which) when one is in neither
"""
import os
import re
import sys

KIT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# The headers of the parts. Not here: the terminal and the editor (their pages and their own tests drive them, and most
# of their functions are a program's plumbing: saving, the disk, test hooks), the tray (the system's menu bar, not a
# window), ykit/i18n.h and theme.h (tests/test_i18n.c, ycode's tests), metrics.h and icons.h (constants, the stroke
# rasterizer behind the icons).
PARTS = ["kit.h", "look.h", "split.h", "stack.h", "tree.h", "tabs.h", "dockbar.h", "toolrow.h", "msgcard.h", "askcard.h",
         "composer.h", "tilefx.h"]
NOT_PARTS = {
    # test hooks: what a self test asks
    "kit_glow_test_full": "a test's count", "kit_test_avatars": "a test's count", "kit_tile_test": "a test's count",
    "kit_test_press": "a test's hand",
    "kit_split_test_span": "a test's measure", "kit_split_test_squeezed": "a test's measure",
    # the motion clock and colors: tools for a program's own painted parts, not parts
    "kit_clock_start": "the motion clock", "kit_clock_linear": "the motion clock", "kit_clock_progress": "the motion clock",
    "kit_clock_between": "the motion clock", "kit_clock_done": "the motion clock",
    "kit_motion_freeze": "tests: every clock at one time", "kit_motion_on": "the Animations setting's state",
    "kit_over": "color math", "kit_segment_colors": "color math",
    # set up once by the program
    "kit_look_choose": "the program's themes", "kit_look_dark": "the look's state", "kit_host_get": "the host given",
    "kit_set_font_optical": "the program's fonts", "kit_stroke_draw": "the rasterizer behind every icon",
    # sizes worked out, a part's state: what a program asks while it lays its own things out
    "kit_card_body_guess": "a height before measuring", "kit_loader_width": "a loader's width", "kit_split_now": "the split being built",
    "kit_slot_nearest": "the Dock's drag math", "kit_slot_x_at": "the Dock's drag math", "kit_hovering": "a painted part's hover",
    "kit_level_chevron": "drawn by a program's own header; kit_group and the tree show it",
    "kit_tile_forget": "a project gone (its animations)",
}


def main():
    src = ""
    for d in ("examples", "tests"):
        for dp, _, fs in os.walk(os.path.join(KIT, d)):
            for f in fs:
                if f.endswith((".c", ".h")) and not re.search(r"(tr_table|tr_ids|_pack)\.[ch]$", f):
                    src += open(os.path.join(dp, f), encoding="utf-8").read()
    named = set(re.findall(r"\b(kit_[a-z0-9_]+)\b", src))
    funcs, macro_of = {}, {}
    for h in PARTS:
        t = open(os.path.join(KIT, "include", "ykit", h), encoding="utf-8").read()
        for m in re.finditer(r"^(?!#)[A-Za-z_][\w \*]*?\b(kit_[a-z0-9_]+)\s*\(", t, re.M):
            funcs.setdefault(m.group(1), h)
        for m in re.finditer(r"^#define (kit_[a-z0-9_]+)\((.*)$", t, re.M):   # a macro covers what its body calls
            for called in re.findall(r"\b(kit_[a-z0-9_]+)\s*\(", m.group(2)):
                macro_of.setdefault(called, set()).add(m.group(1))
    def covered(f):
        return f in named or bool(macro_of.get(f, set()) & named)
    missing = sorted(f for f in funcs if f not in NOT_PARTS and not covered(f))
    stale = sorted(f for f in NOT_PARTS if f not in funcs)
    for f in missing:
        print(f"coverage: {f} ({funcs[f]}) is in no gallery page or test: show it, or say in tools/coverage.py why not")
    for f in stale:
        print(f"coverage: {f} is listed in tools/coverage.py but is no public part any more")
    if missing or stale:
        return 1
    print(f"ok    coverage: {len(funcs) - len(NOT_PARTS)} public parts in the gallery, {len(NOT_PARTS)} listed as not parts")
    return 0


if __name__ == "__main__":
    sys.exit(main())
