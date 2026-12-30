/* Themes: the derivation of a palette from a theme's tokens, the built-in
 * themes and theme files. See theme.h.
 *
 * Translated from Winc (https://github.com/DEEIX-AI/Winc),
 * crates/winc-app/src/theme.rs (Palette::build, shade, the badge colors) and
 * crates/winc-app/src/theme/winc.rs (the two default themes), Apache-2.0.
 * Modified: C structs, a registry and a JSON theme format of our own. */
#include "ykit/theme.h"
#include "i18n/kit_tr_ids.h"   /* (the built-in themes' names: kit_theme_label) */
#include <math.h>
#include <string.h>

/* ---- colors ---- */

kit_color kit_rgb_hex(uint32_t rgb) {
    kit_color c = { (float)((rgb >> 16) & 0xff) / 255.0f, (float)((rgb >> 8) & 0xff) / 255.0f, (float)(rgb & 0xff) / 255.0f, 1.0f };
    return c;
}

kit_color kit_alpha(kit_color c, float a) { c.a = a; return c; }

kit_color kit_mix(kit_color fg, kit_color bg, float t) {
    kit_color c = { bg.r + (fg.r - bg.r) * t, bg.g + (fg.g - bg.g) * t, bg.b + (fg.b - bg.b) * t, 1.0f };
    return c;
}

static uint32_t yc__byte(float v) {
    if (v < 0) v = 0;
    if (v > 1) v = 1;
    return (uint32_t)(v * 255.0f + 0.5f);
}

uint32_t kit_argb(kit_color c) { return yc__byte(c.a) << 24 | yc__byte(c.r) << 16 | yc__byte(c.g) << 8 | yc__byte(c.b); }

static uint32_t yc__div255(uint32_t x) { return (x + 128 + ((x + 128) >> 8)) >> 8; }

uint32_t kit_argb_over(uint32_t dst, kit_color src) {
    uint32_t s = kit_argb(src), a = s >> 24;
    if (a == 0) return dst | 0xff000000u;
    if (a >= 255) return s | 0xff000000u;
    uint32_t out = 0xff000000u;
    for (int sh = 0; sh <= 16; sh += 8)
        out |= yc__div255(((s >> sh) & 0xff) * a + ((dst >> sh) & 0xff) * (255 - a)) << sh;
    return out;
}

#define H(x) kit_rgb_hex(0x##x)

/* ---- the palette ---- */

static const uint32_t yc__badges_dark[KIT_BADGE_COLORS] = { 0xF2949F, 0xF5B07E, 0xEBCB72, 0x9AD3A2, 0x7DD3CB,
                                                          0x86C5EE, 0x9FB4F7, 0xC4A8F2, 0xEBA0D2, 0xB6BFCC };
static const uint32_t yc__badges_light[KIT_BADGE_COLORS] = { 0xD9475D, 0xDE7333, 0xB98618, 0x3E9C58, 0x1F948C,
                                                           0x2E86C7, 0x4767DB, 0x8454D4, 0xC14596, 0x637189 };

/* A kind of change in a diff: the mark color over the card in four strengths
 * (line, changed words, edge, gutter mark). */
static kit_diff_shade yc__shade(kit_color mark, kit_color card, bool dark) {
    static const float td[4] = { 0.21f, 0.36f, 0.46f, 0.75f }, tl[4] = { 0.16f, 0.30f, 0.42f, 0.62f };
    const float *t = dark ? td : tl;
    kit_diff_shade s = { kit_mix(mark, card, t[0]), kit_mix(mark, card, t[1]), kit_mix(mark, card, t[2]), kit_mix(mark, card, t[3]) };
    return s;
}

/* What the tints, lines and hovers are laid with: the text color moved up until its brightest channel is full (a
 * dark theme) or down until its darkest is empty (a light one). A gray text gives white or black; a tinted one
 * (One Dark's blue-gray, Solarized's teal) a white or black of its hue, so the derived colors keep the theme's tone
 * instead of washing it toward gray, at about the same strength. */
static kit_color yc__ink(kit_color text, bool dark) {
    float hi = text.r > text.g ? text.r : text.g, lo = text.r < text.g ? text.r : text.g;
    if (text.b > hi) hi = text.b;
    if (text.b < lo) lo = text.b;
    float shift = dark ? 1.0f - hi : -lo;
    kit_color c = { text.r + shift, text.g + shift, text.b + shift, 1.0f };
    return c;
}

/* A color's lightness as it is seen (CIE L*, 0..100): equal steps look equal, which steps of sRGB do not. */
static float yc__linear(float v) { return v <= 0.04045f ? v / 12.92f : powf((v + 0.055f) / 1.055f, 2.4f); }
float kit_lightness(kit_color c) {
    float y = 0.2126f * yc__linear(c.r) + 0.7152f * yc__linear(c.g) + 0.0722f * yc__linear(c.b);
    return y > 0.008856f ? 116.0f * cbrtf(y) - 16.0f : 903.3f * y;
}

/* `from` mixed with `ink` until its lightness is `to` */
static kit_color yc__lift(kit_color from, kit_color ink, float to) {
    float a = 0, b = 1;
    for (int i = 0; i < 16; i++) {
        float m = (a + b) / 2;
        if (kit_lightness(kit_mix(ink, from, m)) < to) a = m; else b = m;
    }
    return kit_mix(ink, from, b);
}

/* What floats over the window stays close to the page's color and is told apart by its line (the look the person chose:
 * docs of ycode, design/ui/surfaces.md). A theme's own popup color is not enough to go by: in 15 of the 22 built-in themes it is
 * less than 5 of 100 from the card's, in some the wrong way (a light theme's popup darker than its page). */
#define POPUP_STEP 2.5f      /* dark: so much lighter than the card, of 100 */
#define POPUP_EDGE 0.22f     /* the line: ink over the popup's color */

static void yc__floating(const kit_theme_tokens *t, kit_palette *p) {
    bool d = t->dark;
    kit_color ink = p->ink, white = H(FFFFFF), black = H(000000);
    if (d) p->popup_bg = yc__lift(t->card, ink, kit_lightness(t->card) + POPUP_STEP);
    else p->popup_bg = kit_lightness(t->popup) < kit_lightness(t->card) ? t->card : t->popup;
    p->popup_border = kit_mix(ink, p->popup_bg, POPUP_EDGE);
    p->popup_hover = kit_alpha(ink, d ? 0.085f : 0.06f);
    p->popup_rule = kit_alpha(ink, 0.09f);
    p->inset = kit_alpha(d ? black : ink, d ? 0.1f : 0.025f);
    p->field_bg = d ? t->frame : kit_mix(ink, p->popup_bg, 0.03f);
    p->field_border = kit_mix(ink, p->popup_bg, d ? 0.2f : 0.14f);
    p->field_border_hover = kit_mix(ink, p->popup_bg, 0.26f);
    p->field_ring = kit_alpha(t->accent, d ? 0.24f : 0.2f);
    p->button_bg = d ? kit_alpha(ink, 0.07f) : white;
    p->button_border = p->field_border;
    p->error_fill = d ? kit_mix(t->error, black, 0.72f) : t->error;
    p->check_border = kit_mix(ink, p->popup_bg, 0.34f);
    p->scrim = p->scrim_strong = kit_alpha(black, d ? 0.5f : 0.26f);   /* one darkness behind every dialog */
}

void kit_palette_build(const kit_theme_tokens *t, kit_palette *p) {
    bool d = t->dark;
    kit_color white = H(FFFFFF), black = H(000000), ink = yc__ink(t->text, d);
    kit_color tab;
    float fill, edge;
    if (t->tinted_tab) { tab = t->accent_fill; fill = d ? 0.24f : 0.1f; edge = d ? 0.6f : 0.45f; }
    else { tab = ink; fill = d ? 0.085f : 0.04f; edge = d ? 0.14f : 0.11f; }
    memset(p, 0, sizeof *p);
    p->dark = d;
    p->frame_bg = t->frame;
    p->sidebar_bg = p->editor_bg = t->card;
    p->tab_fill = kit_mix(tab, t->card, fill);
    p->tab_edge = kit_mix(tab, t->card, edge);
    p->ink = ink;
    yc__floating(t, p);
    p->group_bg = kit_mix(ink, t->card, d ? 0.035f : 0.03f);
    p->border = kit_mix(ink, t->card, d ? 0.07f : 0.09f);
    p->shadow = kit_alpha(black, d ? 0.5f : 0.14f);
    p->tab_divider = kit_alpha(ink, d ? 0.08f : 0.1f);
    p->text = t->text;
    p->text_muted = t->text_muted;
    p->text_dim = t->text_dim;
    p->text_on_accent = white;
    p->accent = t->accent;
    p->accent_fill = t->accent_fill;
    p->error = t->error;
    p->warning = p->status_message = t->warning;
    p->hover = kit_alpha(ink, d ? 0.05f : 0.045f);
    p->selected = kit_mix(t->accent_fill, t->card, d ? 0.32f : 0.16f);
    p->selected_inactive = kit_mix(ink, t->card, d ? 0.12f : 0.07f);
    p->selected_unfocused = kit_mix(t->accent_fill, t->card, d ? 0.16f : 0.08f);
    p->switch_off = kit_alpha(ink, d ? 0.16f : 0.14f);
    p->switch_knob = white;
    p->separator = kit_alpha(ink, d ? 0.06f : 0.07f);
    p->folder = t->text_muted;
    p->gutter_text = t->gutter[0];
    p->gutter_text_current = t->gutter[1];
    p->current_line = kit_alpha(ink, d ? 0.03f : 0.025f);
    p->selection = t->selection;
    p->selection_inactive = kit_mix(t->selection, kit_mix(ink, t->card, d ? 0.12f : 0.08f), 0.3f);
    p->caret = d ? kit_mix(white, t->text, 0.4f) : black;
    p->indent_guide = kit_alpha(ink, d ? 0.07f : 0.08f);
    p->indent_guide_active = kit_alpha(ink, d ? 0.2f : 0.24f);
    /* find results use the theme's git green: a dim yellow on a dark card turns brown, blue clashes with the selection */
    p->search_match = kit_alpha(t->git[KIT_GIT_ADDED], d ? 0.34f : 0.24f);
    p->search_current = kit_alpha(t->git[KIT_GIT_ADDED], d ? 0.62f : 0.46f);
    p->match_brace = kit_alpha(ink, d ? 0.12f : 0.1f);
    p->occurrence = kit_alpha(t->accent, d ? 0.14f : 0.1f);
    p->scrollbar = kit_alpha(ink, d ? 0.16f : 0.18f);
    p->ruler_occurrence = kit_alpha(ink, d ? 0.34f : 0.24f);
    p->ruler_caret = kit_alpha(ink, d ? 0.55f : 0.45f);
    p->scrollbar_active = kit_alpha(ink, d ? 0.32f : 0.36f);
    p->drop_target = kit_alpha(t->accent, d ? 0.14f : 0.1f);
    p->modified_dot = t->text;
    for (int i = 0; i < KIT_GIT_COUNT; i++) p->git[i] = t->git[i];
    p->diff_modified = yc__shade(t->git[KIT_GIT_MODIFIED], t->card, d);
    p->diff_added = yc__shade(t->git[KIT_GIT_ADDED], t->card, d);
    /* deletions are a neutral gray, not the theme's red: red is kept for conflicts */
    p->diff_deleted = yc__shade(d ? H(9DA1A8) : H(70737D), t->card, d);
    for (int i = 0; i < KIT_BADGE_COLORS; i++) {
        p->badges[i].bg = kit_rgb_hex(d ? yc__badges_dark[i] : yc__badges_light[i]);
        p->badges[i].fg = d ? H(1A1B1F) : white;
    }
    for (int i = 0; i < KIT_SC_COUNT; i++) p->syntax[i] = t->syntax[i];
    /* Y1: each token kind's color, the theme's own or the syntax color the kinds share (Winc's Palette::token) */
    static const signed char shared[KIT_TOKEN_COLORS] = {
        KIT_SC_TEXT, KIT_SC_KEYWORD, KIT_SC_BUILTIN, KIT_SC_BUILTIN, KIT_SC_STRING, KIT_SC_NUMBER, KIT_SC_NUMBER, KIT_SC_COMMENT,
        KIT_SC_FUNCTION, KIT_SC_DECORATOR, KIT_SC_PROPERTY, KIT_SC_PROPERTY, KIT_SC_KEYWORD, KIT_SC_PROPERTY, KIT_SC_DECORATOR,
        KIT_SC_BUILTIN, KIT_SC_KEYWORD, KIT_SC_FUNCTION, KIT_SC_STRING, -1, -2 };   /* deleted: the error color; warning: the warning one */
    for (int i = 0; i < KIT_TOKEN_COLORS; i++)
        p->tok[i] = t->tok[i].a > 0 ? t->tok[i] : shared[i] == -1 ? t->error : shared[i] == -2 ? t->warning : t->syntax[(int)shared[i]];
    for (int i = 0; i < 16; i++) p->ansi[i] = t->ansi[i];
}

/* ---- built-in themes ---- */

static kit_theme_tokens yc__builtin[2];
static kit_theme_tokens yc__added[32];
static int yc__nadded;
static bool yc__ready;

static void yc__set(kit_color *dst, const uint32_t *src, int n) { for (int i = 0; i < n; i++) dst[i] = kit_rgb_hex(src[i]); }

static void yc__init(void) {
    if (yc__ready) return;
    yc__ready = true;
    /* Winc's "Winc Night": a blue-gray charcoal. Body text at least 7:1, muted
     * text and comments 4.5:1, other syntax colors 6:1; the syntax colors share
     * lightness and chroma in OKLCH and differ only in hue. */
    kit_theme_tokens *n = &yc__builtin[0], *l = &yc__builtin[1];
    memset(n, 0, sizeof *n);
    strcpy(n->id, "night"); strcpy(n->name, "Night");
    n->dark = true; n->tinted_tab = true;
    n->frame = H(15171C); n->card = H(1B1E24); n->popup = H(23272E);
    n->text = H(D4D8DF); n->text_muted = H(959CA8); n->text_dim = H(656C78);
    n->accent = H(78AEF2); n->accent_fill = H(3D6FC4); n->selection = H(2C4468);
    n->gutter[0] = H(4E5562); n->gutter[1] = H(A9B0BC);
    n->error = H(F07F7F); n->warning = H(E2BA6A);
    { static const uint32_t g[4] = { 0x72A7EC, 0x5FBFA0, 0xEB7F6C, 0xD898E0 }; yc__set(n->git, g, 4); }
    { static const uint32_t s[9] = { 0xD4D8DF, 0xD7915C, 0x6DDAD6, 0x75B18B, 0xC28EC4, 0x7F8796, 0x6FB7F0, 0xE4CF7A, 0xF9AEB9 }; yc__set(n->syntax, s, 9); }
    { static const uint32_t a[16] = { 0x2A2E36, 0xEC7A7A, 0x8EC48A, 0xDDBB6E, 0x6FA6EE, 0xC890D0, 0x5FC6C2, 0xC9CED6,
                                      0x6B7280, 0xF59A98, 0xA6D6A0, 0xEBCD88, 0x91BCF5, 0xDAAAE0, 0x80DAD6, 0xEEF0F4 }; yc__set(n->ansi, a, 16); }

    /* Winc's "Winc Day": the light counterpart, hues matching Night. */
    memset(l, 0, sizeof *l);
    strcpy(l->id, "day"); strcpy(l->name, "Day");
    l->dark = false; l->tinted_tab = true;
    l->frame = H(E9EBEF); l->card = H(FBFBFC); l->popup = H(FFFFFF);
    l->text = H(24272E); l->text_muted = H(5C6370); l->text_dim = H(9AA0AB);
    l->accent = H(2B66D2); l->accent_fill = H(2B66D2); l->selection = H(C9DCFA);
    l->gutter[0] = H(A4AAB5); l->gutter[1] = H(5A606B);
    l->error = H(C2373A); l->warning = H(9A6200);
    { static const uint32_t g[4] = { 0x2B66D2, 0x16805F, 0xC4432F, 0xA43F98 }; yc__set(l->git, g, 4); }
    { static const uint32_t s[9] = { 0x24272E, 0xA43E3A, 0x156686, 0x1D691A, 0x58309D, 0x6B717D, 0x0A59CA, 0x574504, 0x7E2166 }; yc__set(l->syntax, s, 9); }
    { static const uint32_t a[16] = { 0x24272E, 0xC23B3B, 0x2E7D32, 0x8A6400, 0x2563C9, 0x8E3FB0, 0x0F7480, 0x6B7280,
                                      0x575E6A, 0xD14B4B, 0x3C8F3F, 0x9E7400, 0x3577E0, 0xA052C4, 0x1A8794, 0xB4B9C2 }; yc__set(l->ansi, a, 16); }
}

/* the built-in ones: Night, Day, then the others (themes_builtin.c) */
static int (*yc__more)(const kit_theme_tokens **out);   /* the application's built-in themes after Night and Day */
void kit_themes_more_set(int (*more)(const kit_theme_tokens **out)) { yc__more = more; }
static int yc__nbuiltin(const kit_theme_tokens **more) { *more = NULL; return 2 + (yc__more ? yc__more(more) : 0); }

int kit_theme_count(void) { const kit_theme_tokens *m; yc__init(); return yc__nbuiltin(&m) + yc__nadded; }

const kit_theme_tokens *kit_theme_at(int i) {
    const kit_theme_tokens *more;
    yc__init();
    int nb = yc__nbuiltin(&more);
    if (i < 0 || i >= nb + yc__nadded) return NULL;
    return i < 2 ? &yc__builtin[i] : i < nb ? &more[i - 2] : &yc__added[i - nb];
}

const kit_theme_tokens *kit_theme_find(const char *id) {
    if (!id) return NULL;
    for (int i = kit_theme_count() - 1; i >= 0; i--)   /* added ones first: they may override a built-in id */
        if (!strcmp(kit_theme_at(i)->id, id)) return kit_theme_at(i);
    return NULL;
}

const kit_theme_tokens *kit_theme_default(bool dark) { yc__init(); return &yc__builtin[dark ? 0 : 1]; }

const char *kit_theme_label(const kit_theme_tokens *t) {
    if (!t) return "";
    if (!strcmp(t->id, "night")) return kit_tr(&kit_tr_kit, KIT_TR_theme_night);
    if (!strcmp(t->id, "day")) return kit_tr(&kit_tr_kit, KIT_TR_theme_day);
    return t->name[0] ? t->name : t->id;
}

bool kit_theme_add(const kit_theme_tokens *t) {
    yc__init();
    for (int i = 0; i < yc__nadded; i++)
        if (!strcmp(yc__added[i].id, t->id)) { yc__added[i] = *t; return true; }
    if (yc__nadded >= (int)(sizeof yc__added / sizeof yc__added[0])) return false;
    yc__added[yc__nadded++] = *t;
    return true;
}

/* S6: the themes added from files forgotten (the folder read again): the built-in ones stay */
void kit_theme_clear_added(void) { yc__nadded = 0; }
