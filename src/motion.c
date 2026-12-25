/* Motion: one clock and one curve for the window's transitions (sidebar,
 * view switch, tree, tabs, cards). Durations and the curve are Winc's
 * (https://github.com/DEEIX-AI/Winc, crates/winc-app/src/app/animation.rs,
 * Apache-2.0): ease out cubic, 70 to 220 ms. A self test can freeze time so
 * screenshots do not depend on when they were taken. */
#include "kit_internal.h"
#include <cui/cui_app.h>
#include <math.h>
#include <stdlib.h>

static double frozen = -1;   /* seconds since a clock started, for every clock; < 0 off */

static bool off;              /* Appearance > Animations off: every clock is done as it starts */

void kit_motion_freeze(double at) { frozen = at; }
void kit_motion_enable(bool on) { off = !on; }
bool kit_motion_on(void) { return !off; }

/* Loops (look.h): their clock runs only while they may move. Each window's own: seen at every call, it moves on by the
 * time since the last one, unless they stood still then or now. A window built seldom counts the gap it was away for
 * only when it was seen at both ends, at most LOOP_GAP of it. */
#define LOOP_GAP 0.25
#define LOOP_WINDOWS 4      /* a fifth takes the first's place: its loops start over, nothing else */
static struct { const cui_ctx *ui; double seen, clock; bool ran; } loops[LOOP_WINDOWS];

bool kit_anim_on(cui_ctx *ui) { return !off && cui_window_visible(ui); }

double kit_anim_time(cui_ctx *ui) {
    int k = 0;
    static int next;
    while (k < LOOP_WINDOWS && loops[k].ui != ui) k++;
    double now = cui_time(ui);
    bool on = kit_anim_on(ui);
    if (k == LOOP_WINDOWS) {
        k = next++ % LOOP_WINDOWS;
        loops[k].ui = ui;
        loops[k].seen = now;
        loops[k].clock = fmod(now, 3600.0);
        loops[k].ran = on;
    }
    double dt = now - loops[k].seen;
    if (dt > 0 && on && loops[k].ran) loops[k].clock = fmod(loops[k].clock + (dt < LOOP_GAP ? dt : LOOP_GAP), 3600.0);
    if (dt != 0) { loops[k].seen = now; loops[k].ran = on; }   /* (once a frame; a context made anew where an old one was: its time starts over) */
    return loops[k].clock;
}

void kit_wake_anim(cui_ctx *ui, float fps) {
    float most = cui_window_focused(ui) ? KIT_ANIM_FPS : KIT_ANIM_AWAY_FPS;
    if (kit_anim_on(ui)) cui_request_wakeup(ui, 1.0f / (fps > 0 && fps < most ? fps : most));
}

kit_clock kit_clock_start(cui_ctx *ui, float duration) {
    kit_clock c = { cui_time(ui), off ? 0 : duration };
    return c;
}

float kit_clock_linear(cui_ctx *ui, kit_clock c) {
    if (c.duration <= 0) return 1;
    double e = frozen >= 0 ? frozen : cui_time(ui) - c.start;
    float t = (float)(e / c.duration);
    if (t < 1) cui_request_wakeup(ui, 0);   /* the next frame continues it */
    return t < 0 ? 0 : t > 1 ? 1 : t;
}

float kit_clock_progress(cui_ctx *ui, kit_clock c) {
    float u = 1 - kit_clock_linear(ui, c);
    return 1 - u * u * u;
}

float kit_clock_between(cui_ctx *ui, kit_clock c, float from, float to) { return from + (to - from) * kit_clock_progress(ui, c); }

bool kit_clock_done(cui_ctx *ui, kit_clock c) { return c.duration <= 0 || kit_clock_linear(ui, c) >= 1; }
