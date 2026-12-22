# YKit

Components, looks and layout parts over [CUI](https://github.com/yaibest/CUI) (C99): what
[ycode](https://github.com/yaibest/ycode) and YRemote build their windows from, so a row, a field, a menu or a split
looks and moves the same in both.

- `ykit/theme.h`: a theme as a few tokens and the palette derived from them (Night and Day built in; more with
  `kit_themes_more_set`), blending as Winc does it.
- `ykit/look.h`: the palette handed to CUI's theme builder (`kit_look_install`, `kit_look_choose`), `kit_c`, line icons
  drawn by a stroke rasterizer, the motion clock (`ui_clock_*`, `kit_motion_enable`), text that fits (`kit_fit_text`),
  a row's text placement (`kit_text_top`), a painted part and its hover (`kit_painted`, `kit_hovering`), and
  **`kit_host`**: what the application gives the kit (its words, its shortcuts' text, makers' marks, code colors).
- `ykit/kit.h`: rows and their bands, group headers, fields, buttons, menus, dialogs, tooltips, switches, steppers,
  segmented controls, selects, setting rows, loaders, charts, chips, tiles, folds (`kit_fold_progress`, 160 ms).
- `ykit/split.h`: a split that opens, closes, maximizes and floats when narrow; `ykit/stack.h`: a column's
  sections (a folding header or a title, a body of its own height, the rest, or dragged).
- `ykit/metrics.h`: the sizes (rows, buttons, text), Winc's.
- `ykit/tray.h`: a tray icon and its menu (macOS's menu bar, Windows' notification area; none on Linux yet),
  beside a CUI window (its loop delivers the clicks) or alone (`kit_tray_run`). Moved here from ycode's `os/tray`.
- `ykit/i18n.h`: the interface's text in the language chosen (Fluent, a subset). The languages are the program's: its
  catalog has the ones it has, it says which is in use (`kit_tr_set_locale("zh-CN")`). YKit's own words and CUI's come
  in the languages YKit has (`src/i18n/locales/`), English for the others, unless the program gives a pack of them
  (`kit_tr_add_pack`). Pseudo languages (en-XA longer, ar-XB right to left) for testing.
- `ykit/tree.h`, `ykit/tabs.h`, `ykit/dockbar.h`: a tree's row, a strip's tab, the bottom Dock's handle and slots.
- `ykit/toolrow.h`: an agent's tool call as a conversation's row; `ykit/msgcard.h`: a message from another agent as a card;
  `ykit/askcard.h`: what an agent waits on the person for (a permission, questions) as a card; `ykit/composer.h`: the
  composer's input bar, the lists above it and its toolbar's chip menus.
- `ykit/term.h` (target `ykit_term`, with libghostty-vt): a terminal, bytes in and out through `kit_term_host`.
- `ykit/editor.h` (target `ykit_editor`, with ybase's `ytext`, `ysyntax`, `yos`): a code editor, a document per pane
  (highlighting, multiple carets, undo, find and replace, folds, typing's pairs and indents, word completion and a
  completion list, a background analysis thread); what it needs of the program (words, shortcuts, settings, the
  project's files and problems, saving) through `kit_editor_host` (`ykit/editor_host.h`). A program's own pieces of
  the editor (ycode's: reading files from its core, backups, links, blame) include `ykit/editor_internal.h`.

## Use

```cmake
add_subdirectory(third_party/cui)        # a target named cui
add_subdirectory(third_party/ykit)    # the target ykit
target_link_libraries(app PRIVATE ykit)
```

```c
#include <ykit/look.h>
#include <ykit/kit.h>

kit_set_host(&(kit_host){ .reset = my_reset_word, .keys = my_shortcut_text });   /* all optional */
kit_look_install(ui);   /* once, before the first frame */
```

A program's words: its `.ftl` files in `<dir>/<language>/` (the languages it has), generated into a catalog of its
own. It sets the language (`kit_tr_set_locale` with the system's tag or the one chosen in its settings); CUI's words
follow with `kit_tr_cui_strings(ui)` each frame. YKit's words in a language YKit has not: the program's pack.

```sh
Y=third_party/ykit
$Y/tools/gen-i18n.py --src lang/locales --ids lang/tr_ids.h --table lang/tr_table.c --name app --prefix TR_ \
    --also $Y/src/i18n/locales      # (--check in the tests: the tables are what the .ftl files make)
$Y/tools/gen-i18n.py --for $Y/src/i18n/locales --src lang/kit --table lang/kit_pack.c --name app   # lang/kit/ja-JP/kit.ftl
```

```c
extern const kit_tr_pack kit_tr_pack_app[];  extern const int kit_tr_pack_app_count;
for (int i = 0; i < kit_tr_pack_app_count; i++) kit_tr_add_pack(&kit_tr_kit, &kit_tr_pack_app[i]);   /* once */
kit_tr_set_locale("ja-JP");
```

```c
#include "lang/tr_ids.h"   /* the enum TR_*, extern kit_tr_app */
cui_label(ui, kit_tr(&kit_tr_app, TR_settings_title));
kit_tr_fmt(buf, sizeof buf, &kit_tr_app, TR_files_count, 1, (kit_targ[]){ KIT_TN("n", 3) });
```

The gallery (`examples/`): every part on eighteen pages (the Terminal and Editor pages when YKit has ybase), in Night and Day, with YKit's words or the gallery's, in English,
Chinese, Japanese (in part) and the pseudo languages: `build/examples/ykit_gallery [tag]`. Its pages pictured headless
(`tests/shots.c`) are what `tools/shot-diff.sh` compares before and after a change; `ykit_fuzz` drives them with
random input (under ASan: `ykit_fuzz 20000`).

Built on its own, with its tests and the pseudo languages. Inside a ycode checkout it uses what is beside it (`../cui`,
`../ybase`, `../libuv`...); anywhere else `tools/fetch-deps.sh` first fetches them into `build/deps` (`deps.lock`). Without
ybase it builds and tests the rest (`YKIT_WITH_BASE`).

```sh
tools/fetch-deps.sh        # (outside a ycode checkout)
cmake -S . -B build && cmake --build build && ctest --test-dir build
tools/check.sh             # everything before a push: ASan build, ctest, the words, the coverage, the rules, every picture, fuzz
tools/shot-diff.sh base HEAD /tmp/a && tools/shot-diff.sh capture /tmp/b && tools/shot-diff.sh compare /tmp/a /tmp/b
tools/gen-i18n.py          # after changing src/i18n/locales/ (generated: src/i18n/kit_tr_*)
```

Names keep the prefixes they had in ycode (`kit_`, `ui_`, `yc_`). The rules for changing it are in `CLAUDE.md`: a
refactor keeps the gallery's pictures byte for byte (`tools/shot-diff.sh`), a change that alters one says so, and a new
public part goes into the gallery in the same commit (`tools/coverage.py`).

License: Apache-2.0 (`LICENSE`); parts translated from Winc, see `NOTICE`.
