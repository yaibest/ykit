/* A picture before and after (kit.h: kit_image_compare): two views beside each other, or a divider dragged over them. */
#include "ykit/kit.h"
#include "kit_internal.h"
#include "ykit/i18n.h"
#include "i18n/kit_tr_ids.h"
#include <string.h>

#define NARROW 520.0f      /* a box narrower than this has them one over the other */
#define LEAST 200.0f       /* the divider's picture: a small one is drawn at least this long */

static bool there(const kit_compare_side *s) { return s && s->tex && s->w > 0 && s->h > 0; }

static void caption(cui_ctx *ui, const kit_compare_side *s) {
    cui_row(ui, .width = CUI_FILL, .height = CUI_PX(20), .gap = 8, .align = CUI_ALIGN_CENTER) {
        if (s->label) kit_text(ui, s->label, .small = true, .tone = KIT_TONE_MUTED, .nowrap = true);
        if (there(s)) {
            char size[48];
            kit__snprintf(size, sizeof size, "%d \xc3\x97 %d", s->w, s->h);
            kit_text(ui, size, .small = true, .tone = KIT_TONE_DIM, .nowrap = true);
        }
    }
}

static void side(cui_ctx *ui, const char *id, const kit_compare_side *s, cui_image_view *view) {
    cui_column(ui, .width = CUI_FILL, .height = CUI_FILL, .gap = 6, .align = CUI_ALIGN_STRETCH) {
        caption(ui, s);
        if (there(s)) kit_image_view(ui, id, s->tex, s->w, s->h, view);
        else
            cui_column(ui, .width = CUI_FILL, .height = CUI_FILL, .pad = 16, .radius = 6, .border = 1, .border_color = kit_c(kit_pal()->separator), .align = CUI_ALIGN_CENTER, .justify = CUI_JUSTIFY_CENTER)
                if (s->none) kit_text(ui, s->none, .small = true, .tone = KIT_TONE_DIM, .center = true);
    }
}

/* the divider: both at the same place, as large as the box has room for, never larger than they are (a small one: LEAST) */
static void divider(cui_ctx *ui, const kit_compare_side *a, const kit_compare_side *b, float *pos) {
    const cui_rect box = cui_get_rect(ui, cui_make_id(ui, "over"));   /* (last frame's: the first frame it is not drawn) */
    cui_column(ui, .id = "over", .width = CUI_FILL, .height = CUI_FILL, .align = CUI_ALIGN_CENTER, .justify = CUI_JUSTIFY_CENTER) {
        if (box.w > 0 && box.h > 0) {
            const float w = (float)a->w, h = (float)a->h, most = w > h ? w : h;
            float k = most < LEAST ? LEAST / most : 1;
            if (w * k > box.w) k = box.w / w;
            if (h * k > box.h) k = box.h / h;
            cui_image_compare(ui, "divider", a->tex, b->tex, pos, .width = CUI_PX(w * k), .height = h * k, .aspect = w / h,
                              .before_label = a->label ? a->label : "", .after_label = b->label ? b->label : "");
        } else cui_request_wakeup(ui, 0);
    }
}

void kit_image_compare(cui_ctx *ui, const char *id, const kit_compare_side *before, const kit_compare_side *after, kit_compare *c) {
    cui_push_id(ui, id);
    if (!c->placed) { c->placed = true; c->pos = 0.5f; }
    const bool both = there(before) && there(after), same = both && before->w == after->w && before->h == after->h;
    const bool over = same && c->mode == KIT_COMPARE_DIVIDER;
    const bool narrow = cui_get_rect(ui, cui_make_id(ui, "box")).w < NARROW;
    float seen = 1;   /* the other way picked: what is under the segments fades in */
    for (int i = 0; i < 2; i++) {
        const float k = kit_ease_progress(ui, i ? "way-1" : "way-0", over == (i == 1));
        if (over == (i == 1)) seen = k;
    }
    cui_column(ui, .id = "box", .width = CUI_FILL, .height = CUI_FILL, .gap = 10, .align = CUI_ALIGN_STRETCH) {
        if (same) {
            const char *ways[2] = { kit_tr(&kit_tr_kit, KIT_TR_compare_beside), kit_tr(&kit_tr_kit, KIT_TR_compare_divider) };
            cui_row(ui, .width = CUI_FILL, .justify = CUI_JUSTIFY_CENTER) kit_segmented(ui, "way", ways, 2, &c->mode);
        }
        cui_box(ui, .width = CUI_FILL, .height = CUI_FILL, .opacity = 0.35f + 0.65f * seen) {
            if (over) divider(ui, before, after, &c->pos);
            else if (before && after)
                cui_box(ui, .dir = narrow ? CUI_COLUMN : CUI_ROW, .width = CUI_FILL, .height = CUI_FILL, .gap = 14, .align = CUI_ALIGN_STRETCH) {
                    side(ui, "before", before, &c->view[0]);
                    side(ui, "after", after, &c->view[same ? 0 : 1]);   /* (of one size: zoomed and moved together) */
                }
            else if (before || after) side(ui, "one", before ? before : after, &c->view[before ? 0 : 1]);
        }
    }
    cui_pop_id(ui);
}
