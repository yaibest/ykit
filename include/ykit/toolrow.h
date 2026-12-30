/* An agent's tool call (or a step of its work) as a row of a conversation (step 4.6 of ycode's batch 18): the chevron,
 * the kind's icon or a state's mark (or the role's avatar), the verb and what it works on muted, a running one shimmering,
 * something dim at the right (a time, tokens). The program fills kit_tool_row each frame and paints it from its row's
 * canvas (kit_tool_row_paint as the paint callback, the row as its user). */
#ifndef KIT_TOOLROW_H
#define KIT_TOOLROW_H

#include <cui/cui.h>
#include "ykit/kit.h"
#include <stdbool.h>

/* a tool's kind (ACP's kinds; list and agent besides): its icon */
enum { KIT_TK_READ, KIT_TK_EDIT, KIT_TK_SEARCH, KIT_TK_EXECUTE, KIT_TK_FETCH, KIT_TK_OTHER, KIT_TK_LIST, KIT_TK_AGENT, KIT_TK_COUNT };

/* a row of 24 like the files tree's: chevron, the kind's icon (or a mark), the verb, what it works on muted */
typedef struct {
    char verb[192], arg[192];   /* (a background task's row: its command in verb, as much as fits) */
    float keep;             /* so much kept free at its right end, before the meta: for buttons the program lays over the row while it is hovered (nothing in it moves for them) */
    char meta[96];          /* at the right, dim: a sub-agent's tools, time, tokens */
    float flash;            /* 0..1: the row just gone to (a sub-agent's card from the list), tinted fading */
    int mark;               /* 0 waiting, 1 running, 2 done, 3 failed, 4 thought, 5 waiting for you */
    int icon;               /* KIT_TK_*, -1 the mark instead */
    const char *glyph;      /* a CUI_ICON_* in the kind's place, in the same colors; NULL the kind's own */
    float angle;
    double now;             /* the shimmer's clock */
    bool hovered, chevron, shimmer;
    bool meta_warn;         /* the meta in the warning color (a background task near its time limit) */
    kit_avatar av;          /* a driven thread's role (J1): its avatar in the icon's place */
} kit_tool_row;

void kit_tool_row_paint(cui_ctx *ui, cui_rect r, void *row);   /* row: a kit_tool_row */
void kit_tool_icon(cui_ctx *ui, int kind, float cx, float cy, cui_color c);   /* a kind's 14 point mark, centered */

#endif
