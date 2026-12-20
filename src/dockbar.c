/* The bottom Dock's handle and slots (dockbar.h): taken out of ycode's Dock (src/ui/views/dock.c, its paint_handle,
 * nearest_slot and slot_x_at), drawn the same. */
#include "kit_internal.h"
#include "ykit/dockbar.h"
#include <math.h>

void kit_dock_handle_paint(cui_ctx *ui, const kit_dock_handle *h) {
    const kit_palette *p = kit_pal();
    if (h->notch) {   /* a pill of the box's own colors, sitting on its top edge */
        cui_color fill = kit_c(p->group_bg), edge = kit_over(p->group_bg, p->border);
        fill.a = (uint8_t)(fill.a * h->fade);
        edge.a = (uint8_t)(edge.a * h->fade);
        cui_draw_rect_border(ui, h->r, CUI_CORNERS(h->r.h / 2), fill, edge, 1);
    }
    cui_color bg = kit_c(p->hover);
    bg.a = (uint8_t)(bg.a * h->fade * (h->lit ? 1 : 0));
    if (h->lit) cui_draw_rect(ui, h->r, CUI_CORNERS(h->r.h / 2), bg);
    if (h->ping > 0 && h->ping < 1) {   /* the ring going out, in the warning color */
        cui_color c = kit_c(p->warning);
        c.a = (uint8_t)(c.a * 0.7f * (1 - h->ping) * h->fade);
        float e = 10 * h->ping;
        cui_draw_rect_border(ui, (cui_rect){ h->r.x - e, h->r.y - e, h->r.w + 2 * e, h->r.h + 2 * e }, CUI_CORNERS(h->r.h / 2 + e), (cui_color){ 0 }, c, 1.5f);
    }
    float x = h->r.x + 10, cy = h->r.y + h->r.h / 2;
    int n = h->n < KIT_HANDLE_DOTS ? h->n : KIT_HANDLE_DOTS;
    for (int i = 0; i < n; i++) {
        cui_vec2 at = { x + KIT_HANDLE_STEP / 2 - 1, cy };
        cui_color c = kit_c(h->dot[i]);
        float k = h->run[i] ? 0.35f + 0.65f * h->breath : 1;   /* running: breathing, a little larger as it is brighter */
        c.a = (uint8_t)(c.a * h->fade * h->dot_alpha[i] * k);
        float rr = h->run[i] ? KIT_HANDLE_DOT_R * (0.86f + 0.22f * h->breath) : KIT_HANDLE_DOT_R;
        if (h->run[i] && h->breath > 0.5f) {   /* the glow round it at the top of a breath */
            cui_color g = c;
            g.a = (uint8_t)(g.a * 0.35f * (h->breath - 0.5f) * 2);
            cui_draw_circle(ui, at, rr + 2.5f, g);
        }
        cui_draw_circle(ui, at, rr, c);
        x += KIT_HANDLE_STEP;
    }
    if (h->more) {
        char t[16];
        kit__snprintf(t, sizeof t, "+%d", h->more);
        cui_color c = kit_c(h->more_color);
        c.a = (uint8_t)(c.a * h->fade);
        cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, (cui_vec2){ x + 2, kit_text_top(ui, CUI_FONT_BODY, KIT_FONT_SMALL, h->r.y, h->r.h) }, c, t, -1);
    }
}

int kit_slot_nearest(const float *xs, int k, float x) {
    int best = -1;
    float bd = 0;
    for (int i = 0; i < k; i++) {
        float d = fabsf(x - xs[i]);
        if (best < 0 || d < bd) { best = i; bd = d; }
    }
    return best;
}

float kit_slot_x_at(const float *xs, int k, float at) {
    if (k <= 0) return 0;
    if (k == 1) return xs[0];
    int i = (int)floorf(at);
    if (i < 0) i = 0;
    if (i > k - 2) i = k - 2;
    return xs[i] + (at - (float)i) * (xs[i + 1] - xs[i]);
}
