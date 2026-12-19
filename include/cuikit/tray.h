/* A tray icon with its menu: macOS's menu bar (NSStatusItem), Windows' notification area (Shell_NotifyIconW); none
 * elsewhere yet (Linux's StatusNotifierItem). It knows nothing of the app: an icon, a menu of plain rows, which row was
 * clicked. Two ways to use it:
 *   - beside a CUI window (desc.alone false): the window's loop (cui_app_frame) delivers the tray's events too, and
 *     clicked() runs on that thread between frames;
 *   - alone (desc.alone true): a process with no window (macOS: an accessory app, no Dock icon), kit_tray_run is its
 *     loop.
 * The main thread only; kit_tray_wake and kit_tray_stop from any thread. tray_mac.m, tray_win.c, tray_other.c. */
#ifndef CUIKIT_TRAY_H
#define CUIKIT_TRAY_H
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { KIT_TRAY_PLAIN = 0, KIT_TRAY_DOT, KIT_TRAY_WARN };   /* the icon: as it is; a dot (something waits); a warning mark */

#define KIT_TRAY_ROWS 64            /* rows a menu keeps: past it the rest are not shown */
#define KIT_TRAY_PX 64              /* the icon's largest side in pixels: larger refused */

typedef struct kit_tray_item {
    const char *label;     /* NULL with separator */
    const char *detail;    /* at the right, dim; NULL none */
    int id;                /* given back when clicked; 0 not clickable (a heading, a line of state) */
    bool checked, disabled, separator, child;   /* child: indented under the row before (a group's item) */
} kit_tray_item;

typedef struct kit_tray_desc {
    const unsigned char *rgba;   /* the icon, w x h RGBA (straight alpha); macOS draws it at half size (@2x) */
    int w, h;
    bool template_image;         /* macOS: drawn in the menu bar's color (black shapes on clear) */
    const char *tip;             /* the hover text (Windows; macOS: the button's tooltip); NULL none */
    void (*clicked)(int id);
    void (*opened)(void);        /* the menu is about to open: give it its rows now (kit_tray_menu); NULL: as last given */
    bool alone;                  /* no window: the process is only the tray (kit_tray_run is its loop) */
} kit_tray_desc;

/* false: no tray here, or it could not be made */
bool kit_tray_init(const kit_tray_desc *desc);
/* alone, macOS: the app opened again while only the tray runs (the Dock, the Finder, `open` find this process and send
 * it a reopen): reopened() on the main thread. Nothing elsewhere, where opening the app starts a process of its own */
void kit_tray_on_reopen(void (*reopened)(void));
void kit_tray_menu(const kit_tray_item *items, int n);   /* the menu replaced (copied; at most KIT_TRAY_ROWS) */
void kit_tray_state(int state);                         /* KIT_TRAY_* */
void kit_tray_show(bool shown);                         /* the icon there or not (the process stays) */
bool kit_tray_available(void);                          /* this system has a tray (before kit_tray_init) */
void kit_tray_close(void);                              /* the icon removed (beside a window: before the app ends) */
/* alone: the loop; woken() on the main thread after each kit_tray_wake. Returns after kit_tray_stop */
void kit_tray_run(void (*woken)(void));
void kit_tray_wake(void);                               /* any thread */
void kit_tray_stop(void);                               /* any thread: kit_tray_run returns */
/* The process has work: the system does not throttle it meanwhile (macOS: App Nap; Windows 11: EcoQoS for a windowless
 * process). Off again when idle, so a resident process still saves power. Main thread */
void kit_tray_busy(bool busy);
/* a system alert with two buttons, over everything: true for ok (Windows: the system's own OK and Cancel) */
bool kit_tray_confirm(const char *title, const char *text, const char *ok, const char *cancel);

#ifdef __cplusplus
}
#endif
#endif
