/* A tab of a strip (step 4 of ycode's batch 18): its fill (current, hovered), the divider after it, an icon the program
 * draws, the name and a second name dimmer after it (the folders that tell same-named files apart), and at the right
 * the close button, or a dot for unsaved edits, or a spinner while something runs. A lifted one (being dragged) is its
 * empty slot; kit_tab_lift_paint draws it at the pointer, raised. The strip (order, dragging, closing) is the
 * program's: it fills kit_tab in its canvas's paint and calls these. KIT_TAB_HEIGHT high. */
#ifndef KIT_TABS_H
#define KIT_TABS_H

#include <cui/cui.h>
#include <stdbool.h>

#define KIT_TAB_CHROME (10.0f + 12.0f + 7.0f + 6.0f + 16.0f + 6.0f)   /* a tab's width past its name: icon, gaps, close */
#define KIT_TAB_DIVIDER 14.0f                                         /* the divider's height */

typedef struct {
    const char *name, *folder;   /* folder: "" or NULL none */
    bool active, hovered, close_hovered, preview, busy, divider, modified, lifted;
    float trail;                 /* the gap after the tab, inside its canvas (the divider there is not clipped) */
    float dx;                    /* drawn this far from its place (sliding to it) */
    /* its icon, centred on cy, from x; NULL none. u is the program's (the canvas's copy of its data) */
    void (*icon)(cui_ctx *ui, float x, float cy, bool active, const void *u);
    const void *u;
} kit_tab;

void kit_tab_paint(cui_ctx *ui, cui_rect r, const kit_tab *t);
void kit_tab_lift_paint(cui_ctx *ui, cui_rect r, const kit_tab *t, bool nowhere);   /* dimmed when letting go goes nowhere */
float kit_tab_width(cui_ctx *ui, const char *name);   /* with its name, at least KIT_TAB_MIN, plus the gap after it */
/* where its close button is, for a tab laid out at r with trail after it */
cui_rect kit_tab_close_rect(cui_rect r, float trail);

#endif
