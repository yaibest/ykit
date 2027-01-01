/* Dialogs (kit.h): their five sizes, a title and a close button, a body that scrolls, the answers at the bottom; a long
 * form in two columns; a form's parts; the window-level panel. All one surface: the popup's color, its line, a dialog's
 * shadow and corners. */
#include "ykit/kit.h"
#include "kit_internal.h"
#include "i18n/kit_tr_ids.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define DEPTH 8                  /* dialogs open in one another; deeper ones do without the body's scroll */
#define TITLE_SIZE 15.0f
#define TITLE_LINE 22.0f
#define HEAD_GUESS 80.0f         /* the title's part and the answers', before they have been laid out once */
#define FOOT_GUESS 64.0f
#define BODY_TOP 14.0f
#define BODY_BOTTOM 4.0f
#define TWO_COLUMNS 720.0f       /* a long form narrower than this is one column */

static const struct { float w, h; } SIZES[] = {   /* KIT_DIALOG_*; h < 0: as high as its content */
    [KIT_DIALOG_ASK] = { 420, -1 }, [KIT_DIALOG_FORM] = { 520, -1 }, [KIT_DIALOG_PICK] = { 680, 600 }, [KIT_DIALOG_LONG] = { 880, 600 }, [KIT_DIALOG_WIDE] = { 1040, 720 },
};

typedef struct {
    bool scroll, column, row;    /* what of the body is still open: its scroll with its column, or a long form's row */
    bool fixed, wide, footed;    /* a size of its own height; a long form in two columns; the answers were built */
    int parts;                   /* a long form's columns built so far */
} frame;
static frame F[DEPTH];
static int depth;
static cui_ctx *whose;           /* the window and its frame the depth is of: a block left by a return (kit_dialog) ends with them */
static uint64_t when;
static int answers;              /* inside the answers of a dialog or a confirm: its buttons are the dialogs' (kit__answers) */

bool kit__answers(void) { return answers > 0; }
void kit__answers_begin(void) { answers++; }
void kit__answers_end(void) { if (answers > 0) answers--; }

static frame *top(void) { return depth > 0 && depth <= DEPTH ? &F[depth - 1] : NULL; }

static cui_modal_opts panel(float w, float h) {
    const kit_palette *p = kit_pal();
    return (cui_modal_opts){ .width = w, .height = h, .margin = KIT_DIALOG_MARGIN, .radius = KIT_RADIUS_DIALOG, .bg = kit_c(p->popup_bg), .border_color = kit_c(p->popup_border),
                             .scrim = kit_c(p->scrim) };
}

static int shown_len(const char *title) {   /* "Name##id": what is shown of it (CUI's way) */
    const char *cut = strstr(title, "##");
    return cut ? (int)(cut - title) : (int)strlen(title);
}

void kit_dialog_head(cui_ctx *ui, const char *title, const char *description, bool *open) {
    char shown[256];
    kit__snprintf(shown, sizeof shown, "%.*s", shown_len(title), title);
    cui_row(ui, .id = "kit-dialog-head", .width = CUI_FILL, .align = CUI_ALIGN_START, .gap = 12, .pad_left = KIT_DIALOG_PAD, .pad_right = 14, .pad_top = 16) {
        cui_column(ui, .width = CUI_FILL, .gap = 3) {
            cui_text(ui, shown, .size = TITLE_SIZE, .font = CUI_FONT_MEDIUM, .color = kit_c(kit_pal()->text), .width = CUI_FILL, .line_height = TITLE_LINE / TITLE_SIZE, .break_anywhere = true);
            if (description && *description) kit_text(ui, description, .small = true, .tone = KIT_TONE_MUTED, .fill = true);
        }
        if (kit_icon_button(ui, CUI_ICON_X, kit_tr(&kit_tr_kit, KIT_TR_close)) && open) *open = false;
    }
}

static void body_scroll(cui_ctx *ui, const char *id, float height, float pad_top, float pad_bottom, float gap) {
    cui_scroll_begin(ui, &(cui_scroll_opts){ .id = id, .width = CUI_FILL, .height = height < 0 ? CUI_FILL : height > 0 ? CUI_PX(height) : (cui_size){ 0 }, .fade_edges = true });
    cui_column_begin(ui, &(cui_box){ .width = CUI_FILL, .gap = gap, .pad_left = KIT_DIALOG_PAD, .pad_right = KIT_DIALOG_PAD, .pad_top = pad_top, .pad_bottom = pad_bottom });
}
static void body_scroll_end(cui_ctx *ui) { cui_box_end(ui); cui_scroll_end(ui); }

static void rule(cui_ctx *ui) { cui_box(ui, .width = CUI_FILL, .height = CUI_PX(1), .bg = kit_c(kit_pal()->popup_rule)) {} }

/* the body of a dialog as high as its content: what it asks for, up to what the title, the answers and the margins leave
 * (as laid out last; the first frame fits it, hidden by the fade in). Nothing in it: no room for its padding either */
static float body_height(cui_ctx *ui) {
    float head = cui_get_rect(ui, cui_make_id(ui, "kit-dialog-head")).h, foot = cui_get_rect(ui, cui_make_id(ui, "kit-dialog-foot")).h;
    float room = cui_viewport_size(ui).y - 2 * KIT_DIALOG_MARGIN - (head > 0 ? head : HEAD_GUESS) - (foot > 0 ? foot : FOOT_GUESS) - 2;
    if (room < 80) room = 80;
    float h = cui_scroll_get(ui, "kit-dialog-body").content_h;
    if (h <= 0) return 0;
    if (h <= BODY_TOP + BODY_BOTTOM + 0.5f) return 0.01f;
    return h < room ? h : room;
}

bool kit_dialog_begin_ex(cui_ctx *ui, const char *title, bool *open, const kit_dialog_opts *o) {
    int size = o->size < 0 || o->size > KIT_DIALOG_WIDE ? KIT_DIALOG_ASK : o->size;
    float w = o->width > 0 ? o->width : SIZES[size].w, h = o->width > 0 ? -1 : SIZES[size].h;
    cui_modal_opts m = panel(w, h);
    if (!kit__over_shown(ui, cui_modal_begin(ui, title, open, &m))) return false;
    if (whose != ui || when != cui_frame_count(ui)) { whose = ui; when = cui_frame_count(ui); depth = answers = 0; }
    frame *f = depth < DEPTH ? &F[depth] : NULL;
    depth++;
    kit_dialog_head(ui, title, o->description, open);
    if (!f) return true;
    memset(f, 0, sizeof *f);
    f->fixed = h > 0;
    f->wide = size == KIT_DIALOG_LONG && f->fixed && fminf(w, cui_viewport_size(ui).x - 2 * KIT_DIALOG_MARGIN) >= TWO_COLUMNS;
    bool form = size == KIT_DIALOG_FORM || size == KIT_DIALOG_LONG;
    if (f->fixed) { cui_gap(ui, 14); rule(ui); }
    if (o->fill || f->wide) {
        cui_row_begin(ui, &(cui_box){ .width = CUI_FILL, .height = CUI_FILL, .align = CUI_ALIGN_STRETCH, .clip = true });
        f->row = true;
    } else {
        body_scroll(ui, "kit-dialog-body", f->fixed ? -1 : body_height(ui), f->fixed ? 18 : BODY_TOP, f->fixed ? 18 : BODY_BOTTOM, form ? 16 : 12);
        f->scroll = true;
    }
    return true;
}

static void body_end(cui_ctx *ui, frame *f) {
    if (f->scroll) body_scroll_end(ui);
    if (f->row) cui_box_end(ui);
    f->scroll = f->row = false;
}

void kit_dialog_end(cui_ctx *ui) {
    frame *f = top();
    if (f) {
        body_end(ui, f);
        if (!f->footed && !f->fixed) cui_gap(ui, 16);
    }
    if (depth > 0) depth--;
    cui_modal_end(ui);
}

void kit_dialog_footer_begin(cui_ctx *ui) {
    frame *f = top();
    if (f) {
        body_end(ui, f);
        f->footed = true;
        if (f->fixed) rule(ui);
    }
    bool line = f && f->fixed;
    cui_row_begin(ui, &(cui_box){ .id = "kit-dialog-foot", .width = CUI_FILL, .gap = 8, .justify = CUI_JUSTIFY_END, .align = CUI_ALIGN_CENTER, .pad_x = KIT_DIALOG_PAD,
                                  .pad_top = line ? 12 : 14, .pad_bottom = line ? 12 : 18 });
    kit__answers_begin();
}
void kit_dialog_footer_end(cui_ctx *ui) { kit__answers_end(); cui_box_end(ui); }

void kit_actions_begin(cui_ctx *ui, bool dialog) {
    if (dialog) { kit_dialog_footer_begin(ui); return; }
    cui_row_begin(ui, &(cui_box){ .width = CUI_FILL, .gap = 8, .justify = CUI_JUSTIFY_END, .align = CUI_ALIGN_CENTER, .pad_top = 8 });
    kit__answers_begin();
}
void kit_actions_end(cui_ctx *ui, bool dialog) { if (dialog) { kit_dialog_footer_end(ui); return; } kit__answers_end(); cui_box_end(ui); }

/* ---- a long form ---- */

void kit_dialog_main_begin(cui_ctx *ui) {
    frame *f = top();
    if (f && f->wide) body_scroll(ui, "kit-dialog-main", -1, 18, 18, 16);
    else cui_column_begin(ui, &(cui_box){ .width = CUI_FILL, .gap = 16 });
    if (f) f->parts++;
}
void kit_dialog_main_end(cui_ctx *ui) { frame *f = top(); if (f && f->wide) body_scroll_end(ui); else cui_box_end(ui); }

void kit_dialog_side_begin(cui_ctx *ui) {
    frame *f = top();
    if (f && f->wide) {
        cui_box(ui, .width = CUI_PX(1), .height = CUI_FILL, .bg = kit_c(kit_pal()->popup_rule)) {}
        cui_column_begin(ui, &(cui_box){ .width = CUI_PX(KIT_DIALOG_SIDE), .height = CUI_FILL, .bg = kit_c(kit_pal()->inset) });
        body_scroll(ui, "kit-dialog-side", -1, 18, 18, 16);
        return;
    }
    if (f && f->parts) rule(ui);
    cui_column_begin(ui, &(cui_box){ .width = CUI_FILL, .gap = 16 });
}
void kit_dialog_side_end(cui_ctx *ui) {
    frame *f = top();
    if (f && f->wide) { body_scroll_end(ui); cui_box_end(ui); } else cui_box_end(ui);
}

float kit_dialog_spare(cui_ctx *ui, const char *id, float least) {
    frame *f = top();
    if (!f || !f->wide) return least;
    float *h = cui_state(ui, cui_make_id(ui, id) ^ 0x53504152u, sizeof *h);
    cui_scroll_info s = cui_scroll_get(ui, "kit-dialog-main");
    if (*h < least) *h = least;
    float left = s.view_h - s.content_h;   /* (as laid out with *h: what is still free, or too much) */
    if (s.view_h > 0 && fabsf(left) >= 1) { *h = fmaxf(least, *h + left); cui_request_redraw(ui); }
    return *h;
}

/* ---- a form's parts ---- */

#define FORM_DEPTH 6
static const char *hints[FORM_DEPTH];
static int nform;

void kit_form_begin(cui_ctx *ui, const char *label, const char *hint) {
    cui_column_begin(ui, &(cui_box){ .width = CUI_FILL, .gap = 6 });
    if (label && *label) kit_text(ui, label, .small = true, .medium = true, .fill = true);
    if (nform < FORM_DEPTH) hints[nform] = hint;
    nform++;
}

void kit_form_end(cui_ctx *ui) {
    const char *hint = --nform < FORM_DEPTH && nform >= 0 ? hints[nform] : NULL;
    if (hint && *hint) kit_form_hint(ui, hint, KIT_TONE_MUTED);
    cui_box_end(ui);
}

void kit_form_hint(cui_ctx *ui, const char *text, int tone) { kit_text(ui, text, .small = true, .tone = tone, .fill = true); }

bool kit_form_switch(cui_ctx *ui, const char *id, const char *label, const char *hint, bool on) {
    bool hit = false;
    cui_row(ui, .width = CUI_FILL, .gap = 12, .align = CUI_ALIGN_START) {
        cui_column(ui, .width = CUI_FILL, .gap = 2) {
            kit_text(ui, label, .fill = true);
            if (hint && *hint) kit_form_hint(ui, hint, KIT_TONE_MUTED);
        }
        hit = kit__switch_end(ui, id, on);
    }
    return hit;
}

/* ---- the window-level panel ---- */

bool kit_modal_begin_ex(cui_ctx *ui, const char *id, bool *open, const kit_modal_opts *o) {
    int size = o->size < 0 || o->size > KIT_DIALOG_WIDE ? KIT_DIALOG_ASK : o->size;
    cui_modal_opts m = panel(o->width > 0 ? o->width : SIZES[size].w, o->height > 0 ? o->height : o->width > 0 ? 520 : SIZES[size].h);
    return kit__over_shown(ui, cui_modal_begin(ui, id, open, &m));
}

void kit_modal_end(cui_ctx *ui) { cui_modal_end(ui); }

/* ---- cards ---- */

void kit_card_box_begin(cui_ctx *ui, const kit_card_opts *o) {
    const kit_palette *p = kit_pal();
    cui_column_begin(ui, &(cui_box){ .id = o->id, .width = CUI_FILL, .max_width = o->max_width, .pad = o->rows ? KIT_CARD_PAD / 2 : KIT_CARD_PAD, .gap = o->gap > 0 ? o->gap : o->rows ? 2 : 8, .radius = KIT_RADIUS_POPUP, .border = 1,
                                     .bg = kit_c(o->floating ? p->popup_bg : p->group_bg), .border_color = kit_c(o->floating ? p->popup_border : p->border),
                                     .elevation = o->floating ? CUI_ELEVATION_FLOATING : CUI_ELEVATION_NONE, .opacity = o->opacity });
}
void kit_card_box_end(cui_ctx *ui) { cui_box_end(ui); }

void kit_well_begin(cui_ctx *ui, float gap) {
    const kit_palette *p = kit_pal();
    cui_column_begin(ui, &(cui_box){ .width = CUI_FILL, .pad_x = 10, .pad_y = 7, .gap = gap, .radius = KIT_RADIUS_FIELD, .bg = kit_c(p->inset), .border = 1, .border_color = kit_c(p->popup_rule) });
}
void kit_well_end(cui_ctx *ui) { cui_box_end(ui); }
