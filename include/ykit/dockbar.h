/* The bottom Dock's handle and its slots (step 4 of ycode's batch 18): a pill of dots, one an item in the Dock's order,
 * each in the color the program gives it (its item's most pressing state), a running one breathing; "+N" past
 * KIT_HANDLE_DOTS; lit while pointed at; a ring going out when something starts to wait while the Dock is shut; as a
 * notch, a pill of its own on the edge below it. And where a tile goes while one is dragged (the slots' middles laid
 * out last frame). */
#ifndef KIT_DOCKBAR_H
#define KIT_DOCKBAR_H

#include <cui/cui.h>
#include "ykit/theme.h"
#include <stdbool.h>

#define KIT_HANDLE_DOTS 16      /* dots at most; past it "+N" */
#define KIT_HANDLE_DOT_R 3.5f   /* a dot's radius */
#define KIT_HANDLE_STEP 12.0f   /* from one dot to the next */

typedef struct {
    cui_rect r;
    int n, more;                       /* dots drawn; "+more" after them (0 none) */
    kit_color dot[KIT_HANDLE_DOTS];
    float dot_alpha[KIT_HANDLE_DOTS];  /* 1, or less for an item at rest */
    bool run[KIT_HANDLE_DOTS];         /* its item is running: the dot breathes */
    kit_color more_color;
    bool lit, notch;
    float fade, ping, breath;          /* fade 0..1; ping 0..1 the ring (0 none); breath 0..1, 1 still */
} kit_dock_handle;

void kit_dock_handle_paint(cui_ctx *ui, const kit_dock_handle *h);
int kit_slot_nearest(const float *xs, int k, float x);   /* the slot whose middle is nearest x; -1 none */
float kit_slot_x_at(const float *xs, int k, float at);   /* x at a fractional slot (past the ends, at the pitch of the nearest two) */

#endif
