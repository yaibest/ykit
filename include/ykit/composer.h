/* The composer's parts (step 4.6 of ycode's batch 18): the input bar (CUI's chat composer in the kit's look: the group's
 * color, a radius of 10, flat, round buttons of 26; at most 40 % of the pane's height in whole lines; a light running
 * round its border while its agent works), the lists floating right above it ("@" mentions, "/" commands) and their rows,
 * and a chip of its toolbar opening a menu above it. What the lists hold and the chips choose are the program's. */
#ifndef KIT_COMPOSER_H
#define KIT_COMPOSER_H

#include <cui/cui.h>
#include "ykit/kit.h"
#include <stdbool.h>
#include <stddef.h>

typedef struct {
    cui_composer_opts cui;   /* the program's: placeholder, busy, attachments, atoms, insert, tools, focus, send_while_busy,
                              * caret_end (the look's fields and max_lines are the kit's, set over these) */
    float pane_h;            /* the pane's height, which the composer's own does not change (0: 12 lines at most) */
    bool glow;               /* its agent works and the program shows it: the light round the border (eased in and out) */
} kit_composer_opts;

/* the bar; its events (CUI_COMPOSER_*); *rect where it was laid out (the lists' anchor next frame), NULL not wanted */
int kit_composer(cui_ctx *ui, const char *id, char *buf, size_t cap, const kit_composer_opts *o, cui_rect *rect);

/* a list floating right above the composer (anchor: its rect), as wide, its rows flush; shown false closes it. True:
 * build the rows, then kit_popover_end */
bool kit_float_list_begin(cui_ctx *ui, const char *id, bool shown, cui_rect anchor);

/* an "@" list's row of a role or an agent: its avatar or mark (an initial when it has none), the name with the query's
 * first `marked` bytes in the accent, a tag dim at the right; the row's canvas paints it (user: a kit_mention_row) */
typedef struct { char name[80], tag[32], brand[64]; size_t marked; kit_avatar av; bool hl, hovered; } kit_mention_row;
void kit_mention_row_paint(cui_ctx *ui, cui_rect r, void *user);

/* a "/" list's row: the command's name, its arguments' hint dim, its description muted, its group at the right */
typedef struct { char name[96], hint[96], desc[256], group[32]; bool hl, hovered; } kit_command_row;
void kit_command_row_paint(cui_ctx *ui, cui_rect r, void *user);

/* a toolbar chip whose menu opens above it (its id "<id>-menu", width wide); *open its state (NULL not wanted). True:
 * build the items, then kit_menu_end */
bool kit_chip_menu_begin(cui_ctx *ui, const char *id, const kit_chip_opts *o, float width, bool *open);

#endif
