/* An agent's tool call as a row (toolrow.h): taken out of ycode's conversation (src/ui/views/chat.c, its tool_icon and
 * paint_item_row), drawn the same. */
#include "kit_internal.h"
#include "ykit/toolrow.h"


/* a 14 point line mark for the kind, centered on (cx, cy) (research/ycode-对话页优化设计.html 6.1) */
void kit_tool_icon(cui_ctx *ui, int kind, float cx, float cy, cui_color c) {
    switch (kind) {
    case KIT_TK_READ: kit_icon_files(ui, cx, cy, 0.85f, c); break;
    case KIT_TK_EDIT:   /* a pencil: its body, the tip's edge, a line under it */
        cui_draw_line(ui, (cui_vec2){ cx - 4.0f, cy + 3.0f }, (cui_vec2){ cx + 3.0f, cy - 4.0f }, 2.4f, c);
        cui_draw_line(ui, (cui_vec2){ cx - 5.0f, cy + 4.6f }, (cui_vec2){ cx - 3.6f, cy + 1.8f }, 1.2f, c);
        cui_draw_line(ui, (cui_vec2){ cx - 1.0f, cy + 5.5f }, (cui_vec2){ cx + 5.5f, cy + 5.5f }, 1.2f, c);
        break;
    case KIT_TK_SEARCH: kit_icon_search(ui, cx, cy, 0.85f, c); break;
    case KIT_TK_EXECUTE: kit_icon_terminal(ui, cx, cy, c); break;
    case KIT_TK_FETCH:   /* a globe: the ring, the equator, a meridian */
        cui_draw_arc(ui, (cui_vec2){ cx, cy }, 5.6f, 0, 6.2832f, 1.2f, c);
        cui_draw_line(ui, (cui_vec2){ cx - 5.6f, cy }, (cui_vec2){ cx + 5.6f, cy }, 1.1f, c);
        cui_draw_arc(ui, (cui_vec2){ cx + 6.0f, cy }, 7.4f, 2.43f, 3.85f, 1.1f, c);
        cui_draw_arc(ui, (cui_vec2){ cx - 6.0f, cy }, 7.4f, -0.71f, 0.71f, 1.1f, c);
        break;
    case KIT_TK_LIST: kit_icon_folder_line(ui, cx, cy, c); break;
    case KIT_TK_AGENT: kit_icon_sessions(ui, cx, cy, 0.8f, c); break;   /* a sub-agent: a conversation of its own */
    default: kit_icon_gear(ui, cx, cy, c); break;
    }
}


static void row_text(cui_ctx *ui, const kit_tool_row *w, float x, float ty, cui_color verb_c, cui_color arg_c) {
    cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT, (cui_vec2){ x, ty }, verb_c, w->verb, -1);
    if (w->verb[0]) x += cui_measure_text(ui, CUI_FONT_BODY, KIT_FONT, w->verb, -1).width + 6;
    if (w->arg[0]) cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT, (cui_vec2){ x, ty }, arg_c, w->arg, -1);
}

typedef struct { const kit_tool_row *w; float x, ty; } row_sweep;
static void draw_row_sweep(cui_ctx *ui, cui_color c, void *u) { const row_sweep *s = u; row_text(ui, s->w, s->x, s->ty, c, c); }

void kit_tool_row_paint(cui_ctx *ui, cui_rect r, void *user) {
    const kit_tool_row *w = user;
    const kit_palette *p = kit_pal();
    if (w->flash > 0) cui_draw_rect(ui, r, CUI_CORNERS(KIT_RADIUS_ROW), kit_c(kit_alpha(p->accent_fill, 0.22f * w->flash)));
    if (w->hovered) cui_draw_rect(ui, r, CUI_CORNERS(KIT_RADIUS_ROW), kit_c(p->hover));
    float cy = r.y + r.h / 2, x = r.x + 6, right = r.x + r.w - 8 - w->keep;
    if (w->meta[0]) {   /* the right end first: the text is clipped before it */
        float mw = cui_measure_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, w->meta, -1).width;
        cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, (cui_vec2){ right - mw, kit_text_top(ui, CUI_FONT_BODY, KIT_FONT_SMALL, r.y, r.h) }, kit_c(w->meta_warn ? p->warning : p->text_dim), w->meta, -1);
        right -= mw + 12;
    }
    if (w->chevron) kit_icon_chevron(ui, r.x + KIT_LEVEL_CHEVRON, cy, 6, w->angle, kit_c(p->text_dim));
    x += 14;
    cui_color ink = kit_c(w->mark == 3 ? p->error : w->mark == 5 ? p->warning : p->text_muted);   /* the icon says the state by its color */
    if (w->av.on) kit_paint_avatar(ui, &w->av, x + 6, cy, 14);
    else if (w->glyph) cui_draw_icon(ui, w->glyph, (cui_rect){ x - 1, cy - 7, 14, 14 }, 14, ink);
    else if (w->icon >= 0) kit_tool_icon(ui, w->icon, x + 6, cy, ink);
    else switch (w->mark) {
    case 2: kit_icon_check(ui, x + 6, cy, 10, kit_c(p->text_dim)); break;
    case 3: cui_draw_circle(ui, (cui_vec2){ x + 6, cy }, 3.5f, kit_c(p->error)); break;
    case 4: break;
    case 5: cui_draw_circle(ui, (cui_vec2){ x + 6, cy }, 3.5f, kit_c(p->warning)); break;
    default: cui_draw_circle(ui, (cui_vec2){ x + 6, cy }, 2.5f, kit_c(p->text_dim)); break;
    }
    if (w->glyph || w->icon >= 0 || w->mark != 4) x += 20;
    float ty = kit_text_top(ui, CUI_FONT_BODY, KIT_FONT, r.y, r.h);
    cui_rect clip = { x, r.y, right - x, r.h };
    cui_push_clip(ui, clip);
    if (!w->shimmer) row_text(ui, w, x, ty, kit_c(w->mark == 4 ? p->text_dim : p->text), kit_c(p->text_muted));
    else {   /* running: muted, a lighter band sweeping across it (kit_paint_sweep) */
        float vw = w->verb[0] ? cui_measure_text(ui, CUI_FONT_BODY, KIT_FONT, w->verb, -1).width + 6 : 0;
        float span = vw + cui_measure_text(ui, CUI_FONT_BODY, KIT_FONT, w->arg, -1).width;
        if (span > clip.w) span = clip.w;
        row_sweep rs = { w, x, ty };
        kit_paint_sweep(ui, r, x, span, KIT_FONT, w->now, draw_row_sweep, &rs);
    }
    cui_pop_clip(ui);
}
