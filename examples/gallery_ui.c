/* YKit's gallery: the frame (the page list, the bar with the language, theme and host), its setup and its kit_host. */
#include "gallery_ui.h"

#include <ykit/look.h>
#include <ykit/kit.h>
#include <ykit/theme.h>
#ifdef GALLERY_TERM
#include <ykit/term.h>
#endif
#ifdef GALLERY_EDITOR
#include <ykit/editor.h>
#endif
#include <stdio.h>
#include <string.h>

extern const kit_tr_pack kit_tr_pack_gallery[];   /* (gallery_pack.c, examples/kitpack: YKit's words in Japanese, some) */
extern const int kit_tr_pack_gallery_count;

static const char *const slugs[GP_COUNT] = { "language", "look", "rows", "fields", "buttons", "controls", "settings", "menus",
                                             "overlays", "feedback", "charts", "data", "layout", "workbench", "agent", "stress", "terminal",
                                             "editor" };
static const int page_words[GP_COUNT] = { GT_page_language, GT_page_look, GT_page_rows, GT_page_fields, GT_page_buttons,
                                          GT_page_controls, GT_page_settings, GT_page_menus, GT_page_overlays, GT_page_feedback,
                                          GT_page_charts, GT_page_data, GT_page_layout, GT_page_workbench, GT_page_agent,
                                          GT_page_stress, GT_page_terminal, GT_page_editor };
static const char *const page_icons[GP_COUNT] = { CUI_ICON_GLOBE, CUI_ICON_PALETTE, CUI_ICON_LIST, CUI_ICON_TYPE,
                                                  CUI_ICON_SQUARE_CHECK, CUI_ICON_SLIDERS_HORIZONTAL, CUI_ICON_SETTINGS,
                                                  CUI_ICON_MENU, CUI_ICON_LAYERS, CUI_ICON_BELL, CUI_ICON_CHART_BAR,
                                                  CUI_ICON_DATABASE, CUI_ICON_PANEL_LEFT, CUI_ICON_FOLDER_OPEN, CUI_ICON_SPARKLES,
                                                  CUI_ICON_ZAP, CUI_ICON_SQUARE_TERMINAL, CUI_ICON_CODE };

const char *gallery_page_slug(int page) { return page >= 0 && page < GP_COUNT ? slugs[page] : ""; }

int gallery_lang_find(const char *tag) {
    for (int i = 0; i < kit_tr_gallery.nlangs; i++)
        if (!strcmp(kit_tr_gallery.langs[i].tag, tag)) return i;
    return -1;
}

static kit_pair_list pairs;   /* (the values are on the heap: one gallery at a time, freed when it begins again) */
kit_pair_list *gallery_pairs(void) { return &pairs; }

void gallery_init(gallery *g) {
    memset(g, 0, sizeof *g);
    g->page = GP_LANGUAGE;
    g->dark = true;
    g->own_host = true;
    g->opened_page = -1;
    g->shown_page = -1;
    g->fold[0] = true;
    snprintf(g->field, sizeof g->field, "kit_fold_progress");
    snprintf(g->framed, sizeof g->framed, "~/Projects/ycode");
    snprintf(g->key, sizeof g->key, "sk-demo-0000");
    snprintf(g->area, sizeof g->area, "A first line\nand a second one");
    g->sw[0] = true;
    g->check[0] = true;
    g->stepper = 13;
    g->seg = 1;
    g->select = 1;
    g->menu_color = 2;
    g->wrap = true;
    g->range = (cui_date_range){ { 2026, 12, 1 }, { 2026, 12, 21 } };
    kit_pairs_clear(&pairs);
    kit_pairs_add(&pairs, "OPENAI_BASE_URL", "https://api.example.com/v1");
    kit_pairs_add(&pairs, "DEMO_API_KEY", "sk-demo-0000");
    kit_pairs_add_kept(&pairs, "STORED_TOKEN", "");
    kit_pairs_add(&pairs, "OPENAI_BASE_URL", "https://again.example.com");
    g->minutes = 9 * 60 + 30;
    g->date = (cui_date){ 2026, 12, 31 };
    g->days = 0x2a;   /* Monday, Wednesday, Friday */
    g->meter = 0.62f;
    g->split_open = true;
    g->sec_open[0] = true;
}

/* ---- the gallery's kit_host: its own wording for YKit's few words, shortcuts, a maker's mark ---- */

static const char *host_reset(void) { return G(host_reset); }
static void host_elapsed(char *out, size_t cap, long m, long s) {
    kit_tr_fmt(out, cap, &kit_tr_gallery, GT_host_elapsed, 2, (kit_targ[]){ KIT_TN("m", m), KIT_TN("s", s) });
}
static void host_count(char *out, size_t cap, int kind, int n) {
    int id = kind == 0 ? GT_host_waiting : kind == 1 ? GT_host_review : GT_host_running;
    kit_tr_fmt(out, cap, &kit_tr_gallery, id, 1, (kit_targ[]){ KIT_TN("n", n) });
}
static const char *host_keys(int id) {   /* the menus' items ask by these ids (gallery_pages.c) */
#if defined(__APPLE__)
    static const char *const k[] = { NULL, "\xe2\x8c\x98O", "\xe2\x8c\x98S", "\xe2\x8c\x98\xe2\x8c\xab", "\xe2\x8c\xa5Z" };
#else
    static const char *const k[] = { NULL, "Ctrl+O", "Ctrl+S", "Ctrl+Del", "Alt+Z" };
#endif
    return id > 0 && id < (int)(sizeof k / sizeof k[0]) ? k[id] : NULL;
}
static bool host_has_brand(const char *name) { return name && !strcmp(name, "demo"); }
static bool host_brand(cui_ctx *ui, const char *name, float x, float y, float size, cui_color c) {
    if (!host_has_brand(name)) return false;
    cui_draw_rect(ui, (cui_rect){ x, y, size, size }, CUI_CORNERS(size * 0.25f), c);
    cui_color on = kit_c(kit_pal()->text_on_accent);
    float fs = size * 0.62f;
    cui_text_metrics m = cui_measure_text(ui, CUI_FONT_MEDIUM, fs, "D", 1);
    cui_draw_text(ui, CUI_FONT_MEDIUM, fs, (cui_vec2){ x + (size - m.width) / 2, y + (size - m.height) / 2 }, on, "D", 1);
    return true;
}

static const kit_host own_host = { .reset = host_reset, .elapsed = host_elapsed, .count = host_count, .keys = host_keys,
                                   .brand = host_brand, .has_brand = host_has_brand };
static const kit_host marks_only = { .keys = host_keys, .brand = host_brand, .has_brand = host_has_brand };

/* ---- setup ---- */

/* a CJK face for the Chinese and Japanese text (CUI's own fonts have none): the system's, the first there is */
static void cjk_fallback(cui_ctx *ui) {
    static const char *const paths[] = {
        "/System/Library/Fonts/Hiragino Sans GB.ttc", "/System/Library/Fonts/STHeiti Light.ttc",
        "C:\\Windows\\Fonts\\msyh.ttc", "C:\\Windows\\Fonts\\simsun.ttc",
        "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc", "/usr/share/fonts/noto-cjk/NotoSansCJK-Regular.ttc",
        "/usr/share/fonts/google-noto-cjk/NotoSansCJK-Regular.ttc", "/usr/share/fonts/truetype/wqy/wqy-microhei.ttc",
    };
    for (size_t i = 0; i < sizeof paths / sizeof paths[0]; i++) {
        FILE *f = fopen(paths[i], "rb");
        if (!f) continue;
        fclose(f);
        cui_font cjk = cui_font_load_file(ui, paths[i]);
        if (cjk < 0) continue;
        cui_font_add_fallback(ui, CUI_FONT_BODY, cjk);
        cui_font_add_fallback(ui, CUI_FONT_MEDIUM, cjk);
        cui_font_add_fallback(ui, CUI_FONT_DISPLAY, cjk);
        cui_font_add_fallback(ui, CUI_FONT_MONO, cjk);
        return;
    }
}

void gallery_setup(cui_ctx *ui, gallery *g) {
    static bool packed;
    if (!packed) {   /* (once for the program: the packs stay) */
        for (int i = 0; i < kit_tr_pack_gallery_count; i++) kit_tr_add_pack(&kit_tr_kit, &kit_tr_pack_gallery[i]);
        packed = true;
    }
    kit_motion_enable(true);
    kit_look_install(ui);
    cjk_fallback(ui);
#ifdef GALLERY_EDITOR
    gallery_editor_install();
#endif
#ifdef GALLERY_TERM
#ifdef GALLERY_EDITOR
    kit_term_install(ui, kit_editor_input);   /* (the editor first, when it has the keyboard) */
#else
    kit_term_install(ui, NULL);
#endif
#endif
    unsigned char px[64 * 40 * 4];   /* a made-up picture: a gradient with a ring */
    for (int y = 0; y < 40; y++)
        for (int x = 0; x < 64; x++) {
            unsigned char *q = &px[(y * 64 + x) * 4];
            int dx = x - 40, dy = y - 18, d = dx * dx + dy * dy;
            bool ring = d > 70 && d < 130;
            q[0] = (unsigned char)(ring ? 255 : 60 + x * 2);
            q[1] = (unsigned char)(ring ? 220 : 90 + y * 3);
            q[2] = (unsigned char)(ring ? 120 : 200 - x);
            q[3] = 255;
        }
    g->picture = cui_image_create(ui, 64, 40, px);
    for (int y = 0; y < 40; y++)   /* (before: no ring, its colors the other way, its corner see-through) */
        for (int x = 0; x < 64; x++) {
            unsigned char *q = &px[(y * 64 + x) * 4];
            q[0] = (unsigned char)(200 - x); q[1] = (unsigned char)(90 + y * 3); q[2] = (unsigned char)(60 + x * 2);
            q[3] = (unsigned char)(x < 16 && y < 12 ? 0 : 255);
        }
    g->picture_was = cui_image_create(ui, 64, 40, px);
    gallery_apply(ui, g);
}

void gallery_apply(cui_ctx *ui, const gallery *g) {
    if (g->lang >= 0 && g->lang < kit_tr_gallery.nlangs) kit_tr_set_locale(kit_tr_gallery.langs[g->lang].tag);
    kit_set_host(g->own_host ? &own_host : &marks_only);
    cui_set_theme(ui, g->dark ? CUI_THEME_DARK : CUI_THEME_LIGHT);
}

/* ---- the frame ---- */

/* a language's name in itself: its own table's g-language-name (English's when it has none) */
static const char *lang_name(int i) {
    const kit_tr_lang *l = &kit_tr_gallery.langs[i];
    const char *s = l->table ? l->table[GT_language_name] : NULL;
    return s ? s : kit_tr_gallery.langs[0].table[GT_language_name];
}

/* the page's title, then the language, theme and host: a row that wraps (a long language's labels move down, never
 * break inside a word) */
static void bar(cui_ctx *ui, gallery *g) {
    cui_column(ui, .width = CUI_FILL, .gap = 8, .pad_x = 24, .pad_y = 10) {
        kit_title(ui, kit_tr(&kit_tr_gallery, page_words[g->page]));
        cui_row(ui, .width = CUI_FILL, .gap = 16, .wrap = true, .align = CUI_ALIGN_CENTER) {
            const char *langs[16];
            int n = kit_tr_gallery.nlangs < 16 ? kit_tr_gallery.nlangs : 16;
            for (int i = 0; i < n; i++) langs[i] = lang_name(i);
            int lang = g->lang;
            cui_row(ui, .gap = 6, .align = CUI_ALIGN_CENTER) {
                kit_text(ui, G(language), .tone = KIT_TONE_MUTED, .small = true, .nowrap = true);
                if (kit_select(ui, "g-lang", langs, n, &lang, 0)) { g->lang = lang; gallery_apply(ui, g); }
            }
            const char *themes[2] = { kit_theme_label(kit_theme_default(true)), kit_theme_label(kit_theme_default(false)) };
            int theme = g->dark ? 0 : 1;
            cui_row(ui, .gap = 6, .align = CUI_ALIGN_CENTER) {
                kit_text(ui, G(theme), .tone = KIT_TONE_MUTED, .small = true, .nowrap = true);
                if (kit_segmented(ui, "g-theme", themes, 2, &theme)) { g->dark = theme == 0; gallery_apply(ui, g); }
            }
            const char *hosts[2] = { G(host_kit), G(host_own) };
            int host = g->own_host ? 1 : 0;
            cui_row(ui, .gap = 6, .align = CUI_ALIGN_CENTER) {
                kit_text(ui, G(host), .tone = KIT_TONE_MUTED, .small = true, .nowrap = true);
                if (kit_segmented(ui, "g-host", hosts, 2, &host)) { g->own_host = host == 1; gallery_apply(ui, g); }
            }
        }
    }
}

void gallery_frame(cui_ctx *ui, gallery *g) {
    kit_tr_cui_strings(ui);   /* CUI's own words (the calendars, the file browser) in the language in use: each frame */
    const kit_palette *p = kit_pal();
    bool rtl = kit_tr_rtl(&kit_tr_gallery);
    cui_row(ui, .width = CUI_FILL, .height = CUI_FILL, .align = CUI_ALIGN_STRETCH, .bg = kit_c(p->frame_bg),
            .direction = rtl ? CUI_DIRECTION_RTL : CUI_DIRECTION_LTR) {
        kit_side_panel(ui, 200) {
            cui_column(ui, .width = CUI_FILL, .pad = 10, .gap = 2) {
                cui_box(ui, .pad_x = 8, .pad_top = 6, .pad_bottom = 10) { kit_text(ui, G(title), .medium = true); }
                for (int i = 0; i < GP_COUNT; i++) {
                    cui_push_id_int(ui, i);
                    if (kit_nav_item(ui, "g-nav", kit_tr(&kit_tr_gallery, page_words[i]), page_icons[i], g->page == i)) g->page = i;
                    cui_pop_id(ui);
                }
            }
        }
        cui_column(ui, .width = CUI_FILL, .height = CUI_FILL, .bg = kit_c(p->editor_bg)) {
            bar(ui, g);
            kit_separator(ui);
            if (g->shown_page != g->page) { g->since = cui_time(ui); g->shown_page = g->page; }
            cui_scroll(ui, .id = "g-main", .width = CUI_FILL, .height = CUI_FILL) {
                cui_column(ui, .width = CUI_FILL, .max_width = 880, .pad_x = 28, .pad_top = 20, .pad_bottom = 48, .gap = 18) {
                    if (g->page < GP_DATA) gallery_page(ui, g);
                    else if (g->page < GP_TERMINAL) gallery_page2(ui, g);
                    else gallery_page3(ui, g);
                }
            }
        }
    }
}
