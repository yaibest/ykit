/* Sizes in logical points, Winc's (https://github.com/DEEIX-AI/Winc,
 * crates/winc-app/src/theme.rs and layout/workspace/sidebar.rs, Apache-2.0),
 * so the window lines up with its screenshots pixel for pixel. */
#ifndef KIT_METRICS_H
#define KIT_METRICS_H

#define KIT_FONT            13.0f   /* interface text */
#define KIT_FONT_SMALL      12.0f   /* secondary text */
#define KIT_FONT_INITIALS   10.0f   /* the project badge */
#define KIT_LINE_HEIGHT     20.0f   /* 13 pt text; code: 12 * 20 / 13 rounded = 18 */

#define KIT_TOP_BAR         40.0f   /* the cards' first row: window buttons, sidebar toggle, view switch, tabs */
#define KIT_WIN_TITLEBAR    34.0f   /* Windows & Linux: integrated title bar above the cards (logo, nav, drag, - [] x) */
#define KIT_MARGIN           6.0f   /* window edge to the cards (top, left, right) */
#ifndef __APPLE__
#define KIT_TOP_INSET       KIT_WIN_TITLEBAR
#else
#define KIT_TOP_INSET       KIT_MARGIN
#endif
#define KIT_GAP              6.0f   /* between the two cards; the sidebar's resize handle lives here */
#define KIT_TOP_BAR_END     (KIT_MARGIN + KIT_TOP_BAR)
#define KIT_STATUS          26.0f   /* the status bar, under the cards */
#define KIT_SIDEBAR_HEADER  32.0f   /* project, branch and the view's tools */
#define KIT_SIDEBAR_GAP      8.0f
#define KIT_PANEL_WIDTH    300.0f   /* sidebar width, window edge to the middle of the gap */
#define KIT_PANEL_MIN      260.0f   /* Winc's 230 holds three view segments; ours has four */
#define KIT_TREE_ROW        24.0f
#define KIT_TREE_INDENT     16.0f
#define KIT_TAB_HEIGHT      26.0f
#define KIT_TAB_GAP          4.0f
#define KIT_TAB_INSET       ((KIT_TOP_BAR - KIT_TAB_HEIGHT) / 2.0f)
#define KIT_TAB_MAX        180.0f
#define KIT_TAB_MIN         80.0f
#define KIT_BAR_HEIGHT      36.0f   /* input bars over the editor; the composer's single line */
#define KIT_BUTTON          28.0f
#define KIT_BUTTON_SMALL    24.0f
#define KIT_BUTTON_GAP       2.0f
#define KIT_BUTTON_DIALOG   30.0f   /* a dialog's own buttons */
#define KIT_FIELD_H         32.0f   /* a boxed field: text, choice, search, date */
#define KIT_MENU_ROW        28.0f   /* a menu's item; a list of them built by hand (the rows in view only) */
#define KIT_DIALOG_MARGIN   32.0f   /* kept free round a dialog */
#define KIT_DIALOG_PAD      20.0f   /* its content from its sides */
#define KIT_DIALOG_SIDE    316.0f   /* the choices' column of a long form */
#define KIT_CARD_PAD        12.0f   /* a card's content from its edges (kit_card_box) */
#define KIT_RADIUS_ROW       6.0f
#define KIT_RADIUS_TAB       8.0f
#define KIT_RADIUS_POPUP    10.0f   /* menus, popovers, floating cards */
#define KIT_RADIUS_DIALOG   14.0f
#define KIT_RADIUS_FIELD     7.0f   /* a boxed field, a dialog's buttons */
#define KIT_RADIUS_BAR      10.0f
#define KIT_RADIUS_CARD     12.0f
#define KIT_RADIUS_ISLAND   10.0f
#define KIT_RADIUS_SELECTION 4.0f
#define KIT_GUTTER_PADDING  18.0f
#define KIT_TEXT_PAD         8.0f
#define KIT_SCROLLBAR_HIT   12.0f
#define KIT_SCROLLBAR_THUMB  6.0f
#define KIT_SCROLLBAR_INSET  1.0f
#define KIT_SEGMENT_W       28.0f   /* the sidebar's view switch */
#define KIT_SEGMENT_H       22.0f
#define KIT_SEGMENT_SPACING  2.0f
#define KIT_SEGMENT_GAP      6.0f
#define KIT_TRAFFIC_LEFT    (KIT_MARGIN + 14.0f)   /* macOS: the close button's left edge */
#define KIT_NAME_FADE       20.0f   /* names that do not fit fade out over this width */

#endif
