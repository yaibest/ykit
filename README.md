# cui-kit

Components, looks and layout parts over [CUI](https://github.com/yaibest/CUI) (C99): what
[ycode](https://github.com/yaibest/ycode) and YRemote build their windows from, so a row, a field, a menu or a split
looks and moves the same in both.

- `cuikit/theme.h`: a theme as a few tokens and the palette derived from them (Night and Day built in; more with
  `yc_themes_more_set`), blending as Winc does it.
- `cuikit/look.h`: the palette handed to CUI's theme builder (`ui_look_install`, `ui_look_choose`), `ui_c`, line icons
  drawn by a stroke rasterizer, the motion clock (`ui_clock_*`, `ui_motion_enable`), text that fits (`ui_fit_text`),
  a row's text placement (`ui_text_top`), a painted part and its hover (`ui_painted`, `ui_hovering`), and
  **`kit_host`**: what the application gives the kit (its words, its shortcuts' text, makers' marks, code colors).
- `cuikit/kit.h`: rows and their bands, group headers, fields, buttons, menus, dialogs, tooltips, switches, steppers,
  segmented controls, selects, setting rows, loaders, charts, chips, tiles, folds (`kit_fold_progress`, 160 ms).
- `cuikit/split.h`: a split that opens, closes, maximizes and floats when narrow; `cuikit/stack.h`: a column's
  sections (a folding header or a title, a body of its own height, the rest, or dragged).
- `cuikit/metrics.h`: the sizes (rows, buttons, text), Winc's.
- `cuikit/tray.h`: a tray icon and its menu (macOS's menu bar, Windows' notification area; none on Linux yet),
  beside a CUI window (its loop delivers the clicks) or alone (`kit_tray_run`). Moved here from ycode's `os/tray`.

## Use

```cmake
add_subdirectory(third_party/cui)        # a target named cui
add_subdirectory(third_party/cui-kit)    # the target cuikit
target_link_libraries(app PRIVATE cuikit)
```

```c
#include <cuikit/look.h>
#include <cuikit/kit.h>

kit_set_host(&(kit_host){ .reset = my_reset_word, .keys = my_shortcut_text });   /* all optional */
ui_look_install(ui);   /* once, before the first frame */
```

Names keep the prefixes they had in ycode (`kit_`, `ui_`, `yc_`). Rules for changing it are ycode's (its `CLAUDE.md`:
the interface rules, motion, sizes); a change that alters a picture says so, a refactor keeps ycode's screenshots byte
for byte (`tools/shot-diff.sh` there).

License: Apache-2.0 (`LICENSE`); parts translated from Winc, see `NOTICE`.
