/* stack.h: a column's sections, their two headers and three heights (batch 14 L3). The FOLD header is the one
 * A's sidebar had for its threads and Bots panels (sidebar.c), the TITLE one C's sidebar's (threadpage.c). */
#include "kit_internal.h"
#include "ykit/stack.h"
#include <string.h>

#define GAP 2.0f                                    /* above and below the FOLD header's row */
#define HEAD (1.0f + GAP + KIT_TREE_ROW + GAP)       /* the FOLD header: the line, the row */
#define DEPTH 8                                     /* sections open at once (one column's: one) */
#define GRIPS 12                                    /* dragged edges remembered; past it a new one is not dragged */

typedef struct { bool hovered, lit, folds; float turn; int waiting, running, review; const char *name; } head_paint;

static void paint_head(cui_ctx *ui, cui_rect r, void *user) {
    const head_paint *h = user;
    const kit_palette *p = kit_pal();
    cui_draw_rect(ui, (cui_rect){ r.x, r.y, r.w, 1 }, CUI_CORNERS(0), kit_c(h->lit ? p->accent : p->separator));
    cui_rect band = { r.x + 8, r.y + 1 + GAP, r.w - 16, KIT_TREE_ROW };
    if (h->hovered) cui_draw_rect(ui, (cui_rect){ band.x, band.y + 1, band.w, band.h - 2 }, CUI_CORNERS(KIT_RADIUS_ROW), kit_c(p->hover));
    float cy = band.y + band.h / 2, ty = kit_text_top(ui, CUI_FONT_BODY, KIT_FONT_SMALL, band.y, band.h);
    float x = band.x + 8;
    if (h->folds) { kit_icon_chevron(ui, band.x + 10, cy, 6, h->turn * 1.57079633f, kit_c(p->text_dim)); x = band.x + 20; }
    cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, (cui_vec2){ x, ty }, kit_c(p->text_muted), h->name, -1);
    x += cui_measure_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, h->name, -1).width + 10;
    char n[48];
    if (h->waiting) {   /* a dot and the count in the warning color */
        cui_draw_circle(ui, (cui_vec2){ x + 3, cy }, 3, kit_c(p->warning));
        kit__count(n, sizeof n, 0, h->waiting);
        cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, (cui_vec2){ x + 10, ty }, kit_c(p->warning), n, -1);
        x += 10 + cui_measure_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, n, -1).width + 8;
    }
    bool any = h->waiting;
    if (h->review) {   /* then the turns waiting for review, in the added color */
        kit__count(n, sizeof n, 1, h->review);
        if (any) { cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, (cui_vec2){ x - 4, ty }, kit_c(p->text_dim), "\xc2\xb7", -1); x += 6; }
        cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, (cui_vec2){ x, ty }, kit_c(p->git[KIT_GIT_ADDED]), n, -1);
        x += cui_measure_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, n, -1).width + 8;
        any = true;
    }
    if (h->running) {
        kit__count(n, sizeof n, 2, h->running);
        if (any) { cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, (cui_vec2){ x - 4, ty }, kit_c(p->text_dim), "\xc2\xb7", -1); x += 6; }
        cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, (cui_vec2){ x, ty }, kit_c(p->text_dim), n, -1);
    }
}

static struct { char id[32]; bool held, moved; float y0, h0; double pressed; } grips[GRIPS];
typedef struct { bool fold, foot; kit_grip grip; } open_section;   /* foot: grip is under the body */
static open_section stack[DEPTH];

#define FOOT 5.0f          /* the foot's grip: its line in the middle */
#define FOOT_PLAIN 4.0f    /* ...with none of its own */
#define TWICE 0.4          /* s between two presses that make a double click */

typedef struct { bool lit, line; } foot_paint;

static void paint_foot(cui_ctx *ui, cui_rect r, void *user) {
    const foot_paint *f = user;
    const kit_palette *p = kit_pal();
    if (!f->line && !f->lit) return;
    cui_draw_rect(ui, (cui_rect){ r.x, f->line ? r.y + (r.h - 1) / 2 : r.y + r.h - 1, r.w, 1 }, CUI_CORNERS(0), kit_c(f->lit ? p->accent : p->separator));
}
static int depth;

static int grip(const char *id) {
    for (int i = 0; i < GRIPS; i++) if (grips[i].id[0] && !strcmp(grips[i].id, id)) return i;
    for (int i = 0; i < GRIPS; i++) if (!grips[i].id[0]) { kit__snprintf(grips[i].id, sizeof grips[i].id, "%s", id); return i; }
    return -1;
}

bool kit_grip_lit(cui_ctx *ui, const kit_grip *g) {
    int i = grip(g->id);
    return i >= 0 && (grips[i].held || kit_hovering(ui, g->id));
}

float kit_grip_height(cui_ctx *ui, const kit_grip *g) {
    int i = grip(g->id);
    if (i < 0 || !grips[i].held) return g->h;
    if (!cui_mouse_down(ui, CUI_MOUSE_LEFT)) { grips[i].held = false; return g->h; }
    float by = cui_mouse_pos(ui).y - grips[i].y0;
    if (!grips[i].moved && by > -1 && by < 1) return g->h;   /* (a click sets nothing) */
    grips[i].moved = true;
    float h = grips[i].h0 + (g->up ? -by : by);
    if (h > g->most) h = g->most;
    if (h < g->min) h = g->min;
    if (g->drag) *g->drag = h;
    return h;
}

void kit_grip_strip(cui_ctx *ui, const kit_grip *g) {
    int i = grip(g->id);
    if (i < 0) return;
    foot_paint fp = { kit_grip_lit(ui, g), g->look == KIT_GRIP_LINE };
    cui_canvas_result r = kit_painted(ui, g->id, CUI_FILL, CUI_PX(g->size > 0 ? g->size : 4), g->look == KIT_GRIP_NONE ? NULL : paint_foot, &fp, sizeof fp);
    if (r.pressed && !grips[i].held) {
        double now = cui_time(ui);
        float y = cui_mouse_pos(ui).y;
        if (grips[i].pressed > 0 && now - grips[i].pressed < TWICE && !grips[i].moved) {
            grips[i].pressed = 0;
            if (g->drag) *g->drag = 0;
            cui_request_wakeup(ui, 0);
        } else { grips[i].held = true; grips[i].moved = false; grips[i].y0 = y; grips[i].h0 = g->h; grips[i].pressed = now; }
    }
    if (fp.lit) cui_set_cursor(ui, CUI_CURSOR_RESIZE_NS);
}

#define SHOWN 8   /* sections that may be absent, their last full height remembered; past it, a guess */
static struct { const char *id; float h; } shown[SHOWN];

static float *shown_h(const char *id) {
    for (int i = 0; i < SHOWN; i++) {
        if (shown[i].id && !strcmp(shown[i].id, id)) return &shown[i].h;
        if (!shown[i].id) { shown[i].id = id; shown[i].h = 0; return &shown[i].h; }
    }
    static float spare;
    return &spare;
}

bool kit_stack_section_shown_begin(cui_ctx *ui, const kit_stack_section *s) {
    if (!s->shown_id) { if (s->hidden) return false; cui_column_begin(ui, &(cui_box){ .width = CUI_FILL }); return true; }
    float *h = shown_h(s->shown_id);
    cui_rect r = cui_get_rect(ui, cui_make_id(ui, s->shown_id));
    if (r.h > 0) *h = r.h;   /* (its full height as last laid out) */
    float p = kit_fold_progress(ui, s->shown_id, !s->hidden);
    if (!kit_fold_begin(ui, p, !s->hidden, *h > 0 ? *h : HEAD + 80)) return false;
    cui_column_begin(ui, &(cui_box){ .id = s->shown_id, .width = CUI_FILL });
    return true;
}

void kit_stack_section_shown_end(cui_ctx *ui, const kit_stack_section *s) {
    if (s->gap_after > 0) cui_gap(ui, s->gap_after);
    cui_box_end(ui);
    if (s->shown_id) kit_fold_end(ui);
}

bool kit_stack_section_begin(cui_ctx *ui, const kit_stack_section *s) {
    if (s->look == KIT_SEC_TITLE) {
        cui_row(ui, .width = CUI_FILL, .height = CUI_PX(KIT_SIDEBAR_HEADER), .align = CUI_ALIGN_CENTER, .pad_left = 18, .pad_right = 8, .gap = KIT_BUTTON_GAP) {
            kit_text(ui, s->title, .medium = true, .fill = true, .nowrap = true);
            if (s->tools) s->tools(ui, s->user);
        }
        bool foot = s->height == KIT_SEC_DRAG && s->grip_id && s->h > 0;
        kit_grip gr = { s->grip_id, s->grip_plain ? KIT_GRIP_PLAIN : KIT_GRIP_LINE, false, s->h, s->min, s->most, s->drag, s->grip_plain ? FOOT_PLAIN : FOOT };
        if (foot) gr.h = kit_grip_height(ui, &gr);
        if (depth < DEPTH) stack[depth] = (open_section){ .foot = foot, .grip = gr };
        depth++;
        if (s->height == KIT_SEC_FILL) cui_column_begin(ui, &(cui_box){ .width = CUI_FILL, .height = CUI_FILL });
        else if (s->h > 0) cui_box_begin(ui, &(cui_box){ .width = CUI_FILL, .height = CUI_PX(gr.h) });
        else cui_box_begin(ui, &(cui_box){ .width = CUI_FILL });   /* as high as its content */
        return true;
    }
    bool folds = s->open || s->closed;
    bool open = s->open ? *s->open : s->closed ? !*s->closed : true;
    float fold = folds ? kit_fold_progress(ui, s->fold_id, open) : 1;
    bool drags = s->height == KIT_SEC_DRAG && s->grip_id, foot = drags && s->grip_foot, top = drags && !foot;
    kit_grip gr = { s->grip_id, top ? KIT_GRIP_NONE : s->grip_plain ? KIT_GRIP_PLAIN : KIT_GRIP_LINE, top, s->h, s->min, s->most, s->drag,
                    top ? 4 : s->grip_plain ? FOOT_PLAIN : FOOT };
    float h = drags ? gr.h = kit_grip_height(ui, &gr) : s->h;
    head_paint hp;
    memset(&hp, 0, sizeof hp);
    hp.name = s->title;
    hp.folds = folds;
    hp.hovered = folds && kit_hovering(ui, s->head_id);
    hp.lit = top && kit_grip_lit(ui, &gr);
    hp.turn = fold;
    hp.waiting = s->waiting; hp.review = s->review; hp.running = s->running;
    cui_box(ui, .dir = CUI_STACK, .width = CUI_FILL, .height = CUI_PX(HEAD)) {
        if (kit_painted(ui, s->head_id, CUI_FILL, CUI_PX(HEAD), paint_head, &hp, sizeof hp).clicked && folds) {
            if (s->open) *s->open = !open;
            else if (s->closed) *s->closed = open;
        }
        cui_row(ui, .width = CUI_FILL, .height = CUI_FILL, .justify = CUI_JUSTIFY_END, .align = CUI_ALIGN_CENTER, .pad_right = 10, .pad_top = 1) {
            if (s->tools) s->tools(ui, s->user);
        }
        if (top && open && fold >= 0.998f) kit_grip_strip(ui, &gr);   /* the top edge: dragged, the body's height */
    }
    if (!kit_fold_begin(ui, fold, open, h + (foot ? gr.size : 0))) return false;
    if (depth < DEPTH) stack[depth] = (open_section){ .fold = true, .foot = foot, .grip = gr };
    depth++;
    cui_box_begin(ui, &(cui_box){ .width = CUI_FILL, .height = CUI_PX(h) });
    return true;
}

void kit_stack_section_end(cui_ctx *ui) {
    if (depth <= 0) return;
    depth--;
    open_section *o = depth < DEPTH ? &stack[depth] : NULL;
    cui_box_end(ui);
    if (o && o->foot) kit_grip_strip(ui, &o->grip);   /* the edge under the body, dragged down for more: folds with it */
    if (o && o->fold) kit_fold_end(ui);
}
