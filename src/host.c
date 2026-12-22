/* What the application gives the kit (kit_host), and the helpers the kit's parts share: the text's place in a row
 * (Winc's, by the fonts' optical centers the application measures), a painted part and its hover, a snprintf that
 * cuts at a character. */
#include "kit_internal.h"
#include "i18n/kit_tr_ids.h"   /* (YKit's own words: ykit/i18n.h) */

#include <math.h>
#include <stdio.h>

static kit_host H;
static float optical[2];   /* (x-height + cap height) / 4, per em: the interface font, the code font; 0 not told */

void kit_set_host(const kit_host *h) { if (h) H = *h; }
const kit_host *kit_host_get(void) { return &H; }
void kit_set_font_optical(float body, float mono) { optical[0] = body; optical[1] = mono; }

bool kit__has_brand(const char *name) { return name && H.has_brand && H.has_brand(name); }
bool kit__brand(cui_ctx *ui, const char *name, float x, float y, float size, cui_color c) {
    return name && H.brand && H.brand(ui, name, x, y, size, c);
}
/* the program's words when it gave them, else YKit's own (src/i18n/locales/<language>/kit.ftl) */
const char *kit__reset(void) { const char *w = H.reset ? H.reset() : NULL; return w ? w : kit_tr(&kit_tr_kit, KIT_TR_reset); }
void kit__count(char *out, size_t cap, int kind, int n) {
    if (cap) out[0] = 0;
    if (H.count) H.count(out, cap, kind, n);
    if (!cap || out[0]) return;   /* (the host's, unless it left this kind to YKit: nothing written) */
    int id = kind == 0 ? KIT_TR_count_waiting : kind == 1 ? KIT_TR_count_review : KIT_TR_count_running;
    kit_tr_fmt(out, cap, &kit_tr_kit, id, 1, (kit_targ[]){ KIT_TN("n", n) });
}
void kit__elapsed(char *out, size_t cap, long m, long s) {
    if (H.elapsed) H.elapsed(out, cap, m, s);
    else kit_tr_fmt(out, cap, &kit_tr_kit, KIT_TR_elapsed, 2, (kit_targ[]){ KIT_TN("m", m), KIT_TN("s", s) });
}
const char *kit__keys(int id) { return H.keys && id ? H.keys(id) : NULL; }
const char *kit__tip(const char *text, int keys) { return H.tip ? H.tip(text, keys) : text; }

/* (bytes of an unfinished character at the end: cut back to the character before) */
static size_t utf8_trim(const char *s, size_t len) {
    size_t i = len;
    int k = 0;
    while (i && k < 3 && ((unsigned char)s[i - 1] & 0xC0) == 0x80) { i--; k++; }
    if (!i) return len;
    unsigned char lead = (unsigned char)s[i - 1];
    int need = lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : lead >= 0xC0 ? 2 : 1;
    return lead >= 0xC0 && need > k + 1 ? i - 1 : len;
}

int kit__snprintf(char *buf, size_t cap, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int r = vsnprintf(buf, cap, fmt, ap);
    va_end(ap);
    if (!cap || r < 0) return r;
    size_t len = (size_t)r < cap ? (size_t)r : cap - 1, t = utf8_trim(buf, len);
    if (t == len) return r;
    buf[t] = 0;
    return (size_t)r < cap ? (int)t : r;
}

/* Where text goes in a row, as Winc places it (crates/winc-app/src/view.rs,
 * ui_baseline and optical_center, Apache-2.0): the baseline at the row's middle
 * plus the font's optical center, (x-height + cap height) / 4, rounded; so
 * lowercase letters sit level with icons and buttons. Returns the y to draw at. */
float kit_text_top(cui_ctx *ui, cui_font font, float size, float row_y, float row_h) {
    float k = optical[font == CUI_FONT_MONO];
    if (k <= 0) k = 0.3127f;   /* SF Pro's */
    float baseline = floorf(row_y + row_h / 2 + k * size + 0.5f);
    cui_text_metrics m = cui_measure_text(ui, font, size, "x", 1);
    return baseline - m.ascent;
}

/* an icon's center in a row, level with the row's text (Winc's icon_center_y): to half pixels */
float kit_icon_center_y(cui_ctx *ui, float size, float row_y, float row_h) {
    float k = optical[0] > 0 ? optical[0] : 0.3127f;
    float baseline = floorf(row_y + row_h / 2 + k * size + 0.5f);
    (void)ui;
    return floorf((baseline - k * size) * 2 + 0.5f) / 2;
}


bool kit_hovering(cui_ctx *ui, const char *id) {
    cui_id hot = cui_hovered_id(ui);
    return hot && hot == cui_make_id(ui, id);
}

cui_canvas_result kit_painted(cui_ctx *ui, const char *id, cui_size w, cui_size h, cui_paint_fn paint, const void *data, size_t size) {
    return cui_canvas(ui, id, w, h, paint, data, size);
}

