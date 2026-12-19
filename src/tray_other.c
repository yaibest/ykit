/* cuikit/tray.h where there is no tray (Linux until StatusNotifierItem): none. */
#if !defined(__APPLE__) && !defined(_WIN32)
#include "cuikit/tray.h"
#include <stddef.h>

bool kit_tray_init(const kit_tray_desc *desc) { (void)desc; return false; }
void kit_tray_on_reopen(void (*reopened)(void)) { (void)reopened; }
void kit_tray_menu(const kit_tray_item *items, int n) { (void)items; (void)n; }
void kit_tray_state(int state) { (void)state; }
void kit_tray_show(bool shown) { (void)shown; }
bool kit_tray_available(void) { return false; }
void kit_tray_close(void) {}
void kit_tray_run(void (*woken)(void)) { (void)woken; }
void kit_tray_wake(void) {}
void kit_tray_stop(void) {}
void kit_tray_busy(bool busy) { (void)busy; }
bool kit_tray_confirm(const char *title, const char *text, const char *ok, const char *cancel) {
    (void)title; (void)text; (void)ok; (void)cancel;
    return true;
}
#endif
