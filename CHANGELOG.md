# YKit changes

0.x: a minor version may change the interface; every such change is listed here.

## 0.35.2 (2027-01-02)

- **Ctrl+V pastes in a terminal on Windows**, as in Windows Terminal (Ctrl+Shift+V still does): it went to the shell as ^V,
  and the shell of another computer then read that computer's clipboard, not this one's. The menu says Ctrl+V there.

## 0.35.1 (2027-01-02)

- **A `kit_dialog` block left by a `return`** no longer takes the padding and the scroll from every dialog after it: the
  depth of open dialogs starts again with each frame. Leaving the block that way is still wrong (its end is not run).

## 0.35.0 (2026-12-31)

- **Web addresses in a terminal** (`kit_term_host.link`): with ⌘ held (Ctrl off macOS) the one under the pointer is
  underlined and a click opens it; also from the menu (`kit_term_look.open_link`). One of its text, over the rows the
  terminal wrapped it on, or one its program linked (OSC 8). Without `link` nothing changes. `kit_term_url_at`: where the
  address is in a text.

## 0.34.0 (2026-12-30)

Needs the CUI whose fields, menus and dialogs take their surface from the theme (`cui_theme.field`, `cui_key_take`).

- **One surface for everything that floats**: menus, dropdowns, popovers, tooltips, floating cards, dialogs and the
  settings window have the same color, line, shadow and corners, made from any theme's colors so that they stand off what
  is under them (`popup_bg`, `popup_border`, and in them `popup_hover`, `popup_rule`, `inset`, `field_*`, `button_*`,
  `error_fill`, `check_border` of the palette). `kit_lightness`: a color as it is seen. Menus and popovers have a radius
  of 10, dialogs 14, fields 7; a menu's row is 28 high (`KIT_MENU_ROW`), a boxed field 32 (`KIT_FIELD_H`).
- **The chosen one's tick is at the end of its row**, in the accent; nothing is kept free before the names.
  `kit_menu_keep_check_column` is gone (it kept that place): take the call out.
- **A dialog is one of five sizes** (`kit_dialog_opts.size`, `kit_modal_opts.size`: `KIT_DIALOG_ASK`, `_FORM`, `_PICK`,
  `_LONG`, `_WIDE`). A dialog without a size and without a width is 420 wide (it was 440). `.width` still works.
  `.fill`: the body is the caller's, for a list that scrolls by itself.
- **A long form in two columns** (`kit_dialog_main`, `kit_dialog_side`, `kit_dialog_spare`), one under the other in a
  narrow window; `kit_dialog_head` for a `kit_modal` laid out by the caller.
- **A form's fields** (`kit_form`, `kit_form_hint`, `kit_form_switch`): name, field and line under it as one group.
- **Cards of two kinds** (`kit_card_box`: set in the page or floating) and a part set into one (`kit_well`).
- A project's tile in a menu's row (`kit_menu_item_opts.tile`). A menu higher than sixteen rows (`kit_menu_opts.max_height`).
- Pictures: every page with a menu, a field or an overlay looks different (Menus, Overlays, Fields, Controls, Settings,
  Agent, Layout); the others as before.

## 0.33.0 (2026-12-30)

- **Levels** (`kit_band_of`, `kit_level_x`, `kit_level_chevron`, `KIT_LEVEL_*`): where the chevron and the content of a row
  stand in anything that folds, one place for the files' tree, a group's header, a stack's section, a tool row and a
  program's own headers. The chevron is inside what lights up under the pointer; what folds in what folds is
  `KIT_CHILD_INDENT` further in, chevron and all.
- **Changed**: `kit_group` takes `level` and `flush` (its band the row's whole width) in place of `chevron_x` and `box_x`.
  A group's chevron and title stand 4 px further left (18 and 28 from the row's left, where the files' tree has them),
  a check box 2 and the title after it 5.
- `kit_tool_row.keep`: room kept free at a row's end for buttons laid over it while it is hovered, so that nothing moves.
- Fixed: a part of a split that floats (`float_open`) was closed by a click in a menu, a popover or a dialog opened from it.
- A split remembers 24 dividers (8): past eight the next one could not be dragged.
- `kit_icon_button_on` answers `kit_test_press`, as the other icon buttons do.

## 0.32.0 (2026-12-28)

- **Bytes in hex** (`kit_hex`): offsets, hex and text, read only, for a file that is not text.

## 0.31.0 (2026-12-28)

- **A repository's commits with their branches' lines** (`kit_commit_graph`): merges, branch and tag names, author and
  date; a click or Enter opens one. `kit_commit_refs` makes git's names short enough for a row.

## 0.30.0 (2026-12-28)

- **A picture before and after** (`kit_image_compare`): beside each other, each with its size, or a divider dragged over
  them when they are of one size; one that is not there says why. Its words: `kit-compare-beside`, `kit-compare-divider`.

## 0.29.0 (2026-12-28)

Needs the CUI that has upstream's of 2026-12-28 merged (`cui_menu_look.max_h`, the calendar's words in `cui_strings`).

- The calendars' other tooltips (over the months and the years, and the title's) are in the interface language:
  `kit-prev-year` … `kit-back-to-days`. A language pack of a program can say them too.
- **A list's picked row in view** (`kit_reveal_row`): for a list the keys move in, virtual ones too.
- Fixed: in the editor's completion list the row picked with the keys did not scroll into view past the ninth.
- A text that wraps (`kit_text`) breaks a long word at the edge whether `.anywhere` is set or not, as it did: a mistake in
  our CUI made it so for every text, upstream's has it for the ones that ask.
- Every page looks as before.

## 0.28.0 (2026-12-28)

- **A small question before something is deleted** (`kit_confirm`): under its button, what goes, what becomes of it,
  Cancel and the action. Enter answers while no text field has the keyboard (not the Enter that opened it), Escape or a
  press elsewhere does not. When its words change while it is open (its row is another thing's now) it closes. Its own
  words: `kit-cancel`, `kit-confirm`.
- **A time, a date and the days of a week** (`kit_time_field`, `kit_date_field`, `kit_weekdays`): typed or picked, what is
  typed read leniently (`kit_time_parse`, `kit_date_parse`) and written back in one form.
- **Names and values, a line each** (`kit_pairs`, `kit_pair_list`): variables or headers, each with its field and value; a
  name twice, not one, or missing is said under its line; secrets in dots with an eye; a stored value the program has not
  here stays as it was until typed again (`kit_pairs_add_kept`); lines pasted become rows (`kit_pairs_add_lines`).
- `kit_test_press`: a self test presses the next button, link or icon button by its id or label.

## 0.27.1 (2026-12-28)

- Two search fields in one window (`kit_search_field`) no longer share the id of their magnifier: CUI said so once in a
  debug build, and what one had the other had too.

## 0.27.0 (2026-12-28)

- **A tool row can wear an icon of the program's choice** (`kit_tool_row.glyph`, a `CUI_ICON_*`): in the kind's place and
  in the same colors, for a tool that none of the kinds stands for. NULL, as in a row filled with zeros, is the kind's own.

## 0.26.0 (2026-12-25)

Needs CUI's `cui_window_visible`.

- **Loops go on in a window beside the one in use** (`kit_anim_on`, `kit_anim_time`, `kit_wake_anim`): they stopped as soon
  as the window lost the focus, though it was on screen, and looked stuck. Now they stop only when nobody can see the
  window (minimized, hidden, on macOS wholly covered too). Without the focus they ask for at most `KIT_ANIM_AWAY_FPS`
  (15) frames a second.

## 0.25.1 (2026-12-24)

- **The terminal on Windows copies with Ctrl+C while something is selected** (Windows Terminal's rule): the selection goes
  with it, and the next Ctrl+C interrupts the program as before. It used to interrupt and lose the selection.
  Ctrl+Shift+C copies as before.
- The terminal's menu says the keys that work in it off macOS (Ctrl+Shift+V, not the program's Ctrl+V).

## 0.25.0 (2026-12-24)

- **The grip that drags a section's height is a part of its own** (`kit_grip`, `kit_grip_height`, `kit_grip_strip`,
  `kit_grip_lit`), for a part that is not a section. Two clicks on it give the height back to the caller (`*drag` 0), and a
  click alone sets nothing.
- `kit_stack_section.grip_plain`: a foot's grip with no line until the pointer is on it. A `KIT_SEC_TITLE` section with
  `KIT_SEC_DRAG` is dragged by its foot (it was not dragged at all). A foot's grip folds with its section.
- A small tile (`kit_tile.bar`, under 30) that is the current one is drawn smaller, its ring within its own room: in the
  Dock's scrolling row the ring was cut off above and below.

## 0.24.0 (2026-12-23)

Needs ybase 0.6.0 (`text/mdedit.h`).

- A document without the editor's view (`src/editor/doc.c`): `kit_editor_doc_open`, `kit_editor_doc`, `_path`, `_text`,
  `_select`, `_replace`, `_copy`, `_keys`, `_pass`, `_menu`. A program draws the text its own way (a formatted view) and
  moves the caret in it; the undo, clipboard, saving, backups and conflicts with the disk stay the editor's.
  `_menu` asks the program's own paste first.
- Return in a Markdown document: lists and quotes go on, are left and are numbered again by ybase's `yb_md_enter`, the
  same rules a formatted view asks; "- " inside a code fence is no list any more. With several carets as before.

## 0.23.0 (2026-12-23)

- **A group's tile says its name** (`kit_tile.initials`, on one line) over a row of its projects' colors, the current one
  longer: two groups are told apart. Without a name, the colors two by two as before.
- **`kit_tile.mini[]` has no picture**: a color each.

## 0.22.0 (2026-12-23)

- **`kit_tile.stack` is gone**: a group's tile is always its frame with small squares, so it is never taken for a project's.
  `mini[].on` puts a ring round the current project's square. The frame is easier to see on a dark ground.
- `kit_tile_cell_paint` is tighter; `KIT_TILE_CELL_TOP`, `kit_tile_cell_height` and `kit_tile_cell_lines` size its cells.
- `kit_term_host.paste`: the program sees to a paste first (asks about one of several lines), then calls `kit_term_paste`.
- A terminal under a dialog or a menu does not take the keys (it did, though it only kept the focus): what is typed is
  the dialog's.
- `kit_file_browser`: `.multi`, `.drag`, `.generation`, `.select`, `.rename` / `.rename_cap`, passed on to CUI's browser:
  several entries selected, dragged out, renamed in place, the folder read again. Off, nothing changes.

## 0.21.0 (2026-12-23)

Needs CUI with `cui_markdown_opts.code_link` and `cui_strings.alert` (yaibest, 2026-12-23).

- **`kit_card_body` and `kit_msg_card` take the body's Markdown options (`md`, a `cui_markdown_opts`) in place of
  `code_block` and `code_user`**: a program's code links and read only tasks hold in a card too. Size and color stay YKit's.
- The names of Markdown's alerts ("> [!NOTE]") in English and Chinese.

## 0.20.0 (2026-12-23)

- `kit_tile` for a group of projects: `group` with `mini[]` (its first few as small squares), `stack` (one project's tile
  standing for its group), `chevron` (it opens a menu). `kit_tile_cell_paint`: a tile with its name on two lines under it,
  for a grid. `kit_dock_separator`. A tile without them is drawn as before.

## 0.19.0 (2026-12-23)

Needs CUI with `cui_file_browser_opts.version` (yaibest, 2026-12-23).

- `kit_file_browser_opts.version`: the folder is listed again when it changes, for a lister that learns by itself that
  the folder changed (another machine's). The rows stay until the answer comes, and the entry selected is kept.

## 0.18.0 (2026-12-23)

Needs CUI with the caret that stands still in a window without the focus (yaibest, 2026-12-23).

- Loops (what turns, sweeps or breathes while work goes on) have a clock of their own: `kit_anim_time`, `kit_wake_anim`,
  `kit_anim_on`, `KIT_ANIM_FPS` (look.h). They run with the Animations setting on and their window in front, at most 30
  frames a second; otherwise they ask for no frame, stand where they were and go on from there. The loaders, the glow,
  the sweep, the shimmer, a tab's busy mark, the tiles' spinner and the placeholders' breath use it. A window left behind
  another while agents work asked for 30 frames a second; now it asks for none (ycode: 29.8 to 0.2 frames/s).
  **A caller of `kit_paint_loader`, `kit_paint_sweep` or `kit_tool_row_paint` passes `kit_anim_time(ui)`, not
  `cui_time(ui)`, and asks for frames with `kit_wake_anim`.**
- `kit_paint_sweep` with the Animations setting off draws the text once (it left a lighter band standing in it);
  `kit_shimmer` is that sweep (30 frames a second; it was CUI's, at the display's rate).
- A terminal waiting for its first output no longer asks for frames once "Starting" is in.

## 0.17.1 (2026-12-22)

- The gallery's programs link on Linux: its `YB_APP` is compiled into each program, not kept in its archive (GNU ld
  reads archives once, in order, and ybase asks for it after the gallery's archive is read). Found by the first CI run.

## 0.17.0 (2026-12-22)

Needs CUI with the two-month range calendar's fix (yaibest 7cb351e).

- Built on its own with the terminal and the editor: `cmake/deps.cmake` takes CUI, ybase and the C libraries from
  beside YKit (inside a ycode checkout) or from `build/deps` (`tools/fetch-deps.sh`, `deps.lock`); `YKIT_WITH_BASE`
  off builds the rest. (`YKIT_CUI_DIR` is gone: `YKIT_THIRD_PARTY`.)
- The gallery's Terminal page (`ykit_term` fed fixed bytes: colors, styles, wide characters, the 256 colors) and Editor
  page (`ykit_editor` with two made-up files through the gallery's `kit_editor_host`); a page that says so when YKit was
  built without them. 258 pictures, about 35 s in Release.
- `tools/coverage.py`: every function of the parts' headers is used in the gallery or the tests (called, as a callback
  or through its macro); what is not a part is listed with why. The gallery now shows the 20 parts it lacked (a
  floating card, a body alone, a reply's actions, a toast with a button, tooltips and a hover card, the image viewer,
  items' bands, the painted sweep, fade, loader and glow, a lifted tab, the tree's guides, a section that hides, a split
  maximized, the tool kinds' marks, `kit_actions`, `kit_distinct_folder`).
- `tools/check.sh` (everything before a push), `CLAUDE.md` (the rules), `.github/workflows/ci.yml` (macOS and Linux;
  the pictures compared with the base's on macOS).
- Fixed: `kit_card_body`'s selection and markdown took fixed ids (`"sel"`, `"md"`): two bodies in one frame shared
  them. They are under the body's id now. (`ykit_fuzz` found it, as it found CUI's calendar.)
- Fixed: `ykit/editor_host.h` used `yb_link` without its header.

## 0.16.0 (2026-12-22)

Needs CUI with `cui_paint_rtl` (yaibest's CUI, 2026-12-22).

- Right to left (a box around it with `CUI_DIRECTION_RTL`): `kit_breadcrumb` draws the first part at the right and its
  chevron pointing left; `kit_segmented` / `kit_segmented_in` put the first segment at the right, the raised one and
  the pointer's segment found from the right too (the direction is kept from paint for the next frame's hit test).
- The gallery: five more pages (Data, Layout, Workbench, Agent, Stress; `examples/gallery_pages2.c`): the list card,
  JSON, a picture, the file browser over 500 made-up entries, tiles and the Dock, avatars; a split that opens and is
  dragged, a column's sections; a tree of 300 rows and tabs (only the rows in view built), the Dock's handle; tool rows,
  a message card, a request card, the composer with its "@" and "/" lists and a chip menu; 500 long paths, an
  unbreakable id, 30 buttons, a select of 200 at the window's edge.
- `tests/shots.c`: 234 pictures (the long pages whole, the composer's lists, the stress page at 600x400), about 28 s in
  Release. `tests/fuzz_gallery.c` (`ykit_fuzz [frames] [seed]`): random input over every page, language, theme and
  host, the window resized; 2000 frames under `ctest`.

## 0.15.0 (2026-12-22)

- The gallery (`examples/`, `YKIT_BUILD_EXAMPLES`, on when YKit is built on its own): eleven pages (Language, Look,
  Rows, Fields, Buttons, Controls, Settings, Menus, Overlays, Feedback, Charts) as a library (`ykit_gallery_ui`) for the
  interactive `ykit_gallery` and for `tests/shots.c`; its words its own catalog (`examples/locales`: en-US, zh-CN,
  ja-JP in part) with a pack for YKit (`examples/kitpack`: some of YKit's words in Japanese), the way a program has
  them (`examples/gen.sh`).
- `tests/shots.c` (`ykit_shots`): 154 pictures, every page in Night and Day, YKit's words and the gallery's, at
  1240x820 and 900x700, the other languages and the open menus, dialogs and popovers (600x400 too); about 15 s in
  Release. `tools/shot-diff.sh` (capture, compare, base): before and after a change, byte for byte.
- Fixed: the stroke icons' masks were one cache for every `cui_ctx`; a second context (a window, a test's next
  picture) drew the first one's textures (solid boxes on the software renderer) and could destroy them through the
  wrong context. Now each entry is its context's, and `kit_look_install` forgets those left at a freed context's
  address (`tests/test_contexts.c`).
- The pseudo languages: en-XA accents only from Latin-1 and Latin Extended-A (the rarer letters drew as nothing in
  CUI's fonts); ar-XB marks each piece of text with U+200F instead of overriding each word (CUI laid those out as
  runs of their own).

## 0.14.1 (2026-12-22)

- `ykit/i18n.h` includes no CUI (`kit_tr_cui_strings` takes a `struct cui_ctx *`): a part of a program without a
  window (ycode's tray, in its resident process) may use the catalogs.
- The generated tables include `<ykit/i18n.h>` (were `"ykit/i18n.h"`).
- `kit_host.count`: a host may word some kinds only; one it writes nothing for is YKit's ("3 waiting").

## 0.14.0 (2026-12-22)

The languages are the program's (0.13.0 had one list for all, YKit's): which there are and which is in use.

- Each catalog has the languages it has (`kit_tr_catalog.langs`: tag, plural rules, direction, table), its folders
  under its `locales/`. Gone: `ykit/i18n_locales.h`, `KIT_LOCALE_*`, `KIT_TR_LOCALES`, `src/i18n/locales.txt`,
  `kit_tr_locales`, `kit_tr_locale_at`, `kit_tr_tag`, `kit_tr_native_name` (a language's name is the program's words).
- `kit_tr_set_locale(const char *tag)` (was an index): the tag as a system gives it is fine (`zh_CN.UTF-8`);
  `kit_tr_locale` gives it back tidied. Each catalog takes the same tag, else the same language (zh-TW: zh-CN), else
  en-US; a message missing there comes from the next table down, with that table's plural rules (English's text,
  English's plurals). `kit_tr_lang_of(catalog)`: the tag its text comes in now.
- `kit_tr_rtl(catalog)` (was of the language): whether the table that catalog uses is right to left.
- `kit_tr_match(tag, tags, n)`: a system's tag against the program's languages.
- `kit_tr_plural_category(kit_plural, n)` (was by language).
- `kit_tr_add_pack`: a program's text for another catalog (YKit's words in a language YKit has not, or its own
  wording), ahead of that catalog's own table; by the messages' names, so a pack outlives a change of the catalog.
  `tools/gen-i18n.py --for <catalog's src>` makes one. At most `KIT_TR_PACKS_MAX` (8) per catalog.
- `tools/gen-i18n.py`: a language's plural rules and direction come from its table `LANGS` (by the first part);
  `--pseudo` / `--pseudo-if MACRO` per catalog. `KIT_TR_PSEUDO` is YKit's own now (PRIVATE): a program's catalog and
  YKit's need not agree.

## 0.13.0 (2026-12-21)

- `ykit/i18n.h`: the interface's text in the language chosen, a subset of Fluent, from ycode's (`src/ui/lang/tr.c`).
  Catalogs (`kit_tr_catalog`): YKit's own, and each program's, made by `tools/gen-i18n.py` (now YKit's, with
  arguments); one list of languages for all (`src/i18n/locales.txt`, `KIT_LOCALE_*` in the generated
  `ykit/i18n_locales.h`) and one language in use (`kit_tr_set_locale`, `kit_tr_match`, `kit_tr_epoch`, `kit_tr_rtl`).
  `kit_tr_cui_strings`: CUI's own words (calendars, a diff's folded rows, the file browser) in that language;
  `kit_tr_month_short`.
- YKit's own words (`src/i18n/locales/<language>/kit.ftl`, en-US and zh-CN): what `kit_host`'s `reset`, `elapsed` and
  `count` left NULL now says, in the language in use, instead of English or a bare number (a section's count reads
  "3 waiting"); `kit_term_look.starting` NULL says "Starting…". A program that gives them sees no change.
- `kit_theme_label`: the built-in themes' names in the language in use (Night, Day), the others' own.
- Pseudo languages for testing (`YKIT_PSEUDO_LOCALES`, on when YKit is built on its own): en-XA (accented, 40 %
  longer, bracketed) and ar-XB (right to left), made from en-US by the generator.
- YKit builds on its own (the CUI beside it, `YKIT_CUI_DIR`) with its tests (`YKIT_BUILD_TESTS`): `tests/test_i18n.c`
  and `tests/test_gen_i18n.py` under `ctest`.

## 0.12.0 (2026-12-21)

- `kit_term_host.reply`: the emulator's replies to its program's queries (cursor position, device attributes, colors)
  go here, apart from what the person typed (`write`); NULL sends them through `write` as before. A program sharing one
  shell between windows can tell them apart: a window in the background answering the shell's queries is not typing.
- `kit_term_reattach`: a focused terminal claims the size again once it has opened (`KIT_TERM_CLAIM` after
  `KIT_TERM_OPEN`), since attaching again no longer has to take it.

## 0.11.1 (2026-12-21)

- `ykit_editor` is built only when the program sets `YKIT_EDITOR` (before, also whenever ybase's `ytext` was there).

## 0.11.0 (2026-12-21)

- `ykit/composer.h`: the composer's parts: the input bar (`kit_composer`: CUI's chat composer in the kit's look, at
  most 40 % of the pane, the running light round it), the lists floating above it (`kit_float_list_begin`) and their
  rows (`kit_mention_row_paint`, `kit_command_row_paint`), a toolbar chip with a menu above it (`kit_chip_menu_begin`).
  From ycode's composer, drawn the same.

## 0.10.0 (2026-12-21)

- `ykit/askcard.h`: a request card in the composer's place (`kit_ask_card`: a floating popup's look fading in over 180
  ms; `kit_ask_body`: its body scrolling past the program's share of the pane), a button showing the key that answers
  the same (`kit_key_button`), and a question's option as a row (`kit_choice_row`: its number, label, description, a
  tick). From ycode's request card and question form, drawn the same.

## 0.9.0 (2026-12-21)

- `ykit/msgcard.h`: a message card (`kit_msg_card_build`: who it is from as a chip, facts after it and on a second row,
  the body as markdown folded at `KIT_CARD_BODY_SHUT` with the fold link, a note, the program's links), and its body
  alone (`kit_card_body`, `kit_card_body_guess`). From ycode's cards of messages between threads, drawn the same.

## 0.8.0 (2026-12-21)

- `ykit/toolrow.h`: an agent's tool call (or a step of its work) as a conversation's row (`kit_tool_row_paint`: the
  chevron, the kind's icon `kit_tool_icon` / `KIT_TK_*`, a state's mark or a role's avatar, the verb and its object,
  shimmering while it runs, something dim at the right). From ycode's conversation, drawn the same.
- `kit_editor_host.steady_caret` is now `steady`: besides the caret, the editor's overlay scrollbar shows only while
  hovered (no timed fade), for pictures compared byte for byte.

## 0.7.0 (2026-12-20)

- `ykit/editor.h` (the `ykit_editor` target, when the program has ybase's `ytext`; `YKIT_EDITOR` builds it before ybase
  is added): ycode's code editor, a document per pane (`kit_editor_use`, `kit_editor_view`), with all it asks of the
  program in `kit_editor_host` (`ykit/editor_host.h`: messages by name with variables, the commands' shortcuts and
  settings, the code's size, the languages, the project's file index, folder listings, problems and change marks
  borrowed for the frame, saving, translating, navigation, a toast, and the program's own pieces: links, blame,
  formatting, asking its agent, backups and putting a document away). `ykit/editor_internal.h` is for those pieces
  (the document type and the current document, `D`). From ycode's editor, drawn and behaving the same; its names
  `kit_editor_*` (ycode's `ui_editor_*`, `ui_doc_status`, `YC_EDITOR_SLOTS`, `ui_smooth_caret` before).

## 0.6.0 (2026-12-20)

- `ykit/term.h` (the `ykit_term` target, when the program gives libghostty-vt's target as `YKIT_GHOSTTY`; it also needs
  ybase's `ymedia`): a terminal (`kit_term`): bytes in (`kit_term_feed`), bytes out and its size through `kit_term_host`,
  drawn with `kit_term_view` and the program's words in `kit_term_look`; the selection, keys, the mouse and the wheel to a
  program that tracks them, bracketed paste, Kitty images, an input method's composition, its title, bell and
  notifications. From ycode's terminal, drawn and behaving the same.

## 0.5.0 (2026-12-20)

- `ykit/dockbar.h`: the bottom Dock's handle (`kit_dock_handle_paint`: dots in the program's colors, breathing while
  running, "+N", lit, a ring going out, as a notch) and its slots while a tile is dragged (`kit_slot_nearest`,
  `kit_slot_x_at`). From ycode's Dock, drawn the same. (The Dock's tiles and rail, `kit_tile`, `kit_dock_*`, and the
  panes, `split.h`, `stack.h`, were YKit's already.)

## 0.4.0 (2026-12-20)

- `ykit/tabs.h`: a strip's tab (`kit_tab_paint`, `kit_tab_lift_paint` for the one dragged, `kit_tab_width`,
  `kit_tab_close_rect`, `KIT_TAB_CHROME`, `KIT_TAB_DIVIDER`); the icon is the program's. From ycode's tab strip, drawn the
  same.

## 0.3.0 (2026-12-20)

- `ykit/tree.h`: a tree's row (`kit_tree_row_paint`: band, indent guides, chevron, the program's icon, the label, a
  letter or a dot at the right; `kit_tree_guides`, `kit_tree_icon_x`, `kit_tree_label_x`). From ycode's file tree,
  drawn byte for byte the same.

## 0.2.1 (2026-12-20)

- No `yc_` name left inside: the kit calls its own `kit__snprintf` directly.

## 0.2.0 (2026-12-20)

- Renamed: the repository `cui-kit` is `ykit` (GitHub redirects the old URL), the CMake target `cuikit` is `ykit`,
  the headers are under `ykit/` (was `cuikit/`).
- Every public name is `kit_` / `KIT_`: the `yc_*`, `ui_*`, `YC_*` and `UI_*` names are now `kit_*` / `KIT_*` with
  these exceptions, to avoid two names meeting: `ui_section*` → `kit_stack_section*`, `yc_badge` → `kit_badge_colors`,
  `yc_over` → `kit_argb_over` (`ui_over` → `kit_over`), `ui_stroke` → `kit_stroke_draw` (the type `yc_stroke` →
  `kit_stroke`).
- `ykit/version.h`: `YKIT_VERSION_MAJOR/MINOR/PATCH`.

## 0.1.0 (2026-12-19)

- The components, looks and layout parts taken out of ycode; the tray (`tray.h`).
