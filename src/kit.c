/* ycode's components over CUI (kit.h): rows, group headers, fields, buttons, tools, cards and
 * popovers, every look from the theme. Winc's looks (crates/winc-app/src/view.rs draw_button,
 * draw_toggle, draw_search_options, field_box, draw_card; app/animation.rs TREE_ANIMATION;
 * view/workspace/sidebar.rs rows; Apache-2.0). */
#include "ykit/kit.h"
#include "kit_internal.h"
#include "i18n/kit_tr_ids.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

/* ---- rows ---- */

kit_color kit_item_color(bool selected, bool focused, bool hovered) {
    const kit_palette *p = kit_pal();
    if (selected) return focused ? p->selected : p->selected_unfocused;
    if (hovered) return p->hover;
    return kit_alpha(p->hover, 0);
}

void kit_item_band(cui_ctx *ui, cui_rect r, bool selected, bool focused, bool hovered) {
    if (!selected && !hovered) return;
    cui_draw_rect(ui, (cui_rect){ r.x, r.y + 1, r.w, r.h - 2 }, CUI_CORNERS(KIT_RADIUS_ROW), kit_c(kit_item_color(selected, focused, hovered)));
}

void kit_row_band(cui_ctx *ui, cui_rect row, bool selected, bool focused, bool hovered) {
    kit_item_band(ui, kit_band_of(row), selected, focused, hovered);
}

cui_rect kit_band_of(cui_rect row) { return (cui_rect){ row.x + KIT_ROW_INSET, row.y, row.w - 2 * KIT_ROW_INSET, row.h }; }
float kit_level_x(cui_rect band, int level) { return band.x + KIT_LEVEL_PAD(level); }
float kit_level_chevron(cui_ctx *ui, cui_rect band, int level, float turn) {
    float x = kit_level_x(band, level);
    kit_icon_chevron(ui, x - KIT_LEVEL_CONTENT + KIT_LEVEL_CHEVRON, band.y + band.h / 2, 6, turn * 1.57079633f, kit_c(kit_pal()->text_dim));
    return x;
}

void kit_reveal_row(cui_ctx *ui, const char *scroll_id, int row, float row_h, float view_h) {
    float at = cui_scroll_get(ui, scroll_id).y, y = (float)row * row_h;
    if (y < at) cui_scroll_jump(ui, scroll_id, y);
    else if (y + row_h > at + view_h) cui_scroll_jump(ui, scroll_id, y + row_h - view_h);
}

/* ---- lists that open and close ----
 * Winc's TREE_ANIMATION (app/animation.rs, Apache-2.0): a folder of the tree, a group of changes or
 * of sessions opens and closes in 160 ms, its rows revealed from the top as the box around them
 * grows, its chevron turning with it. The caller asks the progress once a frame and draws the rows
 * while it is above 0, inside ui_fold_begin and ui_fold_end. */
#define FOLD_TIME 0.16f

float kit_fold_progress(cui_ctx *ui, const char *id, bool open) {
    return cui_animate_spring(ui, cui_make_id(ui, id), open ? 1.0f : 0.0f, FOLD_TIME, 0);
}

#define EASE_TIME 0.22f
float kit_ease_progress(cui_ctx *ui, const char *id, bool open) {
    return cui_animate_ease(ui, cui_make_id(ui, id), open ? 1.0f : 0.0f, EASE_TIME);
}

float kit_squeeze_opacity(float progress) {
    float a = 1.0f - progress * 1.5f;
    return a < 0.01f ? 0.01f : a > 1 ? 1 : a;   /* (a box's opacity 0 means opaque) */
}

bool kit_fold_begin(cui_ctx *ui, float progress, bool open, float full_h) {
    if (!open && progress <= 0.002f) return false;
    if (open && progress >= 0.998f) cui_column_begin(ui, &(cui_box){ .width = CUI_FILL });   /* settled: as high as the rows */
    else cui_column_begin(ui, &(cui_box){ .width = CUI_FILL, .height = CUI_PX(roundf(full_h * progress)), .clip = true });
    return true;
}

void kit_fold_end(cui_ctx *ui) { cui_box_end(ui); }


/* ---- group headers ---- */

typedef struct {
    char title[96], count[24];
    int box, level;
    float turn;
    bool hovered, pill, muted, flush;
} group_paint;

#define BOX_HALF 7.0f   /* a check box in an icon's place: its middle from the content's start */

static void paint_group(cui_ctx *ui, cui_rect row, void *user) {
    const group_paint *g = user;
    const kit_palette *p = kit_pal();
    cui_rect band = g->flush ? row : kit_band_of(row);
    kit_item_band(ui, band, false, false, g->hovered);
    float cy = row.y + row.h / 2, x = kit_level_chevron(ui, band, g->level, g->turn), end = band.x + band.w - 8;
    if (g->box != KIT_NO_BOX) {
        kit_icon_checkbox(ui, x + BOX_HALF, cy, g->box, kit_c(p->accent_fill), kit_c(p->text_dim), kit_c(p->text_on_accent));
        x += KIT_LEVEL_ICON;
    }
    cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT, (cui_vec2){ x, kit_text_top(ui, CUI_FONT_BODY, KIT_FONT, row.y, row.h) }, kit_c(g->muted ? p->text_dim : p->text_muted),
                  g->title, -1);
    if (!g->count[0]) return;
    float cw = cui_measure_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, g->count, -1).width;
    if (g->pill) {
        float bw = cw + 12 > 20 ? cw + 12 : 20;
        cui_rect pill = { end - bw, cy - 9, bw, 18 };
        cui_draw_rect(ui, pill, CUI_CORNERS(9), kit_c(p->hover));
        cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, (cui_vec2){ pill.x + (pill.w - cw) / 2, kit_text_top(ui, CUI_FONT_BODY, KIT_FONT_SMALL, pill.y, pill.h) },
                      kit_c(p->text_muted), g->count, -1);
    } else
        cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, (cui_vec2){ end - cw, kit_text_top(ui, CUI_FONT_BODY, KIT_FONT_SMALL, row.y, row.h) },
                      kit_c(p->text_dim), g->count, -1);
}

int kit_group_ex(cui_ctx *ui, const char *id, bool open, float *fold, const kit_group_opts *o) {
    group_paint g;
    memset(&g, 0, sizeof g);
    kit__snprintf(g.title, sizeof g.title, "%s", o->title ? o->title : "");
    kit__snprintf(g.count, sizeof g.count, "%s", o->count ? o->count : "");
    g.box = o->box;
    g.level = o->level;
    g.flush = o->flush;
    g.pill = o->count_pill;
    g.muted = o->muted_title;
    char fid[80];
    kit__snprintf(fid, sizeof fid, "%s-fold", id);
    g.turn = kit_fold_progress(ui, fid, open);
    if (fold) *fold = g.turn;
    g.hovered = kit_hovering(ui, id);
    cui_rect last = cui_get_rect(ui, cui_make_id(ui, id));
    cui_canvas_result r = kit_painted(ui, id, CUI_FILL, CUI_PX(o->height > 0 ? o->height : KIT_TREE_ROW), paint_group, &g, sizeof g);
    if (!r.clicked) return KIT_HIT_NONE;
    cui_vec2 m = cui_mouse_pos(ui);
    float box = kit_level_x(g.flush ? last : kit_band_of(last), g.level) + BOX_HALF;
    if (g.box != KIT_NO_BOX && m.x >= box - 8 && m.x < box + 8) return KIT_HIT_BOX;
    return KIT_HIT_ROW;
}

/* ---- fields ---- */

void kit_field_begin(cui_ctx *ui, const char *id, bool focused, float height) {
    const kit_palette *p = kit_pal();
    cui_row_begin(ui, &(cui_box){ .id = id, .width = CUI_FILL, .height = CUI_PX(height > 0 ? height : 24), .align = CUI_ALIGN_CENTER, .radius = KIT_RADIUS_ROW,
                                  .bg = focused ? kit_c(p->editor_bg) : kit_over(p->editor_bg, p->hover), .border = focused ? 1.0f : 0.0f,
                                  .border_color = kit_c(p->accent), .pad_left = 2, .pad_right = 2, .gap = 2 });
}

void kit_field_end(cui_ctx *ui) { cui_box_end(ui); }

int kit_field_text(cui_ctx *ui, const char *id, char *buf, size_t cap, const char *placeholder, bool autofocus, float height, bool *focused) {
    int r = cui_input(ui, id, buf, cap, .bare = true, .placeholder = placeholder, .height = height > 0 ? height : 20, .width = CUI_FILL, .autofocus = autofocus);
    if (focused) *focused = cui_focused_id(ui) == cui_last_id(ui) && cui_window_focused(ui);
    return r;
}

/* ---- buttons ---- */

typedef struct { char label[64]; int style; bool hovered, enabled, answer; } button_paint;

/* a dialog's own: the one that goes on filled, the one that deletes filled with red, any other a fill with a line round it */
static void paint_answer(cui_ctx *ui, cui_rect r, const button_paint *b) {
    const kit_palette *p = kit_pal();
    bool filled = b->style == KIT_BUTTON_PRIMARY || b->style == KIT_BUTTON_DANGER;
    float k = b->enabled ? 1.0f : 0.45f;
    if (filled) {
        kit_color bg = b->style == KIT_BUTTON_DANGER ? p->error_fill : p->accent_fill;
        cui_draw_rect(ui, r, CUI_CORNERS(KIT_RADIUS_FIELD), kit_c(kit_alpha(bg, bg.a * k)));
        if (b->hovered && b->enabled) cui_draw_rect(ui, r, CUI_CORNERS(KIT_RADIUS_FIELD), kit_c(kit_alpha(p->text_on_accent, 0.1f)));
    } else {
        cui_draw_rect_border(ui, r, CUI_CORNERS(KIT_RADIUS_FIELD), kit_c(p->button_bg), kit_c(b->hovered && b->enabled ? p->field_border_hover : p->button_border), 1);
        if (b->hovered && b->enabled) cui_draw_rect(ui, r, CUI_CORNERS(KIT_RADIUS_FIELD), kit_c(p->hover));
    }
    cui_font font = filled ? CUI_FONT_MEDIUM : CUI_FONT_BODY;
    float w = cui_measure_text(ui, font, KIT_FONT, b->label, -1).width;
    cui_draw_text(ui, font, KIT_FONT, (cui_vec2){ r.x + (r.w - w) / 2, kit_text_top(ui, font, KIT_FONT, r.y, r.h) },
                  kit_c(filled ? kit_alpha(p->text_on_accent, b->enabled ? 1.0f : 0.7f) : b->enabled ? p->text : p->text_dim), b->label, -1);
}

static void paint_button(cui_ctx *ui, cui_rect r, void *user) {
    const button_paint *b = user;
    const kit_palette *p = kit_pal();
    kit_color bg = { 0, 0, 0, 0 };
    if (b->answer && b->style != KIT_BUTTON_TINTED) { paint_answer(ui, r, b); return; }
    if (b->style == KIT_BUTTON_TINTED) bg = kit_alpha(p->accent_fill, b->enabled ? (b->hovered ? 0.30f : 0.20f) : 0.10f);
    else if (b->style == KIT_BUTTON_NEUTRAL) bg = b->hovered && b->enabled ? p->selected_inactive : p->hover;
    else if (b->style == KIT_BUTTON_PRIMARY) bg = kit_alpha(p->accent_fill, b->enabled ? (b->hovered ? 0.88f : 1.0f) : 0.45f);
    else if (b->style == KIT_BUTTON_DANGER) bg = kit_alpha(p->error, b->enabled ? (b->hovered ? 0.30f : 0.20f) : 0.10f);
    else if (b->hovered && b->enabled) bg = p->hover;
    if (bg.a > 0) cui_draw_rect(ui, r, CUI_CORNERS(KIT_RADIUS_ROW), kit_c(bg));
    float w = cui_measure_text(ui, CUI_FONT_BODY, KIT_FONT, b->label, -1).width;
    cui_color c = kit_c(b->style == KIT_BUTTON_PRIMARY ? kit_alpha(p->text_on_accent, b->enabled ? 1.0f : 0.7f)
                       : !b->enabled ? p->text_dim
                       : b->style == KIT_BUTTON_TINTED ? p->accent
                       : b->style == KIT_BUTTON_DANGER ? p->error
                       : b->hovered ? p->text : p->text_muted);
    cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT, (cui_vec2){ r.x + (r.w - w) / 2, kit_text_top(ui, CUI_FONT_BODY, KIT_FONT, r.y, r.h) }, c, b->label, -1);
}

static char test_press[128];
static int test_skip;
void kit_test_press(const char *what, int skip) { kit__snprintf(test_press, sizeof test_press, "%s", what ? what : ""); test_skip = skip; }
bool kit__test_pressed(const char *id, const char *label) {
    if (!test_press[0] || ((!id || strcmp(id, test_press)) && (!label || strcmp(label, test_press)))) return false;
    if (test_skip-- > 0) return false;
    test_press[0] = 0;
    return true;
}

bool kit_button(cui_ctx *ui, const char *id, const char *label, int style, bool enabled) { return kit_button_ex(ui, id, label, style, enabled, NULL); }

bool kit_button_ex(cui_ctx *ui, const char *id, const char *label, int style, bool enabled, const char *tip) {
    button_paint b;
    memset(&b, 0, sizeof b);
    kit__snprintf(b.label, sizeof b.label, "%s", label);
    b.style = style;
    b.enabled = enabled;
    b.answer = kit__answers();
    b.hovered = kit_hovering(ui, id);
    float w = cui_measure_text(ui, b.answer ? CUI_FONT_MEDIUM : CUI_FONT_BODY, KIT_FONT, label, -1).width + (b.answer ? 28 : 24);
    bool clicked = kit_painted(ui, id, CUI_PX(w), CUI_PX(b.answer ? KIT_BUTTON_DIALOG : KIT_BUTTON_SMALL + 2), paint_button, &b, sizeof b).clicked || kit__test_pressed(id, label);
    if (b.hovered && enabled) cui_set_cursor(ui, CUI_CURSOR_HAND);
    if (b.hovered && tip) cui_tooltip(ui, tip);
    return clicked && enabled;
}

/* ---- the small buttons of search fields and the find bar ----
 * Winc's draw_button, draw_toggle and draw_search_options (view.rs, Apache-2.0): a toggle on
 * takes the selection's tint and its mark the accent; another button on (pressed) the neutral
 * selection; hovered, a light layer over either. */
typedef struct { int kind; bool on, hovered, enabled; float turn; } tool_paint;

static void paint_tool(cui_ctx *ui, cui_rect r, void *user) {
    const tool_paint *t = user;
    const kit_palette *p = kit_pal();
    bool toggle = t->kind == KIT_TOOL_CASE || t->kind == KIT_TOOL_WORD || t->kind == KIT_TOOL_REGEX || t->kind == KIT_TOOL_FILTER || t->kind == KIT_TOOL_IGNORED;
    if (t->on && toggle) cui_draw_rect(ui, r, CUI_CORNERS(KIT_RADIUS_ROW), kit_c(p->selected));
    else if (t->on) cui_draw_rect(ui, r, CUI_CORNERS(KIT_RADIUS_ROW), kit_c(p->selected_inactive));
    if (t->hovered && t->enabled) cui_draw_rect(ui, r, CUI_CORNERS(KIT_RADIUS_ROW), kit_c(p->hover));
    cui_color c = kit_c(!t->enabled ? p->text_dim : t->on && toggle ? p->accent : p->text_muted);
    float cx = r.x + r.w / 2, cy = r.y + r.h / 2;
    switch (t->kind) {
    case KIT_TOOL_CHEVRON: kit_icon_chevron(ui, cx, cy, 6.5f, t->turn * 1.57079633f, c); break;
    case KIT_TOOL_CASE: case KIT_TOOL_WORD: {
        const char *label = t->kind == KIT_TOOL_CASE ? "Aa" : "ab";
        float w = cui_measure_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, label, -1).width;
        float top = kit_text_top(ui, CUI_FONT_BODY, KIT_FONT_SMALL, r.y - (t->kind == KIT_TOOL_WORD ? 2 : 0), r.h);
        cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, (cui_vec2){ cx - w / 2, top }, c, label, -1);
        if (t->kind == KIT_TOOL_WORD) kit_icon_word_bracket(ui, cx, cy + 6, 13, c);
        break;
    }
    case KIT_TOOL_REGEX: kit_icon_regex(ui, cx, cy, c); break;
    case KIT_TOOL_FILTER: kit_icon_filter(ui, cx, cy, c); break;
    case KIT_TOOL_REPLACE: kit_icon_replace(ui, cx, cy, false, c); break;
    case KIT_TOOL_REPLACE_ALL: kit_icon_replace(ui, cx, cy, true, c); break;
    case KIT_TOOL_IGNORED: kit_icon_ignored_files(ui, cx, cy, c); break;
    case KIT_TOOL_UP: kit_icon_chevron(ui, cx, cy, 8, -1.57079633f, c); break;
    case KIT_TOOL_DOWN: kit_icon_chevron(ui, cx, cy, 8, 1.57079633f, c); break;
    case KIT_TOOL_CLOSE: kit_icon_close(ui, cx, cy, 7, c); break;
    case KIT_TOOL_PLUS: kit_icon_plus(ui, cx, cy, 9, c); break;
    }
}

bool kit_tool(cui_ctx *ui, const char *id, int kind, bool on, bool enabled, float turn, const char *tip, float w, float h) {
    tool_paint tp = { kind, on, kit_hovering(ui, id), enabled, turn };
    cui_canvas_result r = kit_painted(ui, id, CUI_PX(w), CUI_PX(h), paint_tool, &tp, sizeof tp);
    if (tp.hovered && tip) cui_tooltip(ui, tip);
    return r.clicked && enabled;
}


/* ---- chips: the composer's pickers ---- */

static int avatars_painted;   /* self test */
int kit_test_avatars(bool reset) { int n = avatars_painted; if (reset) avatars_painted = 0; return n; }

void kit_paint_avatar(cui_ctx *ui, const kit_avatar *a, float cx, float cy, float d) {
    avatars_painted++;
    const kit_badge_colors *b = &kit_pal()->badges[(a->color < 0 ? 0 : a->color) % KIT_BADGE_COLORS];
    cui_draw_circle(ui, (cui_vec2){ cx, cy }, d / 2, kit_c(b->bg));
    float s = d * 0.7f;
    if (a->brand[0] && ui_icon_brand(ui, a->brand, cx - s / 2, cy - s / 2, s, kit_c(b->fg))) return;
    const char *g = a->glyph[0] ? a->glyph : "?";
    float fs = d * 0.6f;
    cui_text_metrics m = cui_measure_text(ui, CUI_FONT_MEDIUM, fs, g, -1);
    cui_draw_text(ui, CUI_FONT_MEDIUM, fs, (cui_vec2){ cx - m.width / 2, cy - m.height / 2 }, kit_c(b->fg), g, -1);
}

typedef struct { char label[120], brand[64]; bool chevron, open, hovered; int join; kit_avatar av; } chip_paint;

#define CHIP_PAD 6.0f
#define CHIP_MARK 14.0f
#define CHIP_CHEVRON 10.0f

static void paint_chip(cui_ctx *ui, cui_rect r, void *user) {
    const chip_paint *c = user;
    const kit_palette *p = kit_pal();
    float rad = KIT_RADIUS_ROW;
    cui_corners k = c->join == KIT_CHIP_LEFT ? (cui_corners){ rad, 0, 0, rad } : c->join == KIT_CHIP_RIGHT ? (cui_corners){ 0, rad, rad, 0 } : CUI_CORNERS(rad);
    if (c->open || c->hovered) cui_draw_rect(ui, r, k, kit_c(c->open ? p->selected_inactive : p->hover));
    /* a pair rests as the other chips do, no frame: a thin line between its parts, drawn by the left one */
    if (c->join == KIT_CHIP_LEFT) cui_draw_rect(ui, (cui_rect){ r.x + r.w - 1, r.y + 6, 1, r.h - 12 }, CUI_CORNERS(0), kit_c(p->border));
    cui_color ink = kit_c(c->open || c->hovered ? p->text : p->text_muted);
    float x = r.x + CHIP_PAD;
    if (c->av.on) { kit_paint_avatar(ui, &c->av, x + CHIP_MARK / 2, r.y + r.h / 2, CHIP_MARK + 2); x += CHIP_MARK + 5; }
    else if (c->brand[0] && ui_icon_brand(ui, c->brand, x, r.y + (r.h - CHIP_MARK) / 2, CHIP_MARK, ink)) x += CHIP_MARK + 5;
    cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT, (cui_vec2){ x, kit_text_top(ui, CUI_FONT_BODY, KIT_FONT, r.y, r.h) }, ink, c->label, -1);
    if (c->chevron) kit_icon_chevron(ui, r.x + r.w - CHIP_PAD - CHIP_CHEVRON / 2, r.y + r.h / 2, 5.0f, 1.57079633f, ink);
}

bool kit_chip_ex(cui_ctx *ui, const char *id, const kit_chip_opts *o) {
    chip_paint c;
    memset(&c, 0, sizeof c);
    kit__snprintf(c.label, sizeof c.label, "%s", o->label ? o->label : "");
    const char *brand = o->brand;   /* (the host's brand callbacks know an application's names: a profile's base's mark) */
    if (brand && kit__has_brand(brand)) kit__snprintf(c.brand, sizeof c.brand, "%s", brand);
    if (o->avatar && o->avatar->on) c.av = *o->avatar;
    c.chevron = o->chevron;
    c.open = o->open;
    c.join = o->join;
    c.hovered = !o->inert && kit_hovering(ui, id);
    float w = CHIP_PAD * 2 + cui_measure_text(ui, CUI_FONT_BODY, KIT_FONT, c.label, -1).width + (c.brand[0] || c.av.on ? CHIP_MARK + 5 : 0) + (c.chevron ? CHIP_CHEVRON + 3 : 0);
    bool clicked = kit_painted(ui, id, CUI_PX(ceilf(w)), CUI_PX(KIT_BUTTON_SMALL), paint_chip, &c, sizeof c).clicked;
    if (c.hovered) cui_set_cursor(ui, CUI_CURSOR_HAND);
    if (c.hovered && o->tip && !o->open) cui_tooltip(ui, o->tip);
    return clicked && !o->inert;
}

/* ---- cards and popovers ---- */

void kit_card(cui_ctx *ui, cui_rect r, float radius, float k) {
    const kit_palette *p = kit_pal();
    cui_shadow s = cui_theme_get(ui)->shadow_floating[0];   /* (the one what floats has everywhere: kit_theme_apply) */
    cui_draw_shadow(ui, r, CUI_CORNERS(radius), s.blur, s.spread, (cui_vec2){ 0, s.y }, (cui_color){ 0, 0, 0, (uint8_t)(s.alpha * k * 255) });
    cui_draw_rect_border(ui, r, CUI_CORNERS(radius), kit_c(kit_alpha(p->popup_bg, k)), kit_c(kit_alpha(p->popup_border, k)), 1);
}

bool kit_popover_begin_ex(cui_ctx *ui, const char *id, const kit_popover_opts *o) {
    if (o->anchor.w > 0) cui_popover_anchor(ui, id, o->anchor);
    if (o->keep_open) cui_popover_keep_open(ui, id, true);   /* the default (close on blur) is CUI's */
    return kit__over_shown(ui, cui_popover_begin(ui, id, &(cui_popover_opts){ .placement = o->placement, .width = o->width, .pad = o->pad > 0 ? o->pad : 6, .gap = o->gap > 0 ? o->gap : 0.01f /* flush: CUI reads 0 as its default 10 */,
                                                           .max_height = o->max_height, .hover = o->hover, .border = o->border, .bare = o->bare }));
}

void kit_popover_end(cui_ctx *ui) { cui_popover_end(ui); }

typedef struct { bool open, held; uint32_t what; } confirm_state;   /* open last frame; the Enter down since before it opened; its words then */

static uint32_t words_hash(const char *a, const char *b) {   /* FNV-1a */
    uint32_t h = 2166136261u;
    for (; a && *a; a++) h = (h ^ (uint8_t)*a) * 16777619u;
    for (h *= 16777619u; b && *b; b++) h = (h ^ (uint8_t)*b) * 16777619u;
    return h;
}

bool kit_confirm_ex(cui_ctx *ui, const char *id, const kit_confirm_opts *o) {
    confirm_state *st = cui_state(ui, cui_make_id(ui, id) ^ 0x434F4E46u, sizeof *st);
    bool open = cui_popover_is_open(ui, id), enter = cui_key_pressed(ui, CUI_KEY_ENTER);
    uint32_t what = words_hash(o->title, o->description);
    if (open && st->open && what != st->what) { cui_popover_close(ui, id); open = false; }   /* (its row is another thing's now) */
    if (open && !st->open) { st->held = enter || cui_key_down(ui, CUI_KEY_ENTER); st->what = what; }
    else if (!cui_key_down(ui, CUI_KEY_ENTER) && !enter) st->held = false;
    st->open = open;
    bool yes = false, no = false;
    kit_popover(ui, id, .placement = o->placement, .width = o->width > 0 ? o->width : 300, .pad = 14, .gap = 5) {
        if (o->title) kit_text(ui, o->title, .medium = true, .fill = true, .anywhere = true);
        if (o->description) kit_text(ui, o->description, .small = true, .tone = KIT_TONE_MUTED, .fill = true, .anywhere = true);
        cui_row(ui, .width = CUI_FILL, .gap = 8, .justify = CUI_JUSTIFY_END, .align = CUI_ALIGN_CENTER, .pad_top = 7, .wrap = true) {
            kit__answers_begin();
            no = kit_button(ui, "kit-no", o->cancel ? o->cancel : kit_tr(&kit_tr_kit, KIT_TR_cancel), KIT_BUTTON_GHOST, true);
            yes = kit_button(ui, "kit-yes", o->action ? o->action : kit_tr(&kit_tr_kit, KIT_TR_confirm), o->plain ? KIT_BUTTON_PRIMARY : KIT_BUTTON_DANGER, true);
            kit__answers_end();
        }
    }
    if (open && enter && !st->held && !no && !cui_wants_keyboard(ui)) yes = true;
    if (!open) yes = false;   /* (closing: its last frames answer nothing) */
    if (yes || no) cui_popover_close(ui, id);
    return yes;
}
