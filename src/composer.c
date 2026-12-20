/* The composer's parts (composer.h): taken out of ycode's composer (src/ui/views/composer.c), drawn the same. */
#include "kit_internal.h"
#include "ykit/composer.h"
#include <ctype.h>
#include <math.h>

int kit_composer(cui_ctx *ui, const char *id, char *buf, size_t cap, const kit_composer_opts *o, cui_rect *rect) {
    const kit_palette *p = kit_pal();
    /* at most 40 % of the pane (the conversation and all under it), which its own height does not change: of the
     * conversation's height it was a loop (taller composer, lower view, fewer lines, shorter composer...) that,
     * whole lines rounding it, flipped between two heights each frame once something under it grew (the tray opened) */
    int max_lines = o->pane_h > 0 ? (int)(o->pane_h * 0.4f / (KIT_FONT * 1.5f)) : 12;
    if (max_lines < 3) max_lines = 3;
    char gid[96], kid[96];
    kit__snprintf(gid, sizeof gid, "%s-glow", id);
    kit__snprintf(kid, sizeof kid, "%s-glow-k", id);
    float glow = kit_ease_progress(ui, kid, o->glow);
    cui_composer_opts c = o->cui;
    c.max_lines = max_lines;
    c.atom_color = kit_c(p->accent);
    c.bg = kit_c(p->group_bg);   /* Winc's input bar: group_bg, radius 10, no shadow */
    c.border_color = kit_over(p->group_bg, p->border);
    c.radius = 10;
    c.flat = true;
    c.button_size = 26;
    c.round_buttons = true;
    int ev = 0;
    kit_glow(ui, gid, glow, 10) {
        ev = cui_chat_composer_ex(ui, id, buf, cap, &c);
        if (rect) *rect = cui_last_rect(ui);
    }
    return ev;
}

bool kit_float_list_begin(cui_ctx *ui, const char *id, bool shown, cui_rect anchor) {
    if (!shown || anchor.w <= 0) { if (cui_popover_is_open(ui, id)) cui_popover_close(ui, id); return false; }
    if (!cui_popover_is_open(ui, id)) cui_popover_open(ui, id);
    return kit_popover_begin_ex(ui, id, &(kit_popover_opts){ .placement = CUI_PLACE_TOP_START, .width = anchor.w, .pad = 6,
                                                            .anchor = anchor, .keep_open = true });   /* (no gap: rows flush, as in the tree) */
}

void kit_mention_row_paint(cui_ctx *ui, cui_rect r, void *user) {
    const kit_mention_row *w = user;
    const kit_palette *p = kit_pal();
    const kit_host *h = kit_host_get();
    kit_item_band(ui, r, w->hl, false, w->hovered);
    float cy = r.y + r.h / 2, x = r.x + 34, right = r.x + r.w - 10;
    if (w->av.on) kit_paint_avatar(ui, &w->av, r.x + 15, cy, 16);
    else if (!w->brand[0] || !h->brand || !h->brand(ui, w->brand, r.x + 8, roundf(cy - 7), 14, kit_c(p->text_muted))) {
        kit_avatar fb = { .on = true };   /* no mark of its own: its initial, as a role without an icon */
        fb.glyph[0] = (char)toupper((unsigned char)w->name[0]);
        if ((unsigned char)fb.glyph[0] >= 0x80) fb.glyph[0] = '?';
        kit_paint_avatar(ui, &fb, r.x + 15, cy, 16);
    }
    float tw = cui_measure_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, w->tag, -1).width;
    cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, (cui_vec2){ right - tw, kit_text_top(ui, CUI_FONT_BODY, KIT_FONT_SMALL, r.y, r.h) }, kit_c(p->text_dim), w->tag, -1);
    right -= tw + 12;
    float ty = kit_text_top(ui, CUI_FONT_BODY, KIT_FONT, r.y, r.h);
    cui_push_clip(ui, (cui_rect){ x, r.y, right > x ? right - x : 0, r.h });
    float mw = cui_measure_text(ui, CUI_FONT_BODY, KIT_FONT, w->name, (int)w->marked).width;
    if (w->marked) cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT, (cui_vec2){ x, ty }, kit_c(p->accent), w->name, (int)w->marked);
    cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT, (cui_vec2){ x + mw, ty }, kit_c(p->text), w->name + w->marked, -1);
    cui_pop_clip(ui);
}

void kit_command_row_paint(cui_ctx *ui, cui_rect r, void *user) {
    const kit_command_row *w = user;
    const kit_palette *p = kit_pal();
    if (w->hl || w->hovered) cui_draw_rect(ui, r, CUI_CORNERS(KIT_RADIUS_ROW), kit_c(w->hl ? p->selected_inactive : p->hover));
    float ty = kit_text_top(ui, CUI_FONT_BODY, KIT_FONT, r.y, r.h), x = r.x + 10, right = r.x + r.w - 10;
    float gw = cui_measure_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, w->group, -1).width;
    cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, (cui_vec2){ right - gw, kit_text_top(ui, CUI_FONT_BODY, KIT_FONT_SMALL, r.y, r.h) }, kit_c(p->text_dim), w->group, -1);
    right -= gw + 14;
    cui_push_clip(ui, (cui_rect){ x, r.y, right - x, r.h });
    cui_draw_text(ui, CUI_FONT_MEDIUM, KIT_FONT, (cui_vec2){ x, ty }, kit_c(p->text), w->name, -1);
    x += cui_measure_text(ui, CUI_FONT_MEDIUM, KIT_FONT, w->name, -1).width + 8;
    if (w->hint[0]) {
        cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT, (cui_vec2){ x, ty }, kit_c(p->text_dim), w->hint, -1);
        x += cui_measure_text(ui, CUI_FONT_BODY, KIT_FONT, w->hint, -1).width + 12;
    }
    cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT, (cui_vec2){ x, ty }, kit_c(p->text_muted), w->desc, -1);
    cui_pop_clip(ui);
}

bool kit_chip_menu_begin(cui_ctx *ui, const char *id, const kit_chip_opts *o, float width, bool *open) {
    char menu[64];
    kit__snprintf(menu, sizeof menu, "%s-menu", id);
    kit_chip_opts c = *o;
    c.open = cui_popover_is_open(ui, menu);
    if (kit_chip_ex(ui, id, &c)) cui_popover_toggle(ui, menu);
    if (open) *open = c.open;
    return kit_menu_begin_ex(ui, menu, &(kit_menu_opts){ .placement = CUI_PLACE_TOP_START, .width = width, .motion = true });
}
