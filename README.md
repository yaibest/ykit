<h1 align="center">YKit</h1>

<p align="center">
  <b>Components, looks and layout for native desktop apps in C99, built on <a href="https://github.com/yaibest/CUI">CUI</a>.</b><br>
  Rows, fields, menus, dialogs, splits, a tree, tabs, a terminal, a code editor, an agent's conversation parts,
  with themes, motion, right to left and every language your program speaks.
</p>

<p align="center">
  <a href="https://github.com/yaibest/ykit/actions/workflows/ci.yml"><img src="https://github.com/yaibest/ykit/actions/workflows/ci.yml/badge.svg" alt="ci"></a>
  <img src="https://img.shields.io/badge/C-99-blue" alt="C99">
  <img src="https://img.shields.io/badge/license-Apache--2.0-green" alt="Apache-2.0">
</p>

<p align="center"><img src="docs/images/hero.png" alt="The gallery's Agent page: tool rows, a message card, a request card" width="100%"></p>

What [ycode](https://github.com/yaibest/ycode) and YRemote build their windows from, so a row, a field, a menu or a
split looks and moves the same in both. Every picture on this page is the gallery (`examples/`), drawn headless by
CUI's software renderer: the same pictures the tests compare byte for byte.

## A tour

<table>
  <tr>
    <td width="50%"><img src="docs/images/controls.png" alt="Controls"><br><b>Controls</b>: switches, a stepper, segmented controls that slide, selects, check boxes, a date range</td>
    <td width="50%"><img src="docs/images/menus.png" alt="Menus"><br><b>Menus</b>: icons, shortcuts, checks, colors, a danger item; a menu of 200 scrolls inside the window</td>
  </tr>
  <tr>
    <td><img src="docs/images/workbench.png" alt="Workbench"><br><b>Workbench</b>: a tree of 300 rows and 20 tabs, only what is in view built; the Dock's handle</td>
    <td><img src="docs/images/layout.png" alt="Layout"><br><b>Layout</b>: a split that opens, maximizes and is dragged; a column's sections, folding with their counts</td>
  </tr>
  <tr>
    <td><img src="docs/images/editor.png" alt="Editor"><br><b>Editor</b>: a code editor, a document per pane: highlighting, carets, find, folds, completion</td>
    <td><img src="docs/images/terminal.png" alt="Terminal"><br><b>Terminal</b>: libghostty-vt's emulator in the theme's colors: styles, wide characters, 256 colors</td>
  </tr>
  <tr>
    <td><img src="docs/images/charts.png" alt="Charts"><br><b>Charts</b>: figures with their trends, stacked bars with a rate, a year's heat map, series colors</td>
    <td><img src="docs/images/overlays.png" alt="Overlays"><br><b>Overlays</b>: a long dialog scrolls in itself, its buttons always in sight; popovers, toasts, hover cards</td>
  </tr>
</table>

## Every language, and right to left

The languages are your program's. YKit carries only its own parts' words, falls back to English for a language it
has not, and takes a pack of yours for them. Two pseudo languages catch what translation breaks before a translator
does: en-XA (every word accented, 40 % longer, in brackets) and ar-XB (right to left, the layout mirrored).

<table>
  <tr>
    <td width="33%"><img src="docs/images/lang-zh.png" alt="Chinese"><br>简体中文: plurals, counts and times in the language</td>
    <td width="33%"><img src="docs/images/lang-xa.png" alt="en-XA"><br>en-XA: text 40 % longer, so cut or overflowing text shows</td>
    <td width="33%"><img src="docs/images/lang-rtl.png" alt="ar-XB"><br>ar-XB: right to left, the page mirrored</td>
  </tr>
</table>

## What is in it

| Header | Parts |
|---|---|
| `ykit/kit.h` | rows and their bands, group headers, fields, buttons, chips, menus, dialogs and modals, popovers, tooltips, toasts, switches, steppers, segmented controls, selects, setting rows, a file browser, loaders and skeletons, alerts, charts, tiles and the Dock |
| `ykit/look.h`, `theme.h`, `metrics.h` | the palette (Night and Day built in, more from theme files), line icons, the motion clock, text that fits, a row's text placement, and `kit_host`: what your program gives the kit |
| `ykit/split.h`, `stack.h` | a split that opens, closes, maximizes and floats when narrow; a column's sections |
| `ykit/tree.h`, `tabs.h`, `dockbar.h` | a tree's row, a strip's tab, the Dock's handle |
| `ykit/toolrow.h`, `msgcard.h`, `askcard.h`, `composer.h` | an agent's conversation: tool rows, message cards, request cards, the composer and its lists |
| `ykit/term.h` | a terminal (`ykit_term`, with libghostty-vt): bytes in and out through `kit_term_host` |
| `ykit/editor.h` | a code editor (`ykit_editor`, with ybase): what it needs of your program through `kit_editor_host` |
| `ykit/i18n.h` | the interface's text in the language chosen (a subset of Fluent), catalogs and packs |
| `ykit/tray.h` | a tray icon and its menu (macOS's menu bar, Windows' notification area) |

## Use

```cmake
add_subdirectory(third_party/cui)     # a target named cui
add_subdirectory(third_party/ykit)    # ykit; ykit_term, ykit_editor when asked for
target_link_libraries(app PRIVATE ykit)
```

```c
#include <ykit/look.h>
#include <ykit/kit.h>

kit_set_host(&(kit_host){ .keys = my_keys });   /* all optional */
kit_look_install(ui);                           /* once, before the first frame */

/* each frame */
kit_section(ui, "Appearance") {
    kit_setting_begin_ex(ui, "size", "Text size", &(kit_setting_opts){ .reset = size != 13 });
    kit_stepper(ui, "size-step", &size, 9, 24, 1);
    if (kit_setting_end(ui)) size = 13;   /* its Reset clicked */
}
```

<details>
<summary><b>Your program's words, in its languages</b></summary>

Write them in Fluent, a folder per language (`lang/locales/en-US/*.ftl` is the source), and generate a catalog of
your own; set the language by its tag, and CUI's words (calendars, the file browser) follow:

```sh
Y=third_party/ykit
$Y/tools/gen-i18n.py --src lang/locales --ids lang/tr_ids.h --table lang/tr_table.c \
    --name app --prefix TR_ --also $Y/src/i18n/locales     # --check in your tests
```

```c
#include "lang/tr_ids.h"            /* the enum TR_*, extern kit_tr_app */
kit_tr_set_locale("zh-CN");         /* the system's tag or the one chosen in your settings */
kit_tr_cui_strings(ui);             /* each frame: CUI's own words in that language */
cui_label(ui, kit_tr(&kit_tr_app, TR_settings_title));
/* with a variable: "{ $n } files", its plural by the language's rules */
kit_tr_fmt(buf, sizeof buf, &kit_tr_app, TR_files_count, 1, (kit_targ[]){ KIT_TN("n", 3) });
```

YKit's words in a language YKit has not: a pack of yours (`lang/kit/ja-JP/kit.ftl`).

```sh
$Y/tools/gen-i18n.py --for $Y/src/i18n/locales --src lang/kit --table lang/kit_pack.c --name app
```

```c
extern const kit_tr_pack kit_tr_pack_app[];  extern const int kit_tr_pack_app_count;
for (int i = 0; i < kit_tr_pack_app_count; i++)   /* once, at the start */
    kit_tr_add_pack(&kit_tr_kit, &kit_tr_pack_app[i]);
```

</details>

## The gallery

Every part on eighteen pages, in Night and Day, with YKit's words or the gallery's, in English, Chinese, Japanese (in
part) and the pseudo languages. Inside a ycode checkout YKit uses what is beside it (`../cui`, `../ybase`,
`../libuv`...); anywhere else fetch them first.

```sh
tools/fetch-deps.sh        # (outside a ycode checkout: build/deps, from deps.lock)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j8
build/examples/ykit_gallery zh-CN                # a language's tag; the system's when left out
```

Without ybase it builds the rest and says so on the Terminal and Editor pages (`YKIT_WITH_BASE`).

## Tests

```sh
ctest --test-dir build     # units, the generators, a few pictures, a short fuzz run
tools/check.sh             # before a push: all of it, 258 pictures, 20000 frames of fuzz
tools/shot-diff.sh base HEAD /tmp/a     # the pictures at HEAD (a worktree of it)
tools/shot-diff.sh capture /tmp/b       # ...and now, after a change
tools/shot-diff.sh compare /tmp/a /tmp/b
```

- **Pictures**: a refactor keeps every one byte for byte; a change that alters one says so. CI compares them with the
  base's on each pull request.
- **Fuzz**: `ykit_fuzz [frames] [seed]` drives the gallery with random pointer, keys, text and window sizes under ASan
  and UBSan. It has found real bugs already: ids shared in a frame, a calendar showing one month twice.
- **Coverage**: every public part is in the gallery (`tools/coverage.py`), so a new one is seen, pictured and fuzzed.

The rules for changing YKit are in [`CLAUDE.md`](CLAUDE.md); the changes in [`CHANGELOG.md`](CHANGELOG.md).

## License

Apache-2.0 ([`LICENSE`](LICENSE)). Parts are translated from Winc (Apache-2.0, before it changed license); see
[`NOTICE`](NOTICE).
