/* A tab (tabs.h): taken out of ycode's tab strip (src/ui/views/tabs.c, its paint_tab and paint_lift), drawn the same. */
#include "kit_internal.h"
#include "ykit/tabs.h"

cui_rect kit_tab_close_rect(cui_rect r, float trail) { return (cui_rect){ r.x + r.w - trail - 6 - 16, r.y + (r.h - 16) / 2, 16, 16 }; }

float kit_tab_width(cui_ctx *ui, const char *name) {
    float w = (float)(int)(cui_measure_text(ui, CUI_FONT_BODY, KIT_FONT, name, -1).width + KIT_TAB_CHROME + 0.999f);
    return (w < KIT_TAB_MIN ? KIT_TAB_MIN : w) + KIT_TAB_GAP;
}

void kit_tab_paint(cui_ctx *ui, cui_rect r, const kit_tab *t) {
    const kit_palette *p = kit_pal();
    r.w -= t->trail;
    r.x += t->dx;
    if (t->lifted) { cui_draw_rect(ui, r, CUI_CORNERS(KIT_RADIUS_TAB), kit_c(p->hover)); return; }
    if (t->active) cui_draw_rect(ui, r, CUI_CORNERS(KIT_RADIUS_TAB), kit_c(p->tab_fill));
    else if (t->hovered) cui_draw_rect(ui, r, CUI_CORNERS(KIT_RADIUS_TAB), kit_c(p->hover));
    if (t->divider) cui_draw_rect(ui, (cui_rect){ r.x + r.w + KIT_TAB_GAP / 2 - 0.5f, r.y + (r.h - KIT_TAB_DIVIDER) / 2, 1, KIT_TAB_DIVIDER },
                                  CUI_CORNERS(0), kit_c(p->tab_divider));
    float cy = r.y + r.h / 2, ix = r.x + 10;
    if (t->icon) t->icon(ui, ix, cy, t->active, t->u);
    float tx = ix + 12 + 7, right = r.x + r.w - 6 - 16 - 6;
    cui_push_clip(ui, (cui_rect){ tx, r.y, right - tx, r.h });
    cui_vec2 at = { tx, kit_text_top(ui, CUI_FONT_BODY, KIT_FONT, r.y, r.h) };
    /* a preview tab (replaced by the next one): its name a step lighter, not slanted */
    kit_color name_c = t->preview ? (t->active ? p->text_muted : p->text_dim) : t->active ? p->text : p->text_muted;
    const char *name = t->name ? t->name : "";
    cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT, at, kit_c(name_c), name, -1);
    if (t->folder && t->folder[0]) {
        float fx = tx + cui_measure_text(ui, CUI_FONT_BODY, KIT_FONT, name, -1).width + 6;
        cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, (cui_vec2){ fx, kit_text_top(ui, CUI_FONT_BODY, KIT_FONT_SMALL, r.y, r.h) }, kit_c(p->text_dim),
                      t->folder, -1);
    }
    cui_pop_clip(ui);
    cui_rect close = { r.x + r.w - 6 - 16, r.y + (r.h - 16) / 2, 16, 16 };
    if (t->modified && !t->hovered) {   /* unsaved edits: a dot where the close button goes */
        cui_draw_circle(ui, (cui_vec2){ close.x + 8, close.y + 8 }, 3, kit_c(p->modified_dot));
    } else if (t->busy && !t->hovered) {   /* something running: the arc of a spinner there */
        kit_icon_refresh(ui, close.x + 8, close.y + 8, (float)cui_time(ui) * 1.25f, kit_c(p->accent));
        cui_request_wakeup(ui, 1.0f / 30);
    } else if (t->hovered || t->active) {
        if (t->close_hovered) cui_draw_rect(ui, close, CUI_CORNERS(8), kit_c(p->hover));
        kit_icon_close(ui, close.x + 8, close.y + 8, 6.5f, kit_c(t->close_hovered ? p->text_muted : p->text_dim));
    }
}

void kit_tab_lift_paint(cui_ctx *ui, cui_rect r, const kit_tab *t, bool nowhere) {
    const kit_palette *p = kit_pal();
    cui_draw_shadow(ui, r, CUI_CORNERS(KIT_RADIUS_TAB), 12, 0, (cui_vec2){ 0, 3 }, kit_c(p->shadow));
    cui_draw_rect_border(ui, r, CUI_CORNERS(KIT_RADIUS_TAB), kit_c(p->popup_bg), kit_c(p->popup_border), 1);
    kit_tab_paint(ui, r, t);
    if (nowhere) cui_draw_rect(ui, r, CUI_CORNERS(KIT_RADIUS_TAB), kit_c(kit_alpha(p->popup_bg, 0.45f)));
}
