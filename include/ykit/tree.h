/* A tree's row (step 4 of ycode's batch 18): its band, the indent guides, the chevron, an icon the program draws, the
 * label and a mark at the right (a letter or a dot). It knows nothing of what the rows are (files, symbols, results):
 * the program fills kit_tree_row each frame and paints it from its row's canvas. Rows are KIT_TREE_ROW high; each level
 * is KIT_TREE_INDENT further in. */
#ifndef KIT_TREE_H
#define KIT_TREE_H

#include <cui/cui.h>
#include "ykit/theme.h"
#include <stdbool.h>

typedef struct {
    int depth;                   /* 0 at the left */
    bool expandable;             /* a chevron (a folder, a group) */
    float turn;                  /* the chevron: 0 closed .. 1 open (the fold's animation) */
    bool selected, focused, hovered;
    const char *label;
    kit_color label_color;
    char mark;                   /* 0 none; else a letter at the right end ("M") */
    bool mark_dot;               /* a dot there instead of the letter (a folder with changes in it) */
    kit_color mark_color;
    /* the icon in its slot (x: its left, cy: the row's middle); after_label: right after the label (inside the label's
     * clip); NULL none. u is theirs */
    void (*icon)(cui_ctx *ui, float x, float cy, void *u);
    void (*after_label)(cui_ctx *ui, float x, float cy, void *u);
    void *u;
} kit_tree_row;

void kit_tree_row_paint(cui_ctx *ui, cui_rect row, const kit_tree_row *r);
void kit_tree_guides(cui_ctx *ui, cui_rect row, int depth);   /* the indent guides alone (a row being typed in) */
float kit_tree_icon_x(cui_rect row, int depth);    /* where a row's icon slot starts */
float kit_tree_label_x(cui_rect row, int depth);   /* where its label starts */

#endif
