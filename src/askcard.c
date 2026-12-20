/* A request card (askcard.h): taken out of ycode's conversation (src/ui/views/chat.c's request card and its buttons,
 * question.c's form), drawn the same. */
#include "kit_internal.h"
#include "ykit/askcard.h"
#include <string.h>

void kit_ask_card_begin(cui_ctx *ui, double since) {
    const kit_palette *p = kit_pal();
    float in = since >= 0.18 ? 1 : (float)(since / 0.18);
    if (in < 1) cui_request_wakeup(ui, 1.0f / 60);
    cui_column_begin(ui, &(cui_box){ ._ = 0, .id = "ask-card", .width = CUI_FILL, .pad = 14, .gap = 10, .bg = kit_c(p->popup_bg), .border = 1,
                                          .border_color = kit_over(p->popup_bg, p->popup_border), .radius = 10,
                                          .elevation = CUI_ELEVATION_FLOATING, .opacity = in < 0.02f ? 0.02f : in });
}
void kit_ask_card_end(cui_ctx *ui) { cui_box_end(ui); }

void kit_ask_body_begin(cui_ctx *ui, float most, float gap) {
    float had = cui_scroll_get(ui, "ask-body").content_h;
    cui_scroll_begin(ui, &(cui_scroll_opts){ ._ = 0, .id = "ask-body", .width = CUI_FILL, .height = CUI_PX(had > 0 && had < most ? had : most), .gap = gap });
}
void kit_ask_body_end(cui_ctx *ui) { cui_scroll_end(ui); }

typedef struct { char label[64], keys[16]; bool primary, hovered; } key_button_paint;

static void paint_key_button(cui_ctx *ui, cui_rect r, void *user) {
    const key_button_paint *b = user;
    const kit_palette *p = kit_pal();
    cui_draw_rect(ui, r, CUI_CORNERS(KIT_RADIUS_ROW), kit_c(b->primary ? p->accent_fill : p->selected_inactive));
    if (b->hovered) cui_draw_rect(ui, r, CUI_CORNERS(KIT_RADIUS_ROW), kit_c(p->hover));
    float w = cui_measure_text(ui, CUI_FONT_BODY, KIT_FONT, b->label, -1).width, kw = 0;
    if (b->keys[0]) kw = cui_measure_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, b->keys, -1).width + 6;
    float x = r.x + (r.w - w - kw) / 2;
    cui_color c = kit_c(b->primary ? p->text_on_accent : p->text);
    cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT, (cui_vec2){ x, kit_text_top(ui, CUI_FONT_BODY, KIT_FONT, r.y, r.h) }, c, b->label, -1);
    if (kw > 0)   /* the key that answers the same, lighter */
        cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, (cui_vec2){ x + w + 6, kit_text_top(ui, CUI_FONT_BODY, KIT_FONT_SMALL, r.y, r.h) },
                      kit_c(b->primary ? kit_alpha(p->text_on_accent, 0.7f) : p->text_dim), b->keys, -1);
}

bool kit_key_button(cui_ctx *ui, const char *id, const char *label, const char *keys, bool primary) {
    key_button_paint b;
    memset(&b, 0, sizeof b);
    kit__snprintf(b.label, sizeof b.label, "%s", label);
    if (keys) kit__snprintf(b.keys, sizeof b.keys, "%s", keys);
    b.primary = primary;
    b.hovered = kit_hovering(ui, id);
    float w = cui_measure_text(ui, CUI_FONT_BODY, KIT_FONT, b.label, -1).width + 24;
    if (b.keys[0]) w += cui_measure_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, b.keys, -1).width + 6;
    bool clicked = kit_painted(ui, id, CUI_PX(w), CUI_PX(26), paint_key_button, &b, sizeof b).clicked;
    if (b.hovered) cui_set_cursor(ui, CUI_CURSOR_HAND);
    return clicked;
}

typedef struct { int n; bool chosen, multi, hovered; float k; } choice_paint;

static void paint_choice(cui_ctx *ui, cui_rect r, void *user) {
    const choice_paint *o = user;
    const kit_palette *p = kit_pal();
    kit_item_band(ui, r, o->chosen, true, o->hovered);
    /* its number, the key that chooses it */
    char num[4];
    kit__snprintf(num, sizeof num, "%d", o->n);
    cui_rect b = { r.x + 8, r.y + 8, 18, 18 };
    cui_draw_rect(ui, b, CUI_CORNERS(4), kit_c(o->chosen ? p->accent_fill : p->hover));
    float w = cui_measure_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, num, -1).width;
    cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, (cui_vec2){ b.x + (b.w - w) / 2, kit_text_top(ui, CUI_FONT_BODY, KIT_FONT_SMALL, b.y, b.h) },
                  kit_c(o->chosen ? p->text_on_accent : p->text_muted), num, -1);
    /* chosen: a tick at the right (a box around it when any may be chosen) */
    cui_rect m = { r.x + r.w - 26, r.y + 8, 18, 18 };
    if (o->multi) cui_draw_rect_border(ui, m, CUI_CORNERS(4), o->chosen ? kit_c(p->accent_fill) : (cui_color){ 0, 0, 0, 0 }, kit_c(o->chosen ? p->accent_fill : p->border), 1);
    if (o->chosen) cui_draw_icon(ui, CUI_ICON_CHECK, m, 13, kit_c(o->multi ? p->text_on_accent : p->accent));
}

bool kit_choice_row(cui_ctx *ui, int n, bool chosen, bool multi, const char *label, const char *desc) {
    choice_paint op = { n, chosen, multi, false, 1 };
    bool clicked = false;
    cui_push_id_int(ui, n - 1);
    op.hovered = kit_hovering(ui, "opt");
    cui_box(ui, .dir = CUI_STACK, .width = CUI_FILL) {
        if (kit_painted(ui, "opt", CUI_FILL, CUI_FILL, paint_choice, &op, sizeof op).clicked) clicked = true;
        cui_column(ui, .width = CUI_FILL, .pad_left = 36, .pad_right = 34, .pad_y = 7, .gap = 2) {
            kit_text(ui, label, .fill = true, .anywhere = true);
            if (desc && *desc) kit_text(ui, desc, .small = true, .tone = KIT_TONE_MUTED, .fill = true, .anywhere = true);
        }
    }
    if (op.hovered) cui_set_cursor(ui, CUI_CURSOR_HAND);
    cui_pop_id(ui);
    return clicked;
}
