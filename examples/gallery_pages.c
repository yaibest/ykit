/* YKit's gallery: the pages (step 3 of docs/design/libs/ykit-gallery.md: Language, Look, Rows, Fields, Buttons,
 * Controls, Settings, Menus, Overlays, Feedback, Charts). Each shows a part's states side by side; the data is made
 * up here, from fixed formulas (the pictures must come out the same each time). */
#include "gallery_ui.h"

#include <ykit/look.h>
#include <ykit/kit.h>
#include <ykit/theme.h>
#include <stdio.h>
#include <string.h>

/* ---- helpers ---- */

/* a demo's box: a small dim title over the group color */
static void demo_begin(cui_ctx *ui, const char *title) {
    cui_column_begin(ui, &(cui_box){ .width = CUI_FILL, .gap = 8 });
    kit_text(ui, title, .tone = KIT_TONE_DIM, .small = true);
    cui_column_begin(ui, &(cui_box){ .width = CUI_FILL, .pad = 14, .gap = 10, .radius = 8, .bg = kit_c(kit_pal()->group_bg) });
}
static void demo_end(cui_ctx *ui) { cui_box_end(ui); cui_box_end(ui); }
#define DEMO(ui, title) for (int g__d = (demo_begin((ui), (title)), 1); g__d; g__d = 0, demo_end(ui))

/* a label and its value on one line */
static void pair(cui_ctx *ui, const char *label, const char *value) {
    cui_row(ui, .width = CUI_FILL, .gap = 12) {
        cui_box(ui, .width = CUI_PX(220)) { kit_text(ui, label, .tone = KIT_TONE_MUTED); }
        kit_text(ui, value, .fill = true);
    }
}

/* the page's `open` (a picture of an open menu, dialog...): done on its first frame, once */
static bool opening(gallery *g, int what) {
    if (g->open != what || g->opened_page == g->page) return false;
    g->opened_page = g->page;
    return true;
}

/* ---- Language ---- */

static void page_language(cui_ctx *ui, gallery *g) {
    (void)g;
    DEMO(ui, G(lang_in_use)) {
        pair(ui, G(lang_in_use), kit_tr_locale());
        pair(ui, G(lang_gallery), kit_tr_lang_of(&kit_tr_gallery));
        pair(ui, G(lang_kit), kit_tr_lang_of(&kit_tr_kit));
        pair(ui, G(lang_direction), kit_tr_rtl(&kit_tr_gallery) ? G(direction_rtl) : G(direction_ltr));
    }
    DEMO(ui, G(lang_plurals)) {
        static const int ns[] = { 0, 1, 2, 5, 21, 1000 };
        for (size_t i = 0; i < sizeof ns / sizeof ns[0]; i++) {
            char n[16];
            snprintf(n, sizeof n, "%d", ns[i]);
            pair(ui, n, GF(files, KIT_TN("n", ns[i])));
        }
        kit_text(ui, G(lang_platform), .tone = KIT_TONE_MUTED);
    }
    DEMO(ui, G(lang_units)) {
        static const long long counts[] = { 980, 9800, 104528, 1500000, 2300000000LL };
        static const int secs[] = { 45, 190, 3725 };
        char line[160] = "", one[32];
        for (size_t i = 0; i < sizeof counts / sizeof counts[0]; i++) {
            kit_count_text(one, sizeof one, counts[i]);
            if (i) strncat(line, "  \xc2\xb7  ", sizeof line - strlen(line) - 1);
            strncat(line, one, sizeof line - strlen(line) - 1);
        }
        kit_text(ui, line, .mono = true);
        line[0] = 0;
        for (size_t i = 0; i < sizeof secs / sizeof secs[0]; i++) {
            kit_duration_text(one, sizeof one, secs[i]);
            if (i) strncat(line, "  \xc2\xb7  ", sizeof line - strlen(line) - 1);
            strncat(line, one, sizeof line - strlen(line) - 1);
        }
        kit_text(ui, line);
    }
    DEMO(ui, G(lang_fallback)) { kit_text(ui, G(only_english), .fill = true); }
    DEMO(ui, G(lang_ykit_words)) {
        char themes[96];
        snprintf(themes, sizeof themes, "%s  \xc2\xb7  %s", kit_theme_label(kit_theme_default(true)), kit_theme_label(kit_theme_default(false)));
        kit_text(ui, themes);
        char months[256] = "";
        for (int m = 0; m < 12; m++) {
            if (m) strncat(months, " ", sizeof months - strlen(months) - 1);
            strncat(months, kit_tr_month_short(m), sizeof months - strlen(months) - 1);
        }
        pair(ui, G(lang_months), months);
    }
    kit_section(ui, NULL) {   /* a setting row's reset word and a duration: YKit's, or the host's */
        kit_setting_begin_ex(ui, "g-reset", G(set_size), &(kit_setting_opts){ .reset = true });
        char d[32];
        kit_duration_text(d, sizeof d, 190);
        kit_text(ui, d, .tone = KIT_TONE_MUTED);
        kit_setting_end(ui);
    }
}

/* ---- Look ---- */

typedef struct { const char *name; kit_color c; } swatch;

static void paint_swatches(cui_ctx *ui, cui_rect r, void *user) {
    const kit_palette *p = kit_pal();
    swatch s[] = {
        { "frame_bg", p->frame_bg }, { "sidebar_bg", p->sidebar_bg }, { "editor_bg", p->editor_bg }, { "popup_bg", p->popup_bg },
        { "group_bg", p->group_bg }, { "border", p->border }, { "separator", p->separator }, { "hover", p->hover },
        { "text", p->text }, { "text_muted", p->text_muted }, { "text_dim", p->text_dim }, { "accent", p->accent },
        { "accent_fill", p->accent_fill }, { "selection", p->selection }, { "error", p->error }, { "warning", p->warning },
        { "git.modified", p->git[KIT_GIT_MODIFIED] }, { "git.added", p->git[KIT_GIT_ADDED] }, { "git.deleted", p->git[KIT_GIT_DELETED] },
        { "git.conflict", p->git[KIT_GIT_CONFLICT] },
    };
    (void)user;
    int n = (int)(sizeof s / sizeof s[0]), cols = 4;
    float cw = r.w / (float)cols, ch = 44;
    for (int i = 0; i < n; i++) {
        float x = r.x + (float)(i % cols) * cw, y = r.y + (float)(i / cols) * ch;
        cui_draw_rect(ui, (cui_rect){ x, y + 6, 32, 32 }, CUI_CORNERS(6), kit_c(s[i].c));
        cui_draw_rect_border(ui, (cui_rect){ x, y + 6, 32, 32 }, CUI_CORNERS(6), (cui_color){ 0, 0, 0, 0 }, kit_c(p->border), 1);
        cui_draw_text(ui, CUI_FONT_MONO, 11, (cui_vec2){ x + 40, kit_text_top(ui, CUI_FONT_MONO, 11, y + 6, 32) }, kit_c(p->text_muted), s[i].name, -1);
    }
}

static void paint_icons(cui_ctx *ui, cui_rect r, void *user) {
    (void)user;
    cui_color c = kit_c(kit_pal()->text_muted), a = kit_c(kit_pal()->accent);
    float x = r.x + 16, y = r.y + 16, step = 36;
#define AT(i) (x + (float)((i) % 14) * step), (y + (float)((i) / 14) * step)
    int i = 0;
    kit_icon_sidebar(ui, AT(i), true, c); i++;
    kit_icon_files(ui, AT(i), 1, c); i++;
    kit_icon_search(ui, AT(i), 1, c); i++;
    kit_icon_git(ui, AT(i), 1, c); i++;
    kit_icon_sessions(ui, AT(i), 1, c); i++;
    kit_icon_plus(ui, AT(i), 12, c); i++;
    kit_icon_close(ui, AT(i), 10, c); i++;
    kit_icon_maximize(ui, AT(i), false, c); i++;
    kit_icon_maximize(ui, AT(i), true, c); i++;
    kit_icon_chevron(ui, AT(i), 6, 0, c); i++;
    kit_icon_chevron(ui, AT(i), 6, 1.5707963f, c); i++;
    kit_icon_more(ui, AT(i), c); i++;
    kit_icon_add_file(ui, AT(i), c); i++;
    kit_icon_add_folder(ui, AT(i), c); i++;
    kit_icon_refresh(ui, AT(i), 0, c); i++;
    kit_icon_collapse_all(ui, AT(i), c); i++;
    kit_icon_locate(ui, AT(i), c); i++;
    kit_icon_gear(ui, AT(i), c); i++;
    kit_icon_check(ui, AT(i), 12, a); i++;
    kit_icon_code(ui, AT(i), c); i++;
    kit_icon_split(ui, AT(i), c); i++;
    kit_icon_eye(ui, AT(i), c); i++;
    kit_icon_clear_results(ui, AT(i), c); i++;
    kit_icon_expand_all(ui, AT(i), c); i++;
    kit_icon_ignored_files(ui, AT(i), c); i++;
    kit_icon_replace(ui, AT(i), false, c); i++;
    kit_icon_replace(ui, AT(i), true, c); i++;
    kit_icon_regex(ui, AT(i), c); i++;
    kit_icon_checkbox(ui, AT(i), -1, a, kit_c(kit_pal()->border), kit_c(kit_pal()->text_on_accent)); i++;
    kit_icon_checkbox(ui, AT(i), 0, a, kit_c(kit_pal()->border), kit_c(kit_pal()->text_on_accent)); i++;
    kit_icon_checkbox(ui, AT(i), 1, a, kit_c(kit_pal()->border), kit_c(kit_pal()->text_on_accent)); i++;
    kit_icon_open_file(ui, AT(i), c); i++;
    kit_icon_discard(ui, AT(i), c); i++;
    kit_icon_branch(ui, AT(i), c); i++;
    kit_icon_worktree(ui, AT(i), c); i++;
    kit_icon_folder_line(ui, AT(i), c); i++;
    kit_icon_history(ui, AT(i), c); i++;
    kit_icon_filter(ui, AT(i), c); i++;
    kit_icon_terminal(ui, AT(i), c); i++;
    kit_icon_word_bracket(ui, AT(i), 18, c); i++;
#undef AT
}

typedef struct { float width; } fit_demo;

static void paint_fit(cui_ctx *ui, cui_rect r, void *user) {
    const fit_demo *f = user;
    static const char path[] = "~/Projects/ycode/third_party/ykit/src/editor/analysis.c";
    char out[128];
    kit_fit_text(ui, CUI_FONT_BODY, KIT_FONT, path, f->width, true, out, sizeof out);
    const kit_palette *p = kit_pal();
    cui_draw_rect(ui, (cui_rect){ r.x, r.y, f->width, r.h }, CUI_CORNERS(4), kit_c(p->hover));
    cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT, (cui_vec2){ r.x, kit_text_top(ui, CUI_FONT_BODY, KIT_FONT, r.y, r.h) }, kit_c(p->text), out, -1);
}

static void paint_baseline(cui_ctx *ui, cui_rect r, void *user) {
    (void)user;
    const kit_palette *p = kit_pal();
    static const float hs[] = { 22, 26, 32 };
    float y = r.y;
    for (int i = 0; i < 3; i++) {
        cui_draw_rect(ui, (cui_rect){ r.x, y, r.w, hs[i] }, CUI_CORNERS(4), kit_c(p->hover));
        cui_draw_rect(ui, (cui_rect){ r.x, y + hs[i] / 2, r.w, 1 }, CUI_CORNERS(0), kit_c(p->separator));
        kit_icon_gear(ui, r.x + 14, kit_icon_center_y(ui, KIT_FONT, y, hs[i]), kit_c(p->text_muted));
        cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT, (cui_vec2){ r.x + 30, kit_text_top(ui, CUI_FONT_BODY, KIT_FONT, y, hs[i]) }, kit_c(p->text),
                      G(look_baseline), -1);
        y += hs[i] + 8;
    }
}

static void page_look(cui_ctx *ui, gallery *g) {
    (void)g;
    DEMO(ui, G(look_palette)) { kit_painted(ui, "g-swatches", CUI_FILL, CUI_PX(5 * 44), paint_swatches, NULL, 0); }
    DEMO(ui, G(look_icons)) { kit_painted(ui, "g-icons", CUI_FILL, CUI_PX(3 * 36 + 4), paint_icons, NULL, 0); }
    DEMO(ui, G(look_fit)) {
        kit_text(ui, G(look_fit_note), .tone = KIT_TONE_MUTED, .small = true);
        static const float ws[] = { 420, 260, 160, 90 };
        for (int i = 0; i < 4; i++) {
            fit_demo f = { ws[i] };
            cui_push_id_int(ui, i);
            kit_painted(ui, "g-fit", CUI_FILL, CUI_PX(24), paint_fit, &f, sizeof f);
            cui_pop_id(ui);
        }
    }
    DEMO(ui, G(look_distinct)) {   /* the folders that tell same-named files apart (a tab's second name) */
        static const char *const paths[3] = { "src/ui/main.c", "src/core/main.c", "tests/main.c" };
        for (int i = 0; i < 3; i++) {
            const char *others[2] = { paths[(i + 1) % 3], paths[(i + 2) % 3] };
            char folder[64];
            kit_distinct_folder(paths[i], others, 2, folder, sizeof folder);
            pair(ui, paths[i], folder);
        }
    }
    DEMO(ui, G(look_baseline)) { kit_painted(ui, "g-baseline", CUI_PX(260), CUI_PX(22 + 26 + 32 + 16), paint_baseline, NULL, 0); }
}

/* ---- Rows ---- */

typedef struct { char text[64]; bool selected, focused, hovered; int level; } row_paint;

static void paint_row(cui_ctx *ui, cui_rect r, void *user) {
    const row_paint *w = user;
    kit_row_band(ui, r, w->selected, w->focused, w->hovered);
    cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT, (cui_vec2){ w->level ? kit_level_x(kit_band_of(r), w->level) : r.x + 22, kit_text_top(ui, CUI_FONT_BODY, KIT_FONT, r.y, r.h) },
                  kit_c(kit_pal()->text), w->text, -1);
}

static void paint_items(cui_ctx *ui, cui_rect r, void *user) {   /* kit_item_band: rows in a popup (kit_item_color their tint) */
    (void)user;
    const kit_palette *p = kit_pal();
    cui_draw_rect(ui, r, CUI_CORNERS(8), kit_c(p->popup_bg));
    static const bool sel[3] = { false, true, true }, foc[3] = { true, true, false }, hov[3] = { true, false, false };
    for (int i = 0; i < 3; i++) {
        cui_rect row = { r.x + 4, r.y + 4 + (float)i * 26, r.w - 8, 26 };
        kit_item_band(ui, row, sel[i], foc[i], hov[i]);
        kit_color c = kit_item_color(sel[i], foc[i], hov[i]);
        cui_draw_rect(ui, (cui_rect){ row.x + row.w - 22, row.y + 8, 10, 10 }, CUI_CORNERS(2), kit_c(c.a > 0 ? (kit_color){ c.r, c.g, c.b, 1 } : p->text_dim));
        cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT, (cui_vec2){ row.x + 10, kit_text_top(ui, CUI_FONT_BODY, KIT_FONT, row.y, row.h) }, kit_c(p->text),
                      i == 0 ? G(row_hovered) : i == 1 ? G(row_selected) : G(row_unfocused), -1);
    }
}

static void row(cui_ctx *ui, const char *id, const char *text, bool selected, bool focused, bool hovered, int level) {   /* level: how deep under a group, 0 under none */
    row_paint w = { "", selected, focused, hovered, level };
    snprintf(w.text, sizeof w.text, "%s", text);
    kit_painted(ui, id, CUI_FILL, CUI_PX(KIT_TREE_ROW), paint_row, &w, sizeof w);
}

/* a group's header and its rows, `level` deep; `in`: what is under it after its own rows, so high */
static float rows_group(cui_ctx *ui, gallery *g, int k, int level, float in) {
    const int n = k ? 3 : 6;
    char count[8];
    float fold;
    snprintf(count, sizeof count, "%d", n);
    if (kit_group(ui, "g-group", g->fold[k], &fold, .title = k ? G(rows_other) : G(rows_group), .count = count, .count_pill = k == 1, .box = KIT_NO_BOX, .level = level) == KIT_HIT_ROW)
        g->fold[k] = !g->fold[k];
    if (kit_fold_begin(ui, fold, g->fold[k], (float)n * KIT_TREE_ROW + in)) {   /* (end only after a begin that was true) */
        for (int i = 0; i < n; i++) {
            cui_push_id_int(ui, i);
            row(ui, "g-row", GF(rows_row, KIT_TN("n", i + 1)), k == 0 && i == 1, true, false, level + 1);
            cui_pop_id(ui);
        }
        if (k == 0) {   /* one that folds in one that folds: a level further in */
            cui_push_id(ui, "in");
            g->fold_in = rows_group(ui, g, 1, level + 1, 0);
            cui_pop_id(ui);
        }
        kit_fold_end(ui);
    }
    return KIT_TREE_ROW + fold * (float)n * KIT_TREE_ROW;
}

static void page_rows(cui_ctx *ui, gallery *g) {
    DEMO(ui, G(rows_group)) {
        cui_column(ui, .width = CUI_FILL) rows_group(ui, g, 0, 0, g->fold_in);
    }
    DEMO(ui, G(rows_states)) {
        row(ui, "g-s0", G(row_plain), false, true, false, 0);
        row(ui, "g-s1", G(row_hovered), false, true, true, 0);
        row(ui, "g-s2", G(row_selected), true, true, false, 0);
        row(ui, "g-s3", G(row_unfocused), true, false, false, 0);
    }
    DEMO(ui, G(rows_items)) { kit_painted(ui, "g-items", CUI_PX(320), CUI_PX(3 * 26 + 8), paint_items, NULL, 0); }
}

/* ---- Fields ---- */

static void page_fields(cui_ctx *ui, gallery *g) {
    DEMO(ui, G(fields_field)) {
        kit_field_begin(ui, "g-field", g->field_focus, 28);
        kit_field_text(ui, "g-field-text", g->field, sizeof g->field, G(fields_placeholder), false, 28, &g->field_focus);
        if (kit_tool(ui, "g-case", KIT_TOOL_CASE, g->case_on, true, 0, NULL, 22, 22)) g->case_on = !g->case_on;
        if (kit_tool(ui, "g-word", KIT_TOOL_WORD, g->word_on, true, 0, NULL, 22, 22)) g->word_on = !g->word_on;
        kit_tool(ui, "g-regex", KIT_TOOL_REGEX, true, true, 0, NULL, 22, 22);
        kit_field_end(ui);
    }
    DEMO(ui, G(fields_input)) {
        kit_input(ui, "g-in", g->input, sizeof g->input, .placeholder = G(fields_placeholder));
        kit_input(ui, "g-framed", g->framed, sizeof g->framed, .framed = true);
        kit_input(ui, "g-disabled", g->framed, sizeof g->framed, .framed = true, .disabled = true);
        kit_text(ui, G(fields_password), .tone = KIT_TONE_MUTED, .small = true);
        kit_input(ui, "g-key", g->key, sizeof g->key, .framed = true, .password = true);
    }
    DEMO(ui, G(fields_area)) { kit_textarea(ui, "g-area", g->area, sizeof g->area, .framed = true, .height = 80); }
    DEMO(ui, G(fields_search)) { kit_search_field(ui, "g-search", g->search, sizeof g->search, G(fields_search_ph), false, NULL); }
}

/* ---- Buttons ---- */

static void page_buttons(cui_ctx *ui, gallery *g) {
    (void)g;
    DEMO(ui, G(buttons_text)) {
        cui_row(ui, .gap = 8, .wrap = true) {
            kit_button(ui, "g-b0", G(btn_tinted), KIT_BUTTON_TINTED, true);
            kit_button(ui, "g-b1", G(btn_neutral), KIT_BUTTON_NEUTRAL, true);
            kit_button(ui, "g-b2", G(btn_ghost), KIT_BUTTON_GHOST, true);
            kit_button(ui, "g-b3", G(btn_primary), KIT_BUTTON_PRIMARY, true);
            kit_button(ui, "g-b4", G(btn_danger), KIT_BUTTON_DANGER, true);
        }
        cui_row(ui, .gap = 8, .wrap = true) {
            kit_button(ui, "g-d0", G(btn_disabled), KIT_BUTTON_TINTED, false);
            kit_button(ui, "g-d3", G(btn_disabled), KIT_BUTTON_PRIMARY, false);
            kit_button_ex(ui, "g-tipped", G(btn_neutral), KIT_BUTTON_NEUTRAL, true, G(ov_tip));   /* (with a tooltip) */
        }
    }
    DEMO(ui, G(buttons_tools)) {
        cui_row(ui, .gap = 6, .wrap = true, .align = CUI_ALIGN_CENTER) {
            for (int k = KIT_TOOL_CHEVRON; k <= KIT_TOOL_PLUS; k++) {
                cui_push_id_int(ui, k);
                kit_tool(ui, "g-tool", k, k == KIT_TOOL_REGEX, true, k == KIT_TOOL_CHEVRON ? 1 : 0, NULL, 24, 24);
                cui_pop_id(ui);
            }
            kit_icon_button(ui, CUI_ICON_COPY, G(tip_copy));
            kit_icon_button(ui, CUI_ICON_PLUS, G(tip_add));
            kit_icon_button_on(ui, CUI_ICON_SETTINGS, G(tip_settings), false);
        }
    }
    DEMO(ui, G(buttons_chips)) {
        cui_row(ui, .gap = 8, .wrap = true, .align = CUI_ALIGN_CENTER) {
            kit_chip(ui, "g-c0", .label = G(chip_agent), .brand = "demo", .chevron = true);
            cui_row(ui) {
                kit_chip(ui, "g-c1", .label = G(chip_model), .chevron = true, .join = KIT_CHIP_LEFT);
                kit_chip(ui, "g-c2", .label = G(chip_mode), .chevron = true, .join = KIT_CHIP_RIGHT);
            }
            kit_chip(ui, "g-c3", .label = G(chip_mode), .chevron = true, .open = true);
        }
    }
    DEMO(ui, G(buttons_small)) {
        cui_row(ui, .gap = 12, .wrap = true, .align = CUI_ALIGN_CENTER) {
#if defined(__APPLE__)
            kit_keycap(ui, "\xe2\x8c\x98K");
#else
            kit_keycap(ui, "Ctrl+K");
#endif
            kit_link(ui, "g-link", G(link));
            kit_badge(ui, G(badge), CUI_ICON_TAG);
            kit_copy_button(ui, "g-copy", G(badge));
        }
    }
}

/* ---- Controls ---- */

static bool pair_secret(const char *name, const char *value) { (void)value; return strstr(name, "KEY") != NULL; }
static bool pair_name(const char *name) { return !strchr(name, ' '); }

static void page_controls(cui_ctx *ui, gallery *g) {
    DEMO(ui, G(controls_switch)) {
        cui_row(ui, .gap = 16, .align = CUI_ALIGN_CENTER) {
            for (int i = 0; i < 2; i++) {
                cui_push_id_int(ui, i);
                if (kit_switch(ui, "g-sw", g->sw[i])) g->sw[i] = !g->sw[i];
                kit_text(ui, g->sw[i] ? G(on) : G(off), .tone = KIT_TONE_MUTED);
                cui_pop_id(ui);
            }
        }
    }
    DEMO(ui, G(controls_when)) {
        cui_row(ui, .width = CUI_FILL, .gap = 10, .align = CUI_ALIGN_CENTER, .wrap = true) {
            if (opening(g, GO_TIME)) cui_popover_open(ui, "g-time-pop");
            if (opening(g, GO_DATE)) cui_popover_open(ui, "g-date-pop");
            cui_box(ui, .width = CUI_PX(KIT_TIME_FIELD_W)) { kit_time_field(ui, "g-time", &g->minutes); }
            cui_box(ui, .width = CUI_PX(170)) { kit_date_field(ui, "g-date", &g->date); }
            kit_weekdays(ui, "g-days", &g->days);
        }
    }
    DEMO(ui, G(controls_pairs)) {
        cui_box(ui, .width = CUI_FILL, .max_width = 520) kit_pairs(ui, "g-pairs", gallery_pairs(), .hints = "NAME=value", .secret = pair_secret, .valid = pair_name);
    }
    DEMO(ui, G(controls_stepper)) { kit_stepper(ui, "g-step", &g->stepper, 9, 24, 1); }
    const char *seg[4] = { G(seg_day), G(seg_week), G(seg_month), G(seg_year) };
    DEMO(ui, G(controls_segmented)) { kit_segmented(ui, "g-seg", seg, 4, &g->seg); }
    DEMO(ui, G(controls_narrow)) { kit_segmented_in(ui, "g-seg-n", seg, 4, &g->seg_narrow, 150); }
    DEMO(ui, G(controls_select)) {
        const char *sel[3] = { G(sel_small), G(sel_medium), G(sel_large) };
        kit_select(ui, "g-select", sel, 3, &g->select, 0);
    }
    DEMO(ui, G(controls_check)) {
        kit_checkbox(ui, "g-c0", G(check_one), &g->check[0]);
        kit_checkbox(ui, "g-c1", G(check_two), &g->check[1]);
        kit_checkbox(ui, "g-c2", G(check_three), &g->check[2]);
    }
    DEMO(ui, G(controls_range)) {
        kit_range_preset presets[2] = { { G(range_week), false }, { G(range_month), true } };
        if (opening(g, GO_RANGE)) kit_date_range_open(ui, "g-range");
        kit_date_range(ui, "g-range", G(range_text), NULL, &g->range, presets, 2);
    }
}

/* ---- Settings ---- */

static void page_settings(cui_ctx *ui, gallery *g) {
    kit_breadcrumb(ui, G(settings_crumb), G(settings_title));
    cui_row(ui, .width = CUI_FILL, .gap = 16, .align = CUI_ALIGN_START) {
        cui_column(ui, .width = CUI_PX(170), .gap = 2) {
            const char *nav[3] = { G(nav_general), G(nav_look), G(nav_keys) };
            const char *icons[3] = { CUI_ICON_SETTINGS, CUI_ICON_PALETTE, CUI_ICON_KEYBOARD };
            for (int i = 0; i < 3; i++) {
                cui_push_id_int(ui, i);
                if (kit_nav_item(ui, "g-snav", nav[i], icons[i], g->nav == i)) g->nav = i;
                cui_pop_id(ui);
            }
        }
        cui_column(ui, .width = CUI_FILL, .gap = 18) {
            kit_section(ui, G(settings_section)) {
                const char *sel[2] = { kit_theme_label(kit_theme_default(true)), kit_theme_label(kit_theme_default(false)) };
                int theme = g->dark ? 0 : 1;
                kit_setting_begin_ex(ui, "g-set-theme", G(set_theme), &(kit_setting_opts){ .description = G(set_theme_desc) });
                kit_select(ui, "g-set-theme-sel", sel, 2, &theme, 0);
                kit_setting_end(ui);
                kit_setting_begin_ex(ui, "g-set-size", G(set_size), &(kit_setting_opts){ .reset = g->stepper != 13 });
                kit_stepper(ui, "g-set-step", &g->stepper, 9, 24, 1);
                if (kit_setting_end(ui)) g->stepper = 13;
                kit_setting_begin_ex(ui, "g-set-motion", G(set_motion), &(kit_setting_opts){ .description = G(set_motion_desc) });
                if (kit_switch(ui, "g-set-sw", g->sw[0])) g->sw[0] = !g->sw[0];
                kit_setting_end(ui);
            }
            kit_section(ui, G(set_empty_section)) { kit_setting_empty(ui, G(set_empty)); }
            kit_section_note(ui, G(set_note));
            kit_section_head_begin(ui, G(settings_head));
            kit_button(ui, "g-set-add", G(settings_add), KIT_BUTTON_NEUTRAL, true);
            kit_section_head_end(ui);
            kit_setting_begin_ex(ui, "g-set-acct", G(set_account), &(kit_setting_opts){ .reset = true });
            kit_setting_end(ui);
            kit_section_end(ui);
        }
    }
}

/* ---- Menus ---- */

static void menu_items(cui_ctx *ui, gallery *g) {
    kit_menu_item(ui, G(menu_open), .icon = CUI_ICON_FOLDER_OPEN, .keys = 1);
    kit_menu_item(ui, G(menu_save), .icon = CUI_ICON_SAVE, .keys = 2);
    kit_menu_item(ui, G(menu_recent), .icon = CUI_ICON_HISTORY, .shortcut = "12");
    kit_menu_separator(ui);
    if (kit_menu_item(ui, G(menu_checked), .checked = g->wrap, .keys = 4)) g->wrap = !g->wrap;
    kit_menu_item(ui, G(menu_disabled), .disabled = true);
    static const kit_tile tile = { .initials = "YK", .color = 2 };
    kit_menu_item(ui, "ykit", .tile = &tile);
    kit_menu_label(ui, G(menu_label));
    for (int i = 0; i < 3; i++)
        if (kit_menu_item(ui, GF(menu_color, KIT_TN("n", i + 1)), .badge = i + 1, .checked = g->menu_color == i)) g->menu_color = i;
    kit_menu_separator(ui);
    kit_menu_item(ui, G(menu_delete), .icon = CUI_ICON_TRASH_2, .keys = 3, .danger = true);
}

static void page_menus(cui_ctx *ui, gallery *g) {
    DEMO(ui, G(menus_dropdown)) {
        if (opening(g, GO_MENU)) cui_popover_open(ui, "g-dd-menu");
        kit_dropdown(ui, "g-dd", .label = G(menus_open), .width = 240) { menu_items(ui, g); }
    }
    DEMO(ui, G(menus_field)) {
        if (opening(g, GO_SELECT_FIELD)) cui_popover_open(ui, "g-sf-menu");
        const char *sel[3] = { G(sel_small), G(sel_medium), G(sel_large) };
        kit_select_field(ui, "g-sf", sel[g->select_field]) {
            for (int i = 0; i < 3; i++)
                if (kit_menu_item(ui, sel[i], .checked = g->select_field == i)) g->select_field = i;
        }
    }
    DEMO(ui, G(menus_long)) {   /* 200 items: the menu scrolls in itself, never past the window */
        if (opening(g, GO_LONG_MENU)) cui_popover_open(ui, "g-long");
        if (kit_button(ui, "g-long-btn", G(menus_open), KIT_BUTTON_NEUTRAL, true)) cui_popover_toggle(ui, "g-long");
        kit_menu(ui, "g-long", .width = 220) {
            for (int i = 0; i < 200; i++) {
                cui_push_id_int(ui, i);
                kit_menu_item(ui, GF(menu_long_item, KIT_TN("n", i + 1)), .checked = i == 3);
                cui_pop_id(ui);
            }
        }
    }
    DEMO(ui, G(menus_context)) {
        cui_box(ui, .width = CUI_FILL, .height = CUI_PX(60), .radius = 6, .border = 1, .align = CUI_ALIGN_CENTER, .justify = CUI_JUSTIFY_CENTER) {
            kit_text(ui, G(menus_context), .tone = KIT_TONE_MUTED);
        }
        kit_context_menu(ui, "g-ctx") { menu_items(ui, g); }
    }
}

/* ---- Overlays ---- */

static void paint_card(cui_ctx *ui, cui_rect r, void *user) {   /* kit_card: a floating card's look, at full strength and fading */
    (void)user;
    kit_card(ui, (cui_rect){ r.x + 16, r.y + 16, 160, 64 }, 8, 1);
    kit_card(ui, (cui_rect){ r.x + 216, r.y + 16, 160, 64 }, 8, 0.5f);
}

static void page_overlays(cui_ctx *ui, gallery *g) {
    if (opening(g, GO_DIALOG)) g->dialog = true;
    if (opening(g, GO_LONG_DIALOG)) g->long_dialog = true;
    if (opening(g, GO_MODAL)) g->modal = true;
    if (opening(g, GO_FORM_DIALOG)) g->form_dialog = true;
    if (opening(g, GO_PICK_DIALOG)) g->pick_dialog = true;
    if (opening(g, GO_POPOVER)) cui_popover_open(ui, "g-pop");
    if (opening(g, GO_CONFIRM)) cui_popover_open(ui, "g-ask");
    DEMO(ui, G(ov_dialogs)) {
        cui_row(ui, .gap = 8, .wrap = true) {
            if (kit_button(ui, "g-o-short", G(ov_short), KIT_BUTTON_NEUTRAL, true)) g->dialog = true;
            if (kit_button(ui, "g-o-long", G(ov_long), KIT_BUTTON_NEUTRAL, true)) g->long_dialog = true;
            if (kit_button(ui, "g-o-modal", G(ov_modal), KIT_BUTTON_NEUTRAL, true)) g->modal = true;
            if (kit_button(ui, "g-o-form", G(ov_form), KIT_BUTTON_NEUTRAL, true)) g->form_dialog = true;
            if (kit_button(ui, "g-o-pick", G(ov_pick), KIT_BUTTON_NEUTRAL, true)) g->pick_dialog = true;
        }
    }
    DEMO(ui, G(ov_popover)) {
        if (kit_button(ui, "g-o-pop", G(ov_popover), KIT_BUTTON_NEUTRAL, true)) cui_popover_toggle(ui, "g-pop");
        kit_popover(ui, "g-pop", .width = 260, .pad = 12) { kit_text(ui, G(ov_popover_text), .fill = true); }
    }
    DEMO(ui, G(ov_confirm)) {
        cui_row(ui, .gap = 8, .align = CUI_ALIGN_CENTER, .wrap = true) {
            if (kit_link(ui, "g-o-ask", G(ov_confirm_ask))) cui_popover_open(ui, "g-ask");
            if (kit_confirm(ui, "g-ask", .title = GF(ov_confirm_title, KIT_TS("name", "release-notes.md")), .description = G(ov_confirm_desc), .action = G(ov_confirm_ask))) g->confirmed++;
            if (kit_button(ui, "g-o-send", G(ov_confirm_plain), KIT_BUTTON_NEUTRAL, true)) cui_popover_open(ui, "g-send");
            if (kit_confirm(ui, "g-send", .title = G(ov_confirm_send), .plain = true)) g->confirmed++;
            if (g->confirmed) kit_text(ui, GF(ov_confirm_times, KIT_TN("n", g->confirmed)), .small = true, .tone = KIT_TONE_DIM);
        }
    }
    DEMO(ui, G(ov_toast)) {
        cui_row(ui, .gap = 8, .wrap = true) {
            if (kit_button(ui, "g-t0", G(ov_toast_info), KIT_BUTTON_NEUTRAL, true)) kit_toast(ui, G(ov_toast_info), 0);
            if (kit_button(ui, "g-t1", G(ov_toast_ok), KIT_BUTTON_NEUTRAL, true)) kit_toast(ui, G(ov_toast_ok), 1);
            if (kit_button(ui, "g-t2", G(ov_toast_bad), KIT_BUTTON_NEUTRAL, true)) kit_toast(ui, G(ov_toast_bad), 2);
            kit_tooltip(ui, G(ov_tip), 0);   /* (on the part before it, while the pointer rests there) */
            if (kit_button(ui, "g-t3", G(ov_toast_action), KIT_BUTTON_NEUTRAL, true))
                g->toast = kit_toast_action(ui, G(ov_toast_info), G(ov_toast_desc), G(ov_undo), 6);
        }
        if (g->toast && kit_toast_clicked(ui, g->toast)) { kit_toast_dismiss(ui, g->toast); g->toast = 0; }
    }
    DEMO(ui, G(ov_cards)) {
        cui_canvas_result r = kit_painted(ui, "g-card", CUI_FILL, CUI_PX(96), paint_card, NULL, 0);
        cui_rect hot = { r.rect.x + 16, r.rect.y + 16, 160, 64 };
        kit_tooltip_rect(ui, G(ov_tip), 0, hot);
        cui_rect card_at = { hot.x + 200, hot.y, 160, 64 };
        kit_hover_card_rect(ui, "g-hover-card", card_at, 240) { kit_text(ui, G(ov_popover_text), .fill = true); }
    }
    DEMO(ui, G(ov_card_kinds)) {   /* a card set in the page, one that waits to be answered over it, one of rows; a part set into it */
        cui_row(ui, .width = CUI_FILL, .gap = 12, .align = CUI_ALIGN_START, .wrap = true) {
            for (int i = 0; i < 2; i++) {
                cui_push_id_int(ui, i);
                cui_box(ui, .width = CUI_FILL, .min_width = 240) {
                    kit_card_box(ui, .floating = i == 1) {
                        kit_text(ui, i ? G(ov_card_floating) : G(ov_card_set), .medium = true);
                        kit_text(ui, G(ov_popover_text), .fill = true, .tone = KIT_TONE_MUTED);
                        kit_well(ui) { kit_text(ui, "git log --oneline -5", .mono = true, .small = true); }
                    }
                }
                cui_pop_id(ui);
            }
        }
        kit_card_box(ui, .rows = true) {
            for (int i = 0; i < 2; i++)
                if (kit_list_item(ui, GF(menu_long_item, KIT_TN("n", i + 1)), CUI_ICON_FOLDER, NULL)) g->nav = i;
        }
    }
    kit_dialog(ui, G(ov_dialog_title), &g->dialog, .description = G(ov_dialog_desc)) {
        kit_dialog_footer(ui) {
            if (kit_button(ui, "g-dl-cancel", G(ov_cancel), KIT_BUTTON_NEUTRAL, true)) g->dialog = false;
            if (kit_button(ui, "g-dl-ok", G(ov_ok), KIT_BUTTON_DANGER, true)) g->dialog = false;
        }
    }
    kit_dialog(ui, G(ov_long_title), &g->long_dialog, .size = KIT_DIALOG_FORM) {
        for (int i = 0; i < 30; i++) {
            cui_push_id_int(ui, i);
            kit_text(ui, GF(ov_long_para, KIT_TN("n", i + 1)), .fill = true);
            cui_pop_id(ui);
        }
        kit_dialog_footer(ui) {
            if (kit_button(ui, "g-ll-cancel", G(ov_cancel), KIT_BUTTON_NEUTRAL, true)) g->long_dialog = false;
            if (kit_button(ui, "g-ll-ok", G(ov_close), KIT_BUTTON_PRIMARY, true)) g->long_dialog = false;
        }
    }
    kit_dialog(ui, G(ov_form_title), &g->form_dialog, .size = KIT_DIALOG_LONG, .description = G(ov_popover_text)) {
        kit_dialog_main(ui) {   /* what is written */
            kit_form(ui, G(ov_form_name), NULL) { kit_input(ui, "g-fd-name", g->form_name, sizeof g->form_name, .framed = true, .autofocus = true, .placeholder = G(fields_placeholder)); if (!g->form_name[0]) kit_form_hint(ui, G(ov_form_empty), KIT_TONE_ERROR); }
            kit_form(ui, G(ov_form_text), G(ov_form_text_hint)) { kit_textarea(ui, "g-fd-text", g->form_text, sizeof g->form_text, .framed = true, .height = kit_dialog_spare(ui, "g-fd-spare", 120)); }
        }
        kit_dialog_side(ui) {   /* what is chosen */
            const char *sel[3] = { G(sel_small), G(sel_medium), G(sel_large) };
            kit_form(ui, G(menus_field), NULL) {
                kit_select_field(ui, "g-fd-sel", sel[g->select_field]) {
                    for (int i = 0; i < 3; i++)
                        if (kit_menu_item(ui, sel[i], .checked = g->select_field == i)) g->select_field = i;
                }
            }
            for (int i = 0; i < 2; i++) {
                cui_push_id_int(ui, i);
                if (kit_form_switch(ui, "g-fd-sw", i ? G(menu_disabled) : G(menu_checked), i ? NULL : G(ov_dialog_desc), g->form_sw[i])) g->form_sw[i] = !g->form_sw[i];
                cui_pop_id(ui);
            }
        }
        kit_dialog_footer(ui) {
            if (kit_button(ui, "g-fd-cancel", G(ov_cancel), KIT_BUTTON_NEUTRAL, true)) g->form_dialog = false;
            if (kit_button(ui, "g-fd-ok", G(ov_close), KIT_BUTTON_PRIMARY, g->form_name[0] != 0)) g->form_dialog = false;
        }
    }
    kit_dialog(ui, G(ov_pick_title), &g->pick_dialog, .size = KIT_DIALOG_PICK, .fill = true) {   /* its own scroll, the search over it */
        cui_column(ui, .width = CUI_FILL, .height = CUI_FILL) {
            cui_box(ui, .width = CUI_FILL, .pad_x = KIT_DIALOG_PAD, .pad_top = 12, .pad_bottom = 10) { kit_search_field(ui, "g-pd-q", g->pick_query, sizeof g->pick_query, G(fields_placeholder), true, NULL); }
            cui_scroll(ui, .id = "g-pd-list", .width = CUI_FILL, .height = CUI_FILL) {
                cui_column(ui, .width = CUI_FILL, .pad_x = KIT_DIALOG_PAD, .pad_bottom = 10, .gap = 6) {
                    for (int i = 0; i < 40; i++) {
                        const char *name = GF(menu_long_item, KIT_TN("n", i + 1));
                        if (g->pick_query[0] && !strstr(name, g->pick_query)) continue;
                        cui_push_id_int(ui, i);
                        kit_checkbox(ui, "g-pd-on", name, &g->picked[i]);
                        cui_pop_id(ui);
                    }
                }
            }
        }
        kit_dialog_footer(ui) {
            if (kit_button(ui, "g-pd-ok", G(ov_close), KIT_BUTTON_PRIMARY, true)) g->pick_dialog = false;
        }
    }
    kit_modal(ui, "g-modal", &g->modal, .size = KIT_DIALOG_PICK) {
        kit_dialog_head(ui, G(ov_modal_title), NULL, &g->modal);
        cui_column(ui, .width = CUI_FILL, .pad_x = KIT_DIALOG_PAD, .pad_bottom = KIT_DIALOG_PAD, .gap = 12) {
            kit_text(ui, G(ov_popover_text), .fill = true, .tone = KIT_TONE_MUTED);
            kit_actions(ui, false) {   /* a body's buttons: a row at the right here, a dialog's footer in a dialog */
                if (kit_button(ui, "g-m-close", G(ov_close), KIT_BUTTON_PRIMARY, true)) g->modal = false;
            }
        }
    }
}

/* ---- Feedback ---- */

static void sweep_text(cui_ctx *ui, cui_color c, void *u) {
    const cui_rect *line = u;
    cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT, (cui_vec2){ line->x + 40, kit_text_top(ui, CUI_FONT_BODY, KIT_FONT, line->y, line->h) }, c, G(fb_shimmer), -1);
}

static void paint_feedback(cui_ctx *ui, cui_rect r, void *user) {
    (void)user;
    const kit_palette *p = kit_pal();
    double now = kit_anim_time(ui);
    kit_paint_loader(ui, (cui_rect){ r.x + 4, r.y + 6, 20, 16 }, KIT_LOADER_ORBIT, kit_c(p->accent), now);
    cui_rect line = { r.x, r.y, 300, 28 };
    kit_paint_sweep(ui, line, line.x + 40, 160, KIT_FONT, now, sweep_text, &line);
    cui_rect fade = { r.x, r.y + 36, 220, 24 };   /* text too long for its place, fading into what it sits on */
    cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT, (cui_vec2){ fade.x + 4, kit_text_top(ui, CUI_FONT_BODY, KIT_FONT, fade.y, fade.h) }, kit_c(p->text),
                  G(stress_sentence), -1);
    kit_paint_fade_edge(ui, fade, fade.x + fade.w, 40, p->group_bg);
    cui_draw_rect(ui, (cui_rect){ fade.x + fade.w, fade.y, r.w - fade.w, fade.h }, CUI_CORNERS(0), kit_c(p->group_bg));
    cui_rect tile = { r.x + 340, r.y + 4, 120, 56 };
    cui_draw_rect(ui, tile, CUI_CORNERS(10), kit_c(p->popup_bg));
    kit_glow_paint(ui, tile, 10, &(kit_glow_look){ .k = 1, .t = now });
}

static void page_feedback(cui_ctx *ui, gallery *g) {
    DEMO(ui, G(fb_loaders)) {
        cui_row(ui, .gap = 20, .align = CUI_ALIGN_CENTER) {
            for (int s = KIT_LOADER_DOTS; s <= KIT_LOADER_GRID; s++) {
                cui_push_id_int(ui, s);
                kit_loader(ui, s, 16);
                cui_pop_id(ui);
            }
            kit_spinner(ui, 16);
        }
        kit_shimmer(ui, G(fb_shimmer));
    }
    DEMO(ui, G(fb_skeleton)) {
        kit_skeleton(ui, "g-sk", 3, 24, 8, KIT_AT_ONCE(g->since));
        cui_row(ui, .gap = 12, .wrap = true) {
            kit_skeleton_box(ui, "g-sk-code", CUI_PX(220), CUI_PX(96), KIT_SKELETON_CODE, 16, KIT_AT_ONCE(g->since));
            kit_skeleton_box(ui, "g-sk-text", CUI_PX(220), CUI_PX(96), KIT_SKELETON_TEXT, 16, KIT_AT_ONCE(g->since));
            kit_skeleton_box(ui, "g-sk-bubble", CUI_PX(220), CUI_PX(96), KIT_SKELETON_BUBBLE, 16, KIT_AT_ONCE(g->since));
        }
    }
    DEMO(ui, G(fb_glow)) {
        kit_glow(ui, "g-glow", 1.0f, 8) {
            cui_box(ui, .width = CUI_FILL, .pad = 16, .radius = 8, .border = 1) { kit_text(ui, G(fb_glow)); }
        }
    }
    DEMO(ui, G(fb_painted)) { kit_painted(ui, "g-fb-paint", CUI_FILL, CUI_PX(64), paint_feedback, NULL, 0); }
    DEMO(ui, G(fb_alerts)) {
        kit_alert(ui, G(fb_warning), G(fb_warning_desc), KIT_TONE_WARNING);
        kit_alert(ui, G(fb_error), G(fb_error_desc), KIT_TONE_ERROR);
        kit_alert(ui, G(fb_neutral), NULL, KIT_TONE_TEXT);
    }
    DEMO(ui, G(fb_empty)) { kit_empty(ui, G(fb_empty), CUI_ICON_INBOX, G(fb_empty_desc), G(fb_empty_action)); }
    DEMO(ui, G(fb_meter)) {
        kit_meter(ui, "g-meter", g->meter, 240);
        kit_meter(ui, "g-meter-hot", 0.91f, 240);
    }
}

/* ---- Charts ---- */

#define BUCKETS 30
#define GROUPS 3

static void page_charts(cui_ctx *ui, gallery *g) {
    (void)g;
    DEMO(ui, G(ch_tiles)) {
        static const float up[] = { 3, 4, 3.5f, 5, 6, 5.5f, 7, 8 }, down[] = { 8, 7, 7.5f, 6, 6.2f, 5, 5.5f, 4.8f };
        char tokens[16], time[16];
        kit_count_text(tokens, sizeof tokens, 1534000);
        kit_duration_text(time, sizeof time, 3725);
        cui_row(ui, .width = CUI_FILL, .gap = 10, .wrap = true) {
            kit_stat_tile(ui, "g-st0", G(ch_tokens), tokens, G(ch_up), KIT_TONE_ADDED, NULL, up, 8, 200);
            kit_stat_tile(ui, "g-st1", G(ch_time), time, G(ch_down), KIT_TONE_DELETED, NULL, down, 8, 200);
            kit_stat_tile(ui, "g-st2", G(ch_rate), "94%", NULL, KIT_TONE_MUTED, NULL, NULL, 0, 200);
        }
    }
    DEMO(ui, G(ch_bars)) {
        static int64_t v[BUCKETS * GROUPS];
        static float line[BUCKETS];
        static char labels[BUCKETS][8];
        for (int b = 0; b < BUCKETS; b++) {
            for (int k = 0; k < GROUPS; k++) v[b * GROUPS + k] = 1000 + ((b * 37 + k * 101) % 23) * 400 + (k == 0 ? b * 120 : 0);
            line[b] = 0.9f + (float)((b * 13) % 10) / 100.0f;
            snprintf(labels[b], sizeof labels[b], "%d", b + 1);
        }
        kit_bars bars = { v, BUCKETS, GROUPS, true, line, 0.9f, G(ch_rate_label), &labels[0][0], 8, "15K", 26 };
        kit_bar_chart(ui, "g-bars", &bars, 160);
    }
    DEMO(ui, G(ch_heat)) {
        static double days[364];
        for (int i = 0; i < 364; i++) days[i] = (double)((i * 7919) % 11) * ((i % 7) < 5 ? 1.0 : 0.3);
        kit_heat h = { days, 364, 0, { 1, 3, 6, 9 }, 12, { 0 }, { { 0 } } };
        for (int m = 0; m < 12; m++) {
            h.month_col[m] = m * 52 / 12;
            snprintf(h.month[m], sizeof h.month[m], "%s", kit_tr_month_short(m));
        }
        kit_heatmap(ui, "g-heat", &h);
    }
    DEMO(ui, G(ch_series)) {
        cui_row(ui, .gap = 6, .wrap = true) {
            for (int i = -1; i < 9; i++)
                cui_box(ui, .width = CUI_PX(28), .height = CUI_PX(16), .radius = 4, .bg = kit_c(kit_series_color(i))) {}
        }
    }
}

void gallery_page(cui_ctx *ui, gallery *g) {
    switch (g->page) {
    case GP_LANGUAGE: page_language(ui, g); break;
    case GP_LOOK: page_look(ui, g); break;
    case GP_ROWS: page_rows(ui, g); break;
    case GP_FIELDS: page_fields(ui, g); break;
    case GP_BUTTONS: page_buttons(ui, g); break;
    case GP_CONTROLS: page_controls(ui, g); break;
    case GP_SETTINGS: page_settings(ui, g); break;
    case GP_MENUS: page_menus(ui, g); break;
    case GP_OVERLAYS: page_overlays(ui, g); break;
    case GP_FEEDBACK: page_feedback(ui, g); break;
    case GP_CHARTS: page_charts(ui, g); break;
    }
}
