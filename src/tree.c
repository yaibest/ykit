/* A tree's row (tree.h): taken out of ycode's file tree (src/ui/views/files.c, its paint_tree_row), drawn the same. */
#include "kit_internal.h"
#include "ykit/tree.h"
#include <math.h>

float kit_tree_icon_x(cui_rect row, int depth) { return row.x + 14 + (float)depth * KIT_TREE_INDENT + 14; }
float kit_tree_label_x(cui_rect row, int depth) { return row.x + 48 + (float)depth * KIT_TREE_INDENT; }

void kit_tree_guides(cui_ctx *ui, cui_rect row, int depth) {
    const kit_palette *p = kit_pal();
    float indent = row.x + 14;
    for (int level = 0; level < depth; level++)
        cui_draw_rect(ui, (cui_rect){ roundf(indent + (float)level * KIT_TREE_INDENT + 4), row.y, 1, row.h }, CUI_CORNERS(0), kit_c(p->indent_guide));
}

void kit_tree_row_paint(cui_ctx *ui, cui_rect row, const kit_tree_row *r) {
    const kit_palette *p = kit_pal();
    kit_row_band(ui, row, r->selected, r->focused, r->hovered);
    float indent = row.x + 14, cy = row.y + row.h / 2;
    kit_tree_guides(ui, row, r->depth);
    float x = indent + (float)r->depth * KIT_TREE_INDENT;
    if (r->expandable) kit_icon_chevron(ui, x + 4, cy, 6, r->turn * 1.57079633f, kit_c(p->text_dim));
    x += 14;
    if (r->icon) r->icon(ui, x, cy, r->u);
    float lx = kit_tree_label_x(row, r->depth), text_right = row.x + row.w - 12;
    if (r->mark) {
        char letter[2] = { r->mark, 0 };
        float mw = r->mark_dot ? 6 : cui_measure_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, letter, -1).width, mx = row.x + row.w - 16 - mw;
        cui_color gc = kit_c(r->mark_color);
        if (r->mark_dot) cui_draw_rect(ui, (cui_rect){ mx, cy - 3, 6, 6 }, CUI_CORNERS(3), gc);
        else cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, (cui_vec2){ mx, kit_text_top(ui, CUI_FONT_BODY, KIT_FONT_SMALL, row.y, row.h) }, gc, letter, -1);
        text_right = mx - 6;
    }
    cui_push_clip(ui, (cui_rect){ lx, row.y, text_right - lx > 0 ? text_right - lx : 0, row.h });
    const char *label = r->label ? r->label : "";
    cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT, (cui_vec2){ lx, kit_text_top(ui, CUI_FONT_BODY, KIT_FONT, row.y, row.h) }, kit_c(r->label_color), label, -1);
    if (r->after_label) r->after_label(ui, lx + cui_measure_text(ui, CUI_FONT_BODY, KIT_FONT, label, -1).width, cy, r->u);
    cui_pop_clip(ui);
}
