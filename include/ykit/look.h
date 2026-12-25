/* ykit's looks and helpers over CUI (https://github.com/yaibest/ykit): the palette of the current theme handed to
 * CUI, line icons, the motion clock, text that fits, rows' text placement, and what the application gives the kit
 * (kit_host). Taken out of ycode (src/ui/ui_internal.h, look/, kit/, layout/) on 2026-12-19, the names kept. */
#ifndef YKIT_LOOK_H
#define YKIT_LOOK_H

#include <cui/cui.h>
#include "ykit/theme.h"
#include "ykit/icons.h"
#include "ykit/metrics.h"

#include <stdbool.h>
#include <stddef.h>

/* ---- look (look.c) ---- */

void kit_look_install(cui_ctx *ui);                       /* once, before the first frame */
void kit_look_choose(cui_ctx *ui, const char *dark_id, const char *light_id);
const kit_palette *kit_pal(void);                          /* the palette in use */
bool kit_look_dark(void);
cui_color kit_c(kit_color c);
cui_color kit_over(kit_color under, kit_color c);           /* c over an opaque color, as Winc blends */

/* ---- icons (icons.c), for paint callbacks; c is the color, positions in logical points ---- */

void kit_stroke_draw(cui_ctx *ui, const kit_stroke *s, int n, float width, cui_color color);
extern void (*kit_icon_sink)(const kit_stroke *s, int n, float width, cui_color color);   /* tests: shapes go here instead */
void kit_icon_sidebar(cui_ctx *ui, float cx, float cy, bool open, cui_color c);
void kit_icon_files(cui_ctx *ui, float cx, float cy, float k, cui_color c);
void kit_icon_search(cui_ctx *ui, float cx, float cy, float k, cui_color c);
void kit_icon_git(cui_ctx *ui, float cx, float cy, float k, cui_color c);
void kit_icon_sessions(cui_ctx *ui, float cx, float cy, float k, cui_color c);
void kit_icon_plus(cui_ctx *ui, float cx, float cy, float size, cui_color c);
void kit_icon_close(cui_ctx *ui, float cx, float cy, float size, cui_color c);
void kit_icon_maximize(cui_ctx *ui, float cx, float cy, bool restore, cui_color c);   /* restore: the heads point in */
void kit_icon_chevron(cui_ctx *ui, float cx, float cy, float size, float angle, cui_color c);
void kit_icon_more(cui_ctx *ui, float cx, float cy, cui_color c);
void kit_icon_add_file(cui_ctx *ui, float cx, float cy, cui_color c);
void kit_icon_add_folder(cui_ctx *ui, float cx, float cy, cui_color c);
void kit_icon_refresh(cui_ctx *ui, float cx, float cy, float turn, cui_color c);
void kit_icon_collapse_all(cui_ctx *ui, float cx, float cy, cui_color c);
void kit_icon_locate(cui_ctx *ui, float cx, float cy, cui_color c);
void kit_icon_gear(cui_ctx *ui, float cx, float cy, cui_color c);
void kit_icon_check(cui_ctx *ui, float cx, float cy, float size, cui_color c);
void kit_icon_code(cui_ctx *ui, float cx, float cy, cui_color c);
void kit_icon_split(cui_ctx *ui, float cx, float cy, cui_color c);
void kit_icon_eye(cui_ctx *ui, float cx, float cy, cui_color c);
/* the search view's (Winc's icons/search.rs) */
void kit_icon_clear_results(cui_ctx *ui, float cx, float cy, cui_color c);
void kit_icon_expand_all(cui_ctx *ui, float cx, float cy, cui_color c);
void kit_icon_ignored_files(cui_ctx *ui, float cx, float cy, cui_color c);
void kit_icon_replace(cui_ctx *ui, float cx, float cy, bool all, cui_color c);
void kit_icon_regex(cui_ctx *ui, float cx, float cy, cui_color c);
void kit_icon_word_bracket(cui_ctx *ui, float cx, float y, float width, cui_color c);

void kit_icon_checkbox(cui_ctx *ui, float cx, float cy, int state, cui_color accent, cui_color border, cui_color on_accent);   /* -1 off, 0 some, 1 on */
void kit_icon_open_file(cui_ctx *ui, float cx, float cy, cui_color c);
void kit_icon_discard(cui_ctx *ui, float cx, float cy, cui_color c);
void kit_icon_branch(cui_ctx *ui, float cx, float cy, cui_color c);
void kit_icon_worktree(cui_ctx *ui, float cx, float cy, cui_color c);   /* two linked boxes */
void kit_icon_folder_line(cui_ctx *ui, float cx, float cy, cui_color c);
void kit_icon_history(cui_ctx *ui, float cx, float cy, cui_color c);
void kit_icon_filter(cui_ctx *ui, float cx, float cy, cui_color c);
void kit_icon_terminal(cui_ctx *ui, float cx, float cy, cui_color c);


/* ---- motion (motion.c) ---- */

typedef struct { double start; float duration; } kit_clock;
kit_clock kit_clock_start(cui_ctx *ui, float duration);
float kit_clock_linear(cui_ctx *ui, kit_clock c);          /* 0..1, asks for the next frame until done */
float kit_clock_progress(cui_ctx *ui, kit_clock c);        /* ease out cubic */
float kit_clock_between(cui_ctx *ui, kit_clock c, float from, float to);
bool kit_clock_done(cui_ctx *ui, kit_clock c);
void kit_motion_freeze(double at);                        /* self tests: every clock reads `at` seconds; < 0 off */
void kit_motion_enable(bool on);                          /* the Animations setting: off, every clock is done as it starts */
bool kit_motion_on(void);
/* loops: what turns, sweeps or breathes for as long as work goes on (a running row, a loader, the glow), not a
 * transition. They run with the Animations setting on and their window seen (cui_window_visible), fewer frames a second
 * while another window has the focus. Otherwise (minimized, hidden, wholly covered) they ask for no frame and stand
 * where they were, and go on from there when the window comes back: a painter reads kit_anim_time, never
 * cui_time, and asks for its next frame with kit_wake_anim. A row that also counts seconds asks for a frame a second
 * itself (cui_request_wakeup). */
#define KIT_ANIM_FPS 30.0f                                 /* a loop's most frames a second */
#define KIT_ANIM_AWAY_FPS 15.0f                            /* ... seen beside the window with the focus */
bool kit_anim_on(cui_ctx *ui);
double kit_anim_time(cui_ctx *ui);                        /* seconds, 0 to 3600; stands still with them */
void kit_wake_anim(cui_ctx *ui, float fps);               /* a loop's next frame (at most KIT_ANIM_FPS, KIT_ANIM_AWAY_FPS; 0: that) */

/* ---- painted parts ---- */

bool kit_hovering(cui_ctx *ui, const char *id);           /* the pointer is over what kit_painted drew under id last frame */
cui_canvas_result kit_painted(cui_ctx *ui, const char *id, cui_size w, cui_size h, cui_paint_fn paint, const void *data, size_t size);

/* ---- text ---- */

void kit_fit_text(cui_ctx *ui, cui_font font, float size, const char *text, float max, bool middle, char *out, size_t cap);   /* textfit.c */
void kit_distinct_folder(const char *path, const char *const *others, int nothers, char *out, size_t cap);
float kit_icon_center_y(cui_ctx *ui, float size, float row_y, float row_h);   /* fonts.c: an icon level with the row's text */
float kit_text_top(cui_ctx *ui, cui_font font, float size, float row_y, float row_h);   /* fonts.c: Winc's text placement in a row */

/* ---- what the application gives the kit (kit_set_host): its words, its shortcuts, its marks, its code colors ---- */

typedef struct {
    const char *(*reset)(void);              /* a setting row's reset button's word (the language may change); NULL YKit's */
    /* a duration's text over a minute ("3m 10s": kit_duration_text) from minutes and seconds; NULL: YKit's */
    void (*elapsed)(char *out, size_t cap, long m, long s);
    /* a folding section's counts beside its title (kind: 0 waiting, 1 to review, 2 running); NULL, or nothing written
     * for a kind: YKit's ("3 waiting") */
    void (*count)(char *out, size_t cap, int kind, int n);
    /* a shortcut's text by the application's key id (kit_menu_item.keys: "⌘K"); NULL: none */
    const char *(*keys)(int id);
    /* a tooltip's text with its shortcut (kit_tooltip); NULL: the text as it is */
    const char *(*tip)(const char *text, int keys);
    /* a maker's mark (an agent's id, a model's name), size x size from (x, y), tinted: false when none; NULL: none */
    bool (*brand)(cui_ctx *ui, const char *name, float x, float y, float size, cui_color c);
    bool (*has_brand)(const char *name);     /* whether there is a mark for name; NULL: none */
    /* the palette's colors for CUI's code kinds (the theme builder, kit_look_install); NULL: CUI's own */
    void (*syntax)(cui_theme *t, const kit_palette *p);
} kit_host;

void kit_set_host(const kit_host *h);         /* once, before the first frame; copied */
const kit_host *kit_host_get(void);
/* the fonts' optical centers (the share of the size from the middle to the baseline: kit_text_top); 0: SF Pro's */
void kit_set_font_optical(float body, float mono);

#endif
