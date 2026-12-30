/* Themes: a theme is a small set of base tokens (frame, card, text, accent,
 * git and syntax colors...) and every other color is derived from them by
 * fixed ratios, so a new theme is only its tokens. Night and Day are built
 * in and the defaults, with twenty more after them (themes_builtin.c: common
 * IDEs' colors); more come from JSON files (yc_theme_parse).
 *
 * The derivation, the ratios and the two built-in themes are translated from
 * Winc (https://github.com/DEEIX-AI/Winc), crates/winc-app/src/theme.rs and
 * theme/winc.rs, Apache-2.0. The arithmetic follows it (f32 mixing, rounding
 * half up when packed); one change since: the tints are laid with white or
 * black in the text's hue (kit_palette.ink), not pure white or black, so a
 * tinted theme keeps its tone. This file does not depend on CUI; look.c hands
 * the palette to CUI. */
#ifndef KIT_THEME_H
#define KIT_THEME_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct { float r, g, b, a; } kit_color;   /* sRGB, not premultiplied, 0..1 */

enum { KIT_SC_TEXT, KIT_SC_KEYWORD, KIT_SC_BUILTIN, KIT_SC_STRING, KIT_SC_NUMBER, KIT_SC_COMMENT,
       KIT_SC_FUNCTION, KIT_SC_DECORATOR, KIT_SC_PROPERTY, KIT_SC_COUNT };
/* One color for each of the lexer's token kinds (yb_tok_kind, ybase's syntax/syntax.h, in its order; syncolor.c checks the
 * count): text, keyword, builtin, type, string, escape, number, comment, function, decorator, property, variable,
 * tag, attribute, heading, emphasis, strong, link, inserted, deleted, warning. */
#define KIT_TOKEN_COLORS 21
enum { KIT_GIT_MODIFIED, KIT_GIT_ADDED, KIT_GIT_DELETED, KIT_GIT_CONFLICT, KIT_GIT_COUNT };
#define KIT_BADGE_COLORS 10

/* What a theme file sets. */
typedef struct {
    char id[32], name[64];
    bool dark;
    kit_color frame, card, popup;               /* window, the two cards, floating layers */
    kit_color text, text_muted, text_dim;
    kit_color accent, accent_fill;              /* lines and text / filled areas */
    kit_color selection;
    kit_color gutter[2];                        /* line numbers: other lines, the caret's line */
    kit_color error, warning;
    kit_color git[KIT_GIT_COUNT];
    bool tinted_tab;                           /* the current tab carries the accent */
    kit_color syntax[KIT_SC_COUNT];
    kit_color tok[KIT_TOKEN_COLORS];             /* Y1: a token kind's own color; alpha 0: from syntax[] (kit_palette_build) */
    kit_color ansi[16];
} kit_theme_tokens;

typedef struct { kit_color line, word, edge, mark; } kit_diff_shade;
typedef struct { kit_color bg, fg; } kit_badge_colors;

/* Every color the UI draws with. */
typedef struct {
    bool dark;
    kit_color frame_bg, sidebar_bg, editor_bg, popup_bg, tab_fill, tab_edge, group_bg;
    kit_color border, popup_border, shadow, tab_divider, scrim, scrim_strong;
    /* what floats (menus, popovers, tooltips, dialogs, the settings window): popup_bg with popup_border round it. In it: */
    kit_color popup_hover, popup_rule;       /* the row under the pointer, a line between parts (both laid over it) */
    kit_color inset;                         /* a part set in: a dialog's side, a page's section (laid over what is under it) */
    kit_color field_bg, field_border, field_border_hover, field_ring;   /* a boxed field: text, choice, search, date; the ring round the one with the keyboard */
    kit_color button_bg, button_border;      /* a dialog's other buttons (Cancel) */
    kit_color error_fill;                    /* the filled button that deletes; its text is text_on_accent */
    kit_color check_border;                  /* a check box that is off */
    kit_color text, text_muted, text_dim, text_on_accent, accent, accent_fill, error, warning, status_message;
    kit_color ink;   /* what tints, lines and hovers are laid with: white or black in the text's hue (yc__ink) */
    kit_color hover, selected, selected_inactive, selected_unfocused, switch_off, switch_knob, separator, folder;
    kit_color gutter_text, gutter_text_current, current_line, selection, selection_inactive, caret;
    kit_color indent_guide, indent_guide_active, search_match, search_current, match_brace, occurrence;
    kit_color scrollbar, ruler_occurrence, ruler_caret, scrollbar_active, drop_target, modified_dot;
    kit_color git[KIT_GIT_COUNT];
    kit_diff_shade diff_modified, diff_added, diff_deleted;
    kit_badge_colors badges[KIT_BADGE_COLORS];
    kit_color syntax[KIT_SC_COUNT];
    kit_color tok[KIT_TOKEN_COLORS];   /* by yb_tok_kind: the theme's own, else the syntax color it shares */
    kit_color ansi[16];
} kit_palette;

void kit_palette_build(const kit_theme_tokens *t, kit_palette *p);

/* The theme registry: the built-in ones first, then those added. */
int kit_theme_count(void);
const kit_theme_tokens *kit_theme_at(int i);
const kit_theme_tokens *kit_theme_find(const char *id);   /* NULL when unknown */
const kit_theme_tokens *kit_theme_default(bool dark);
/* a theme's name to show: the built-in ones' in the language in use (ykit/i18n.h), the others' own name, else id */
const char *kit_theme_label(const kit_theme_tokens *t);
bool kit_theme_add(const kit_theme_tokens *t);            /* replaces one with the same id; false when full */
void kit_theme_clear_added(void);                        /* S6: the added ones forgotten, the built-in ones kept */
/* More built-in themes after Night and Day, the application's (ycode's: common IDEs' colors): set once at the start */
void kit_themes_more_set(int (*more)(const kit_theme_tokens **out));


/* Packing and blending, as Winc does them: round half up; src over an opaque
 * dst with integer division by 255 rounded. */
float kit_lightness(kit_color c);                          /* as it is seen: CIE L*, 0..100 */
uint32_t kit_argb(kit_color c);                           /* 0xAARRGGBB */
uint32_t kit_argb_over(uint32_t dst, kit_color src);           /* opaque result */
kit_color kit_rgb_hex(uint32_t rgb);
kit_color kit_alpha(kit_color c, float a);
kit_color kit_mix(kit_color fg, kit_color bg, float t);     /* fg over opaque bg by t, opaque */

#endif
