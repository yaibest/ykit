/* A terminal (step 4 of ycode's batch 18): libghostty-vt's emulator drawn on a canvas in the theme's colors, with what a
 * terminal does by itself: the selection (drag, double and triple click, ⌥ a block, autoscroll), keys and text to the
 * program (libghostty-vt's encoder), the mouse and the wheel to a program that tracks them, a paste framed as the program
 * asked, Kitty images, an input method's composition at the cursor, its title, its bell and its notifications, a size
 * that settles before the grid takes it. Where its bytes go and come from is the program's: it gives them with
 * kit_term_feed and gets the terminal's with kit_term_host.write; what it calls things and when to say so, too. One
 * kit_term a terminal; draw it with kit_term_view each frame it shows (under the program's own ids). The ykit_term target
 * (libghostty-vt, ybase). */
#ifndef KIT_TERM_H
#define KIT_TERM_H

#include <cui/cui.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define KIT_TERM_PAD 8.0f   /* the grid's margin: this at the sides, half of it at the top */

enum { KIT_TERM_OPEN, KIT_TERM_RESIZE, KIT_TERM_CLAIM };   /* kit_term_host.size's what */

typedef struct {
    void *u;
    void (*write)(void *u, const char *data, size_t len);   /* keys, text, a paste, the mouse: to its program */
    /* the emulator's replies to its program's queries (cursor position, device attributes, colors): no one typed them,
     * so a program sharing the terminal between windows does not take them as the person's (NULL: through write) */
    void (*reply)(void *u, const char *data, size_t len);
    /* what: KIT_TERM_OPEN (the program to start, or to attach again: true if it starts afresh, so "starting" shows until
     * its first byte), KIT_TERM_RESIZE (the grid took a new size), KIT_TERM_CLAIM (it gained focus: its size is the one) */
    bool (*size)(void *u, int what, int cols, int rows);
    bool (*wants_marks)(void *u);   /* a bell or a notification marks it and notifies (the person's setting); NULL never */
    bool (*away)(void *u);          /* the person is away though the window is in front (counted as not looking) */
    /* a notification (OSC 9 / 777), at most one each 3 s; title "" when neither it nor its program gave one */
    void (*notify)(void *u, const char *title, const char *body);
    bool (*translate_key)(void *u, int mods, cui_key key);          /* the program's key for translating the selection */
    void (*translate)(void *u, cui_ctx *ui, const char *text, size_t n, cui_rect at);   /* NULL: no translating */
    /* the person pastes text ("" none): true when the program sees to it (asks first, then kit_term_paste); NULL: pasted */
    bool (*paste)(void *u, const char *text);
    /* the person opens a web address in it (http, https): one of its text, or one its program linked (OSC 8). ⌘ (Ctrl off
     * macOS) held, the one under the pointer is underlined and a click opens it, also where the program tracks the mouse;
     * the menu's look.open_link does too. NULL: no addresses */
    void (*link)(void *u, const char *url);
} kit_term_host;

/* how it looks this frame and what its menu says (the program's words and keys: kit_menu_item's .keys; off macOS the
 * terminal's own are said for copy, paste and select all: Ctrl+Shift+C, V, A, on Windows Ctrl+C with a selection) */
typedef struct {
    cui_font face;
    float size;
    const char *starting;                 /* said while it started and nothing came yet; NULL: YKit's ("Starting…") */
    bool focus_unfocused_window;          /* focused even while the window is not (a hidden test window) */
    const char *copy, *paste, *translate, *select_all;   /* translate NULL: no such item */
    const char *open_link;                /* on an address (kit_term_host.link); NULL: no such item */
    int copy_keys, paste_keys, translate_keys, select_all_keys;
    void (*ended)(cui_ctx *ui, void *u);  /* once its program ended: the program's row under it (kit_term_restart) */
    void *ended_u;
} kit_term_look;

typedef struct kit_term kit_term;

void kit_term_install(cui_ctx *ui, bool (*before)(cui_ctx *ui, const cui_input_event *e));   /* once; before: the program's first */
kit_term *kit_term_new(const kit_term_host *host);
void kit_term_free(kit_term *t);            /* after the last frame that drew it */
void kit_term_forgotten(kit_term *t);       /* gone from view for good: it no longer has the keyboard */
void kit_term_feed(kit_term *t, const char *data, size_t len);   /* its program's output */
void kit_term_view(cui_ctx *ui, kit_term *t, float height, const kit_term_look *look);   /* the canvas and the row under it */
void kit_term_reattach(kit_term *t);        /* the link to its program came back: opened again on the next frame */
void kit_term_exited(kit_term *t);          /* its program ended */
void kit_term_restart(kit_term *t);         /* cleared, to start again on the next frame */
bool kit_term_running(const kit_term *t);
bool kit_term_has_exited(const kit_term *t);
bool kit_term_focused(const kit_term *t);   /* had the keyboard last frame */
void kit_term_focus(kit_term *t);           /* takes it on the next frame */
const char *kit_term_title(const kit_term *t);   /* its program's (OSC 0 / 2), "" none */
bool kit_term_bell(const kit_term *t);      /* rung, or a notification, while nobody looked; until it has the keyboard */
/* the web address at byte at of a text of n bytes: from *from to before *to; false: none there */
bool kit_term_url_at(const char *text, int n, int at, int *from, int *to);
/* for tests and benches */
void kit_term_counts(const kit_term *t, unsigned long *titles, unsigned long *bells, unsigned long *notes);
void kit_term_size(const kit_term *t, int *cols, int *rows, unsigned long *claims);
unsigned long kit_term_resizes(const kit_term *t);
const char *kit_term_tail(const kit_term *t);    /* the last bytes fed */
uint64_t kit_term_fed(const kit_term *t);
int kit_term_images_shown(const kit_term *t);
bool kit_term_find(kit_term *t, const char *needle, int *col, int *row);   /* in view, ASCII */
void kit_term_dump(kit_term *t, const char *tag);                          /* its rows in view, to stderr */
bool kit_term_cell_point(const kit_term *t, float col, int row, float *x, float *y);
char *kit_term_selected(kit_term *t);            /* malloc'd, NULL none */
void kit_term_paste(kit_term *t, const char *text);
unsigned long kit_term_mouse_sent(const kit_term *t);
unsigned long kit_term_wheel_sent(const kit_term *t);
void kit_term_drawn(const kit_term *t, int *cursor_cells, int *preedit_cols);

#endif
