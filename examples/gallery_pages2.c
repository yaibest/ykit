/* YKit's gallery: the pages of step 4 (docs/design/libs/ykit-gallery.md): Data (lists, JSON, a picture, the file
 * browser, tiles, the Dock, avatars), Layout (split, stack), Workbench (a tree of 300 rows, tabs, the Dock's handle),
 * Agent (tool rows, a message card, a request card, the composer and its lists) and Stress (many rows, long words,
 * a small window). The data is made up here from fixed formulas: the pictures must come out the same each time. */
#include "gallery_ui.h"

#include <ykit/look.h>
#include <ykit/kit.h>
#include <ykit/theme.h>
#include <ykit/tilefx.h>
#include <ykit/split.h>
#include <ykit/stack.h>
#include <ykit/tree.h>
#include <ykit/tabs.h>
#include <ykit/dockbar.h>
#include <ykit/toolrow.h>
#include <ykit/msgcard.h>
#include <ykit/askcard.h>
#include <ykit/composer.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

/* (the demo box of gallery_pages.c, again: each file its own, as the pages are) */
static void box_begin(cui_ctx *ui, const char *title) {
    cui_column_begin(ui, &(cui_box){ .width = CUI_FILL, .gap = 8 });
    kit_text(ui, title, .tone = KIT_TONE_DIM, .small = true);
    cui_column_begin(ui, &(cui_box){ .width = CUI_FILL, .pad = 14, .gap = 10, .radius = 8, .bg = kit_c(kit_pal()->group_bg) });
}
static void box_end(cui_ctx *ui) { cui_box_end(ui); cui_box_end(ui); }
#define BOX(ui, title) for (int g__b = (box_begin((ui), (title)), 1); g__b; g__b = 0, box_end(ui))

static bool opening2(gallery *g, int what) {
    if (g->open != what || g->opened_page == g->page) return false;
    g->opened_page = g->page;
    return true;
}

/* ---- Data ---- */

static const char demo_json[] =
    "{\"name\":\"ykit\",\"version\":\"0.16.0\",\"languages\":[\"en-US\",\"zh-CN\"],"
    "\"parts\":{\"rows\":true,\"menus\":true,\"charts\":{\"bars\":400,\"days\":400}},\"license\":\"Apache-2.0\"}";

/* a made-up folder: 500 entries in /demo, 30 in each folder under it (names, sizes and kinds from the index) */
#define DEMO_ENTRIES 500
static int demo_list(void *user, const char *path, cui_file_entry *out, int cap, char *names, size_t names_cap, bool hidden) {
    (void)user; (void)hidden;
    int n = strcmp(path, "/demo") == 0 ? DEMO_ENTRIES : 30;
    size_t used = 0;
    int k = 0;
    for (int i = 0; i < n && k < cap; i++) {
        char name[64];
        bool dir = i % 7 == 0;
        if (dir) snprintf(name, sizeof name, "folder-%03d", i);
        else snprintf(name, sizeof name, "file-%03d.%s", i, (const char *[]){ "c", "h", "md", "json", "png" }[i % 5]);
        size_t len = strlen(name) + 1;
        if (used + len > names_cap) break;
        memcpy(names + used, name, len);
        out[k] = (cui_file_entry){ names + used, dir, dir ? 0 : (uint64_t)(i * 1337 % 90000 + 120), 0 };
        used += len;
        k++;
    }
    return k;
}

typedef struct { kit_tile t[5]; } tiles_paint;

static void paint_tiles(cui_ctx *ui, cui_rect r, void *user) {
    const tiles_paint *p = user;
    for (int i = 0; i < 5; i++) kit_tile_paint(ui, &p->t[i], (cui_rect){ r.x + 8 + (float)i * 64, r.y + 8, 40, 40 });
}

static void paint_cells(cui_ctx *ui, cui_rect r, void *user) {   /* tiles with their names, in a grid */
    static const char *const names[3] = { "ykit", "agent-platform-console", "a_name_too_long_for_two_lines_of_it" };
    const tiles_paint *p = user;
    int lines = 1;   /* (as high as the longest name asks) */
    for (int i = 0; i < 3; i++) { int n = kit_tile_cell_lines(ui, names[i], 88); if (n > lines) lines = n; }
    for (int i = 0; i < 3; i++) kit_tile_cell_paint(ui, &p->t[i + 1], names[i], (cui_rect){ r.x + (float)i * 92, r.y, 88, kit_tile_cell_height(48, lines) }, 48, i == 1, i == 2);
}

static void paint_avatars(cui_ctx *ui, cui_rect r, void *user) {
    (void)user;
    kit_avatar a[4] = { { true, 0, "R", "" }, { true, 3, "\xe6\x96\x87", "" }, { true, 6, "", "demo" }, { true, 8, "Q", "" } };
    for (int i = 0; i < 4; i++) kit_paint_avatar(ui, &a[i], r.x + 18 + (float)i * 44, r.y + r.h / 2, 28);
}

static void page_data(cui_ctx *ui, gallery *g) {
    BOX(ui, G(data_list)) {
        kit_list_card(ui) {
            kit_list_item(ui, G(data_item_file), CUI_ICON_FILE_TEXT, "g-lc");
            kit_list_item(ui, G(data_item_folder), CUI_ICON_FOLDER, "g-lc");
            kit_list_item(ui, G(data_item_agent), CUI_ICON_SPARKLES, "g-lc");
            kit_list_item(ui, G(data_item_term), CUI_ICON_TERMINAL, "g-lc");
        }
    }
    BOX(ui, G(data_json)) { kit_json_view(ui, "g-json", demo_json); }
    BOX(ui, G(data_picture)) {
        cui_row(ui, .gap = 12, .align = CUI_ALIGN_CENTER) {
            if (g->picture) {
                kit_picture(ui, g->picture, 96, 64, 6);
                kit_picture(ui, g->picture, 48, 32, 4);
            }
        }
        if (g->picture) cui_box(ui, .width = CUI_FILL, .height = CUI_PX(160)) { kit_image_view(ui, "g-iv", g->picture, 64, 40, &g->iv); }
    }
    BOX(ui, G(data_compare)) {
        const kit_compare_side was = { G(data_before), g->picture_was, 64, 40, NULL }, is = { G(data_after), g->picture, 64, 40, NULL };
        const kit_compare_side none = { G(data_before), 0, 0, 0, G(data_none) };
        cui_box(ui, .width = CUI_FILL, .height = CUI_PX(240)) { kit_image_compare(ui, "g-cmp", &was, &is, &g->cmp); }
        cui_box(ui, .width = CUI_FILL, .height = CUI_PX(140)) { kit_image_compare(ui, "g-cmp-new", &none, &is, &g->cmp_new); }
    }
    BOX(ui, G(data_commits)) {
        static const kit_commit log[8] = {
            { "9f2c1ab77d", "Merge branch 'search'", "Ada", "12-28 10:40", "main, origin/main", { 1, 2 } },
            { "41d0e9c35a", "Fix the caret after a paste", "Lin", "12-28 09:15", NULL, { 4, -1 } },
            { "c7718be201", "Search: results in groups", "Ada", "12-27 18:02", "search", { 3, -1 } },
            { "0ab39f6612", "Search: the index in the background", "Ada", "12-27 16:30", NULL, { 5, -1 } },
            { "77e5d2010c", "Merge branch 'icons'", "Lin", "12-27 11:20", NULL, { 5, 6 } },
            { "b61fd8a94e", "Settings in their own window", "Lin", "12-26 20:11", "tag: v1.2", { 7, -1 } },
            { "3d94c07be8", "New icons", "Mo", "12-26 15:47", NULL, { 7, -1 } },
            { "e02ab5517f", "First version", "Ada", "12-20 09:00", "tag: v1.0", { -1, -1 } },
        };
        kit_commit_graph(ui, "g-commits", log, 8, &g->commit, 200);
    }
    BOX(ui, G(data_hex)) {
        unsigned char bytes[600];
        for (int i = 0; i < 600; i++) bytes[i] = i < 8 ? (unsigned char)"\x89PNG\r\n\x1a\n"[i] : i % 7 ? (unsigned char)(i * 37) : 0;
        cui_box(ui, .width = CUI_FILL, .height = CUI_PX(180)) { kit_hex(ui, "g-hex", bytes, sizeof bytes, NULL); }
    }
    BOX(ui, G(data_files)) {
        if (!g->fb_path[0]) snprintf(g->fb_path, sizeof g->fb_path, "/demo");
        kit_file_browser(ui, "g-fb", g->fb_path, sizeof g->fb_path, .height = 260, .list = demo_list, .multi = true, .drag = true);
    }
    BOX(ui, G(data_tiles)) {
        tiles_paint tp;
        memset(&tp, 0, sizeof tp);
        static const int states[5] = { TILE_IDLE, TILE_RUNNING, TILE_WAITING, TILE_REVIEW, TILE_ERROR };
        static const char *const letters[5] = { "YC", "KT", "AG", "BS", "RM" };
        for (int i = 0; i < 5; i++) {
            kit_tile *t = &tp.t[i];
            t->key = 100 + i;
            t->parts = TILE_BIT(states[i]);
            t->count = i == 2 ? 3 : 0;
            t->color = i * 2;
            t->look = i == 4 ? KIT_TILE_GRADIENT : KIT_TILE_SOLID;
            snprintf(t->initials, sizeof t->initials, "%s", letters[i]);
            t->active = i == 0;
            kit_tile_prepare(ui, t);
        }
        kit_painted(ui, "g-tiles", CUI_PX(5 * 64 + 8), CUI_PX(56), paint_tiles, &tp, sizeof tp);
        kit_dock_begin(ui, "g-dock", &(kit_dock_opts){ .size = 36, .max_width = 460 });
        for (int i = 0; i < 5; i++) kit_dock_tile(ui, &tp.t[i], letters[i]);
        kit_dock_separator(ui);
        kit_tile gt = tp.t[0];   /* a group: its name over its colors; the one of the current project; one that opens a menu */
        gt.key = 110; gt.active = false; gt.group = true; gt.nmini = 3;
        snprintf(gt.initials, sizeof gt.initials, "%s", "code");
        for (int i = 0; i < 3; i++) gt.mini[i].color = 1 + i * 2;
        kit_dock_tile(ui, &gt, NULL);
        gt.key = 111; gt.parts = 0; gt.active = gt.bar = gt.mini[1].on = true;
        snprintf(gt.initials, sizeof gt.initials, "%s", "\xe5\xb7\xa5\xe4\xbd\x9c");
        kit_dock_tile(ui, &gt, NULL);
        gt = tp.t[2]; gt.key = 112; gt.look = KIT_TILE_PLAIN; gt.chevron = true;
        kit_dock_tile(ui, &gt, NULL);
        kit_dock_add(ui, G(tip_add));
        kit_dock_end(ui);
        kit_painted(ui, "g-cells", CUI_PX(3 * 92), CUI_PX(100), paint_cells, &tp, sizeof tp);
    }
    BOX(ui, G(data_avatars)) { kit_painted(ui, "g-avatars", CUI_PX(4 * 44 + 8), CUI_PX(40), paint_avatars, NULL, 0); }
}

/* ---- Layout ---- */

/* a section's tools: each section its own id (user), or two "+" in one frame share one (CUI says so: ykit_fuzz found it) */
static void sec_tools(cui_ctx *ui, void *user) {
    cui_push_id(ui, user);
    kit_icon_button(ui, CUI_ICON_PLUS, G(tip_add));
    cui_pop_id(ui);
}

static void page_layout(cui_ctx *ui, gallery *g) {
    BOX(ui, G(layout_split)) {
        cui_row(ui, .gap = 8) {
            if (kit_button(ui, "g-split-toggle", g->split_open ? G(layout_close) : G(layout_open), KIT_BUTTON_NEUTRAL, true))
                g->split_open = !g->split_open;
            if (kit_button(ui, "g-split-max", g->split_max ? G(layout_restore) : G(layout_maximize), KIT_BUTTON_NEUTRAL, true))
                g->split_max = !g->split_max;
        }
        float k = kit_fold_progress(ui, "g-split-k", g->split_open);
        float kmax = kit_ease_progress(ui, "g-split-kmax", g->split_max);   /* (220 ms; the other part fades: kit_squeeze_opacity) */
        kit_split_info info;
        cui_rect at = cui_get_rect(ui, cui_make_id(ui, "g-split"));
        kit_split_begin(ui, &(kit_split_opts){ .box = { .id = "g-split", .width = CUI_FILL, .height = CUI_PX(180), .radius = 6, .border = 1 },
                                               .sized_first = true, .total = at.w > 0 ? at.w : 600, .size = g->split_w > 0 ? g->split_w : 200,
                                               .k = k, .kmax = kmax, .div = KIT_DIV_GRIP, .div_id = "g-split-div", .drag = &g->split_w,
                                               .drag_from = g->split_w > 0 ? g->split_w : 200, .drag_min = 120, .drag_max = 360,
                                               .side = { .id = "g-split-side", .bg = kit_c(kit_pal()->sidebar_bg) }, .other_fill = true },
                        &info);
        if (kit_split_part(ui, 0)) {
            cui_column(ui, .width = CUI_FILL, .pad = 12, .gap = 6) { kit_text(ui, G(layout_side), .medium = true); kit_text(ui, G(layout_side_desc), .tone = KIT_TONE_MUTED, .fill = true); }
            kit_split_part_end(ui);
        }
        if (kit_split_part(ui, 1)) {
            cui_column(ui, .width = CUI_FILL, .pad = 12, .opacity = kmax > 0 ? kit_squeeze_opacity(kmax) + 0.001f : 0) {
                kit_text(ui, G(layout_rest), .tone = KIT_TONE_MUTED, .fill = true);
            }
            kit_split_part_end(ui);
        }
        kit_split_end(ui);
    }
    BOX(ui, G(layout_shown)) {   /* a section that may be absent: it folds away whole, header and body, and back */
        if (kit_button(ui, "g-sec-hide", g->sec_hidden ? G(layout_show) : G(layout_hide), KIT_BUTTON_NEUTRAL, true)) g->sec_hidden = !g->sec_hidden;
        kit_stack_section s = { .look = KIT_SEC_TITLE, .title = G(layout_sec_bots), .height = KIT_SEC_OWN, .h = 40, .shown_id = "g-sec-shown",
                                .hidden = g->sec_hidden, .gap_after = 8 };
        if (kit_stack_section_shown_begin(ui, &s)) {
            if (kit_stack_section_begin(ui, &s)) {
                cui_box(ui, .pad_x = 18) { kit_text(ui, G(layout_sec_rest), .tone = KIT_TONE_MUTED); }
                kit_stack_section_end(ui);
            }
            kit_stack_section_shown_end(ui, &s);
        }
    }
    BOX(ui, G(layout_stack)) {
        cui_column(ui, .width = CUI_FILL, .height = CUI_PX(300), .radius = 6, .border = 1, .clip = true) {
            if (kit_stack_section_begin(ui, &(kit_stack_section){ .look = KIT_SEC_FOLD, .title = G(layout_sec_threads), .head_id = "g-sec1",
                                                                   .fold_id = "g-sec1-fold", .open = &g->sec_open[0], .waiting = 2, .review = 1,
                                                                   .running = 3, .tools = sec_tools, .user = "g-sec1-tools", .height = KIT_SEC_OWN, .h = 90 })) {
                for (int i = 0; i < 3; i++) { cui_push_id_int(ui, i); cui_box(ui, .pad_x = 18, .pad_y = 4) { kit_text(ui, GF(rows_row, KIT_TN("n", i + 1))); } cui_pop_id(ui); }
                kit_stack_section_end(ui);
            }
            if (kit_stack_section_begin(ui, &(kit_stack_section){ .look = KIT_SEC_TITLE, .title = G(layout_sec_title), .tools = sec_tools, .user = "g-sec2-tools",
                                                                   .height = KIT_SEC_DRAG, .h = g->sec_h > 0 ? g->sec_h : 80, .grip_id = "g-sec2-grip", .grip_foot = true,
                                                                   .drag = &g->sec_h, .min = 40, .most = 160 })) {
                cui_box(ui, .pad_x = 18, .pad_y = 4) { kit_text(ui, G(layout_sec_drag), .tone = KIT_TONE_MUTED, .fill = true); }
                kit_stack_section_end(ui);
            }
            if (kit_stack_section_begin(ui, &(kit_stack_section){ .look = KIT_SEC_FOLD, .title = G(layout_sec_files), .head_id = "g-sec3",
                                                                   .fold_id = "g-sec3-fold", .closed = &g->sec_closed, .height = KIT_SEC_FILL })) {
                cui_box(ui, .pad_x = 18, .pad_y = 4) { kit_text(ui, G(layout_sec_rest), .tone = KIT_TONE_MUTED, .fill = true); }
                kit_stack_section_end(ui);
            }
        }
        kit_grip gr = { .id = "g-grip", .look = KIT_GRIP_PLAIN, .h = g->grip_h > 0 ? g->grip_h : 40, .min = 24, .most = 90, .drag = &g->grip_h };   /* the grip by itself */
        gr.h = kit_grip_height(ui, &gr);
        cui_box(ui, .width = CUI_FILL, .height = CUI_PX(gr.h), .pad = 8, .radius = 6, .bg = kit_c(kit_grip_lit(ui, &gr) ? kit_pal()->hover : kit_pal()->group_bg)) {
            kit_text(ui, G(layout_sec_drag), .tone = KIT_TONE_MUTED, .fill = true);
        }
        kit_grip_strip(ui, &gr);
    }
}

/* ---- Workbench ---- */

#define TREE_ROWS 300

typedef struct { kit_tree_row r; char label[48]; bool folder; } tree_paint;

static void tree_icon(cui_ctx *ui, float x, float cy, void *u) {
    const tree_paint *t = u;
    cui_color c = kit_c(kit_pal()->text_muted);
    if (t->folder) kit_icon_folder_line(ui, x + 7, cy, c);
    else kit_icon_open_file(ui, x + 7, cy, c);
}

static void paint_tree_row(cui_ctx *ui, cui_rect r, void *user) {
    tree_paint *t = user;
    t->r.label = t->label;
    t->r.u = t;
    t->r.icon = tree_icon;
    kit_tree_row_paint(ui, r, &t->r);
}

typedef struct { kit_tab t; char name[48], folder[32]; float w; } tab_paint;

static void tab_icon(cui_ctx *ui, float x, float cy, bool active, const void *u) {
    (void)u;
    kit_icon_open_file(ui, x + 6, cy, kit_c(active ? kit_pal()->text : kit_pal()->text_muted));
}

static void paint_tab(cui_ctx *ui, cui_rect r, void *user) {
    tab_paint *t = user;
    t->t.name = t->name;
    t->t.folder = t->folder;
    t->t.icon = tab_icon;
    kit_tab_paint(ui, r, &t->t);
}

static void paint_handle(cui_ctx *ui, cui_rect r, void *user) {
    (void)user;
    const kit_palette *p = kit_pal();
    kit_dock_handle h;
    memset(&h, 0, sizeof h);
    h.r = (cui_rect){ r.x + 8, r.y + 6, 9 * KIT_HANDLE_STEP + 16, 16 };
    h.n = 9;
    h.more = 4;
    for (int i = 0; i < h.n; i++) {
        h.dot[i] = i % 4 == 0 ? p->warning : i % 4 == 1 ? p->accent : i % 4 == 2 ? p->git[KIT_GIT_ADDED] : p->text_dim;
        h.dot_alpha[i] = i % 4 == 3 ? 0.6f : 1;
        h.run[i] = i == 1;
    }
    h.more_color = p->text_muted;
    h.breath = 1;
    h.fade = 1;
    kit_dock_handle_paint(ui, &h);
}

static void paint_typing_row(cui_ctx *ui, cui_rect r, void *user) {   /* a new file's name being typed: the guides, its place */
    (void)user;
    const kit_palette *p = kit_pal();
    kit_tree_guides(ui, r, 2);
    kit_icon_open_file(ui, kit_tree_icon_x(r, 2) + 7, r.y + r.h / 2, kit_c(p->text_muted));
    float x = kit_tree_label_x(r, 2);
    cui_draw_rect_border(ui, (cui_rect){ x - 4, r.y + 2, 180, r.h - 4 }, CUI_CORNERS(4), (cui_color){ 0, 0, 0, 0 }, kit_c(p->accent), 1);
    cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT, (cui_vec2){ x, kit_text_top(ui, CUI_FONT_BODY, KIT_FONT, r.y, r.h) }, kit_c(p->text), "new-file.c", -1);
}

static void paint_lifted(cui_ctx *ui, cui_rect r, void *user) {   /* a tab being dragged, raised at the pointer; and dimmed: nowhere */
    tab_paint *t = user;
    t->t.name = t->name;
    t->t.folder = t->folder;
    t->t.icon = tab_icon;
    kit_tab_lift_paint(ui, (cui_rect){ r.x + 8, r.y + 4, t->w, KIT_TAB_HEIGHT }, &t->t, false);
    kit_tab_lift_paint(ui, (cui_rect){ r.x + 24 + t->w, r.y + 4, t->w, KIT_TAB_HEIGHT }, &t->t, true);
}

static void page_workbench(cui_ctx *ui, gallery *g) {
    BOX(ui, G(wb_tree)) {   /* 300 rows: only those in view are built (cui_virtual_list) */
        int first = 0, last = -1;
        cui_virtual_list(ui, "g-tree", TREE_ROWS, KIT_TREE_ROW, CUI_PX(260), &first, &last) {
            for (int i = first; i <= last && i < TREE_ROWS; i++) {
                tree_paint t;
                memset(&t, 0, sizeof t);
                int depth = i % 9 == 0 ? 0 : i % 3 == 0 ? 1 : 2;
                t.folder = depth < 2;
                t.r.depth = depth;
                t.r.expandable = t.folder;
                t.r.turn = t.folder ? 1 : 0;
                t.r.selected = i == 4;
                t.r.focused = true;
                t.r.label_color = i % 11 == 5 ? kit_pal()->git[KIT_GIT_MODIFIED] : kit_pal()->text;
                t.r.mark = i % 11 == 5 ? 'M' : i % 13 == 7 ? 'A' : 0;
                t.r.mark_color = t.r.mark == 'M' ? kit_pal()->git[KIT_GIT_MODIFIED] : kit_pal()->git[KIT_GIT_ADDED];
                t.r.mark_dot = t.folder && i % 18 == 9;
                if (t.folder) snprintf(t.label, sizeof t.label, "folder-%03d", i);
                else snprintf(t.label, sizeof t.label, "file-%03d.c", i);
                cui_push_id_int(ui, i);
                kit_painted(ui, "g-tree-row", CUI_FILL, CUI_PX(KIT_TREE_ROW), paint_tree_row, &t, sizeof t);
                cui_pop_id(ui);
            }
        }
        kit_painted(ui, "g-typing-row", CUI_FILL, CUI_PX(KIT_TREE_ROW), paint_typing_row, NULL, 0);
    }
    BOX(ui, G(wb_tabs)) {
        cui_box(ui, .width = CUI_FILL, .height = CUI_PX(KIT_TAB_HEIGHT), .scroll_x = true, .dir = CUI_ROW) {
            for (int i = 0; i < 20; i++) {
                tab_paint t;
                memset(&t, 0, sizeof t);
                snprintf(t.name, sizeof t.name, i % 4 == 0 ? "main.c" : i % 4 == 1 ? "kit.h" : i % 4 == 2 ? "README.md" : "gallery_ui.c");
                if (i % 4 == 0 && i) snprintf(t.folder, sizeof t.folder, "src%d", i / 4);
                t.t.active = i == 2;
                t.t.modified = i == 5;
                t.t.busy = i == 7;
                t.t.preview = i == 9;
                t.t.divider = true;
                t.t.trail = 2;
                float w = kit_tab_width(ui, t.name) + (t.folder[0] ? 40 : 0);
                cui_push_id_int(ui, i);
                cui_rect last = cui_get_rect(ui, cui_make_id(ui, "g-tab"));   /* (its close button hovered: from last frame's place) */
                if (last.w > 0) {
                    cui_rect close = kit_tab_close_rect((cui_rect){ last.x, last.y, last.w - t.t.trail, last.h }, t.t.trail);
                    cui_vec2 m = cui_mouse_pos(ui);
                    t.t.hovered = kit_hovering(ui, "g-tab");
                    t.t.close_hovered = t.t.hovered && m.x >= close.x && m.x < close.x + close.w && m.y >= close.y && m.y < close.y + close.h;
                }
                kit_painted(ui, "g-tab", CUI_PX(w), CUI_PX(KIT_TAB_HEIGHT), paint_tab, &t, sizeof t);
                cui_pop_id(ui);
            }
        }
    }
    BOX(ui, G(wb_lifted)) {
        tab_paint t;
        memset(&t, 0, sizeof t);
        snprintf(t.name, sizeof t.name, "gallery_ui.c");
        t.w = kit_tab_width(ui, t.name);
        kit_painted(ui, "g-lifted", CUI_FILL, CUI_PX(KIT_TAB_HEIGHT + 8), paint_lifted, &t, sizeof t);
    }
    BOX(ui, G(wb_handle)) { kit_painted(ui, "g-handle", CUI_PX(9 * KIT_HANDLE_STEP + 80), CUI_PX(28), paint_handle, NULL, 0); }
    (void)g;
}

/* ---- Agent ---- */

static void tool_row(cui_ctx *ui, int i, int kind, const char *glyph, int mark, const char *verb, const char *arg, const char *meta, bool shimmer) {
    kit_tool_row r;
    memset(&r, 0, sizeof r);
    snprintf(r.verb, sizeof r.verb, "%s", verb);
    snprintf(r.arg, sizeof r.arg, "%s", arg);
    snprintf(r.meta, sizeof r.meta, "%s", meta ? meta : "");
    r.icon = kind;
    r.glyph = glyph;
    r.mark = mark;
    r.shimmer = shimmer;
    r.now = kit_anim_time(ui);
    if (shimmer) kit_wake_anim(ui, 0);
    r.chevron = true;
    cui_push_id_int(ui, i);
    kit_painted(ui, "g-tool-row", CUI_FILL, CUI_PX(24), kit_tool_row_paint, &r, sizeof r);
    cui_pop_id(ui);
}

static void card_actions(cui_ctx *ui, void *u) { (void)u; kit_link(ui, "g-card-reply", G(agent_reply)); }

static void paint_kinds(cui_ctx *ui, cui_rect r, void *user) {   /* each tool kind's mark */
    (void)user;
    for (int k = 0; k < KIT_TK_COUNT; k++) kit_tool_icon(ui, k, r.x + 12 + (float)k * 30, r.y + r.h / 2, kit_c(kit_pal()->text_muted));
}

static void composer_tools(cui_ctx *ui, void *user) {
    gallery *g = user;
    if (kit_chip_menu_begin(ui, "g-chip", &(kit_chip_opts){ .label = G(chip_agent), .brand = "demo", .chevron = true }, 220, NULL)) {
        for (int i = 0; i < 3; i++)
            if (kit_menu_item(ui, i == 0 ? G(chip_agent) : i == 1 ? G(chip_model) : G(chip_mode), .checked = g->chip == i)) g->chip = i;
        kit_menu_end(ui);
    }
}

static void page_agent(cui_ctx *ui, gallery *g) {
    BOX(ui, G(agent_tools)) {
        tool_row(ui, 0, KIT_TK_READ, NULL, 2, G(agent_read), "src/kit.c", "0.2s", false);
        tool_row(ui, 1, KIT_TK_EDIT, NULL, 2, G(agent_edit), "src/controls.c", "+12 \xe2\x88\x92" "3", false);
        tool_row(ui, 2, KIT_TK_SEARCH, NULL, 2, G(agent_search), "kit_segmented", GF(files, KIT_TN("n", 4)), false);
        tool_row(ui, 3, KIT_TK_EXECUTE, NULL, 1, G(agent_run), "ctest --test-dir build", "12s", true);
        tool_row(ui, 4, KIT_TK_FETCH, NULL, 3, G(agent_fetch), "https://example.com/very/long/path/to/a/page", NULL, false);
        tool_row(ui, 5, KIT_TK_AGENT, NULL, 1, G(agent_sub), G(agent_sub_what), "3 \xc2\xb7 2m 10s", true);
        tool_row(ui, 6, -1, NULL, 5, G(agent_waiting), G(agent_waiting_what), NULL, false);
        tool_row(ui, 7, -1, NULL, 4, G(agent_thought), "", "8s", false);
        tool_row(ui, 8, KIT_TK_OTHER, CUI_ICON_LIST_CHECKS, 2, G(agent_list), G(agent_list_what), "0.1s", false);   /* an icon of the program's own */
    }
    BOX(ui, G(agent_kinds)) { kit_painted(ui, "g-kinds", CUI_PX(KIT_TK_COUNT * 30 + 8), CUI_PX(24), paint_kinds, NULL, 0); }
    BOX(ui, G(agent_reply_actions)) {
        const char *reply = G(agent_card_body);
        const char *link = NULL;
        if (kit_card_body(ui, "g-body", reply, strlen(reply), g->body_open, NULL, &link)) {   /* (a body alone, folded) */
            if (kit_link(ui, "g-body-fold", g->body_open ? G(agent_less) : G(agent_more))) g->body_open = !g->body_open;
        }
        cui_row(ui, .gap = 6, .align = CUI_ALIGN_CENTER) {
            kit_reply_actions(ui, "g-reply", reply, KIT_TR_NONE, G(agent_translate));
            kit_copy_action(ui, "g-copy-action", reply);
        }
    }
    BOX(ui, G(agent_card)) {
        kit_card_fact head[3] = { { G(agent_fact_done), KIT_TONE_ADDED, false }, { "haiku", KIT_TONE_MUTED, true }, { "2m 10s", KIT_TONE_DIM, false } };
        const char *body = G(agent_card_body);
        kit_msg_card c = { .who = G(chip_agent), .brand = "demo", .head = head, .nhead = 3, .body = body, .body_len = strlen(body),
                           .open = g->card_open, .note = G(agent_card_note), .more = G(agent_more), .less = G(agent_less),
                           .actions = card_actions };
        if (kit_msg_card_build(ui, "g-card-body", &c).toggle) g->card_open = !g->card_open;
    }
    BOX(ui, G(agent_ask)) {
        kit_ask_card(ui, 1.0) {
            kit_text(ui, G(agent_ask_title), .medium = true);
            kit_ask_body(ui, 220, 4) {
                for (int i = 0; i < 3; i++)
                    if (kit_choice_row(ui, i + 1, g->choice == i, false, i == 0 ? G(agent_choice1) : i == 1 ? G(agent_choice2) : G(agent_choice3),
                                       i == 0 ? G(agent_choice1_desc) : NULL)) g->choice = i;
            }
            cui_row(ui, .width = CUI_FILL, .gap = 8, .justify = CUI_JUSTIFY_END) {
                kit_key_button(ui, "g-ask-no", G(ov_cancel), "Esc", false);
                kit_key_button(ui, "g-ask-yes", G(agent_allow), "\xe2\x86\xb5", true);
            }
        }
    }
    BOX(ui, G(agent_composer)) {
        if (opening2(g, GO_MENTIONS)) snprintf(g->draft, sizeof g->draft, "@");
        if (opening2(g, GO_COMMANDS)) snprintf(g->draft, sizeof g->draft, "/");
        if (opening2(g, GO_CHIP_MENU)) cui_popover_open(ui, "g-chip-menu");
        cui_rect at = g->composer_at;
        kit_composer_opts co;
        memset(&co, 0, sizeof co);
        co.cui.placeholder = G(agent_placeholder);
        co.cui.tools = composer_tools;
        co.cui.tools_user = g;
        co.pane_h = 600;
        co.glow = true;
        kit_composer(ui, "g-composer", g->draft, sizeof g->draft, &co, &g->composer_at);
        if (kit_float_list_begin(ui, "g-mentions", g->draft[0] == '@', at)) {
            static const char *const who[3] = { "Reviewer", "Writer", "demo" };
            for (int i = 0; i < 3; i++) {
                kit_mention_row m;
                memset(&m, 0, sizeof m);
                snprintf(m.name, sizeof m.name, "%s", who[i]);
                snprintf(m.tag, sizeof m.tag, "%s", i < 2 ? G(agent_role) : G(agent_agent));
                if (i == 2) snprintf(m.brand, sizeof m.brand, "demo");
                else m.av = (kit_avatar){ true, i * 3, "", "" };
                m.av.glyph[0] = i < 2 ? who[i][0] : 0;
                m.hl = i == 0;
                cui_push_id_int(ui, i);
                kit_painted(ui, "g-mention", CUI_FILL, CUI_PX(30), kit_mention_row_paint, &m, sizeof m);
                cui_pop_id(ui);
            }
            kit_popover_end(ui);
        }
        if (kit_float_list_begin(ui, "g-commands", g->draft[0] == '/', at)) {
            static const char *const names[3] = { "/compact", "/review", "/model" };
            for (int i = 0; i < 3; i++) {
                kit_command_row c;
                memset(&c, 0, sizeof c);
                snprintf(c.name, sizeof c.name, "%s", names[i]);
                snprintf(c.hint, sizeof c.hint, "%s", i == 2 ? "<name>" : "");
                snprintf(c.desc, sizeof c.desc, "%s", i == 0 ? G(agent_cmd_compact) : i == 1 ? G(agent_cmd_review) : G(agent_cmd_model));
                snprintf(c.group, sizeof c.group, "%s", G(agent_agent));
                c.hl = i == 0;
                cui_push_id_int(ui, i);
                kit_painted(ui, "g-command", CUI_FILL, CUI_PX(30), kit_command_row_paint, &c, sizeof c);
                cui_pop_id(ui);
            }
            kit_popover_end(ui);
        }
    }
}

/* ---- Stress: many rows, long words, small windows (the rules of "可视区域与尺寸") ---- */

#define STRESS_ROWS 500

typedef struct { char path[160]; float w; bool selected; } path_paint;

static void paint_path(cui_ctx *ui, cui_rect r, void *user) {
    const path_paint *p = user;
    char out[160];
    kit_row_band(ui, r, p->selected, true, false);
    kit_fit_text(ui, CUI_FONT_BODY, KIT_FONT, p->path, r.w - 40, true, out, sizeof out);   /* cut in the middle, never past the row */
    cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT, (cui_vec2){ r.x + 20, kit_text_top(ui, CUI_FONT_BODY, KIT_FONT, r.y, r.h) }, kit_c(kit_pal()->text), out, -1);
}

static void page_stress(cui_ctx *ui, gallery *g) {
    BOX(ui, GF(stress_rows, KIT_TN("n", STRESS_ROWS))) {
        int first = 0, last = -1;
        cui_virtual_list(ui, "g-stress-list", STRESS_ROWS, KIT_TREE_ROW, CUI_PX(220), &first, &last) {
            for (int i = first; i <= last && i < STRESS_ROWS; i++) {
                path_paint p;
                snprintf(p.path, sizeof p.path, "~/Projects/a-rather-long-project-name-%03d/src/some/deeply/nested/folder/file-%03d.c", i, i);
                p.selected = i == 2;
                cui_push_id_int(ui, i);
                kit_painted(ui, "g-path", CUI_FILL, CUI_PX(KIT_TREE_ROW), paint_path, &p, sizeof p);
                cui_pop_id(ui);
            }
        }
        g->stress_built = last - first + 1;
    }
    BOX(ui, G(stress_long)) {   /* an id with no place to break: it breaks at the edge, the box does not widen */
        kit_text(ui, "sha256:9f2c1e7d4b8a6f03e5d2c9b17a4e8f6d3c2b1a0e9f8d7c6b5a4f3e2d1c0b9a8f7e6d5c4b3a2f1e0d9c8b7a6", .mono = true, .anywhere = true, .fill = true);
        kit_text(ui, G(stress_sentence), .fill = true);
    }
    BOX(ui, G(stress_many)) {   /* 30 buttons: the row wraps in a narrow window */
        cui_row(ui, .width = CUI_FILL, .gap = 6, .wrap = true) {
            for (int i = 0; i < 30; i++) {
                cui_push_id_int(ui, i);
                kit_button(ui, "g-many", GF(menu_long_item, KIT_TN("n", i + 1)), KIT_BUTTON_NEUTRAL, true);
                cui_pop_id(ui);
            }
        }
    }
    BOX(ui, G(stress_select)) {   /* a select of 200: its menu scrolls within the window */
        static char labels[200][24];
        static const char *ptrs[200];
        for (int i = 0; i < 200; i++) { snprintf(labels[i], sizeof labels[i], "%s", GF(menu_long_item, KIT_TN("n", i + 1))); ptrs[i] = labels[i]; }
        if (opening2(g, GO_BIG_SELECT)) cui_popover_open(ui, "g-big-select-menu");
        cui_row(ui, .width = CUI_FILL) {
            cui_spacer(ui);   /* (at the right edge: the menu keeps inside the window) */
            kit_select(ui, "g-big-select", ptrs, 200, &g->big_select, 0);
        }
    }
}

void gallery_page2(cui_ctx *ui, gallery *g) {
    switch (g->page) {
    case GP_DATA: page_data(ui, g); break;
    case GP_LAYOUT: page_layout(ui, g); break;
    case GP_WORKBENCH: page_workbench(ui, g); break;
    case GP_AGENT: page_agent(ui, g); break;
    case GP_STRESS: page_stress(ui, g); break;
    }
}
