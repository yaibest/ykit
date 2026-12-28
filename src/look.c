/* The look: the palette of the current theme (theme.c) handed to CUI through
 * its theme builder, so CUI's own components (menus, fields, tooltips) take
 * the same colors and sizes, and the light/dark switch animates.
 *
 * Sizes are Winc's (https://github.com/DEEIX-AI/Winc, crates/winc-app/src/theme.rs,
 * Apache-2.0): rows 6, tabs and popups 8, cards 12; buttons 24 and 28; text
 * 12 and 13. */
#include "kit_internal.h"
#include <string.h>

static struct {
    const kit_theme_tokens *dark, *light;   /* the themes chosen for each mode */
    kit_palette pal;                        /* the palette of the mode in use */
    bool pal_dark;
} L;

cui_color kit_c(kit_color c) {
    uint32_t v = kit_argb(c);
    return (cui_color){ (uint8_t)(v >> 16), (uint8_t)(v >> 8), (uint8_t)v, (uint8_t)(v >> 24) };
}

cui_color kit_over(kit_color under, kit_color c) {
    uint32_t v = kit_argb_over(kit_argb(under), c);
    return (cui_color){ (uint8_t)(v >> 16), (uint8_t)(v >> 8), (uint8_t)v, 255 };
}

static void build_palette(bool dark) {
    const kit_theme_tokens *t = dark ? L.dark : L.light;
    if (!t) t = kit_theme_default(dark);
    kit_palette_build(t, &L.pal);
    L.pal_dark = dark;
}

const kit_palette *kit_pal(void) { return &L.pal; }

static void builder(cui_theme *t, cui_theme_mode mode, cui_accent accent, void *user) {
    (void)accent; (void)user;
    build_palette(mode == CUI_THEME_DARK);
    const kit_palette *p = &L.pal;
    cui_color *c = t->colors;
    c[CUI_TOKEN_BACKGROUND] = kit_c(p->frame_bg);
    c[CUI_TOKEN_SURFACE] = kit_c(p->editor_bg);
    c[CUI_TOKEN_SURFACE_RAISED] = kit_c(p->popup_bg);
    c[CUI_TOKEN_SURFACE_MUTED] = kit_c(p->group_bg);
    c[CUI_TOKEN_FOREGROUND] = kit_c(p->text);
    c[CUI_TOKEN_TEXT_SECONDARY] = kit_c(p->text_muted);
    c[CUI_TOKEN_TEXT_MUTED] = kit_c(p->text_dim);
    c[CUI_TOKEN_BORDER] = kit_c(p->border);
    c[CUI_TOKEN_BORDER_SUBTLE] = kit_over(p->editor_bg, p->separator);
    c[CUI_TOKEN_BORDER_STRONG] = kit_over(p->editor_bg, p->scrollbar_active);
    c[CUI_TOKEN_ACCENT] = kit_c(p->accent_fill);
    c[CUI_TOKEN_ACCENT_STRONG] = kit_c(p->accent);
    c[CUI_TOKEN_ACCENT_SUBTLE] = kit_c(p->selected);
    c[CUI_TOKEN_ACCENT_FOREGROUND] = kit_c(p->text_on_accent);
    c[CUI_TOKEN_SUCCESS] = kit_c(p->git[KIT_GIT_ADDED]);
    c[CUI_TOKEN_WARNING] = kit_c(p->warning);
    c[CUI_TOKEN_DANGER] = kit_c(p->error);
    c[CUI_TOKEN_INFO] = kit_c(p->accent);
    c[CUI_TOKEN_CONTROL_ON] = kit_c(p->accent_fill);
    c[CUI_TOKEN_CONTROL_GLYPH] = kit_c(p->text_on_accent);
    c[CUI_TOKEN_CONTROL_TRACK] = kit_over(p->editor_bg, p->switch_off);
    c[CUI_TOKEN_CONTROL_TRACK_HOVER] = kit_over(p->editor_bg, p->scrollbar_active);
    c[CUI_TOKEN_CONTROL_THUMB] = kit_c(p->switch_knob);
    c[CUI_TOKEN_CONTROL_THUMB_ON] = kit_c(p->switch_knob);
    c[CUI_TOKEN_HOVER] = kit_c(p->hover);
    c[CUI_TOKEN_ACTIVE] = kit_c(p->selected);
    c[CUI_TOKEN_SCRIM] = kit_c(p->scrim);
    c[CUI_TOKEN_FOCUS_RING] = kit_c(p->accent);
    t->radius_control = KIT_RADIUS_ROW;
    t->radius_panel = KIT_RADIUS_POPUP;
    t->radius_surface = KIT_RADIUS_CARD;
    t->control_sm = KIT_BUTTON_SMALL;
    t->control_md = KIT_BUTTON;
    t->control_lg = KIT_BAR_HEIGHT;
    t->text_xs = 11;
    t->text_sm = KIT_FONT_SMALL;
    t->text_body = KIT_FONT;
    t->text_lg = 15;
    /* menus as Winc draws its own (winc-app view/popup_menu.rs, Apache-2.0): rows of 24, 5 above
     * and below, separators of 9; no motion, a menu answers a click at once; seventeen rows at
     * most, more scroll. The highlighted item looks as a hovered row of a list does
     * (kit_item_color: the hover tint, the text as it is, the rows' corners), not Winc's accent band */
    t->menu = (cui_menu_look){ .row_h = 24, .pad = 5, .min_w = 160, .max_h = 420, .text_size = KIT_FONT, .item_pad = 10, .item_radius = KIT_RADIUS_ROW,
                               .separator_h = 9, .radius = KIT_RADIUS_POPUP, .bg = kit_c(p->popup_bg), .highlight = kit_c(p->hover),
                               .instant = true, .check_left = true };
    /* code on the theme's colors, as the editor and the conversation's code blocks have it: the diff and the editor
     * on the editor's color, a code block on the groups' (codeblock.c), inline code as the conversation's */
    t->code = (cui_code_look){ .editor_bg = kit_c(p->editor_bg), .block_bg = kit_c(p->group_bg), .inline_bg = kit_c(p->selected_inactive) };
    if (kit_host_get()->syntax) kit_host_get()->syntax(t, p);   /* (the application's code colors) */
}

void kit_look_install(cui_ctx *ui) {
    kit__icons_new_context(ui);   /* (a new context may have a freed one's address: its masks are not this one's) */
    cui_set_theme_builder(ui, builder, NULL);
}

void kit_look_choose(cui_ctx *ui, const char *dark_id, const char *light_id) {
    const kit_theme_tokens *d = dark_id ? kit_theme_find(dark_id) : NULL, *l = light_id ? kit_theme_find(light_id) : NULL;
    L.dark = d && d->dark ? d : NULL;
    L.light = l && !l->dark ? l : NULL;
    cui_set_theme_builder(ui, builder, NULL);
}

bool kit_look_dark(void) { return L.pal_dark; }
