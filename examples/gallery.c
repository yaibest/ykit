/* YKit's gallery, the interactive program: every part of the kit, its languages, themes and words from either host.
 *   ykit_gallery [language tag]      (the system's language when there is one the gallery has: LANG, else en-US) */
#include "gallery_ui.h"

#include <cui/cui_app.h>
#include <stdlib.h>

static gallery g;

static void frame(cui_ctx *ui, void *user) {
    static bool ready;
    (void)user;
    if (!ready) { gallery_setup(ui, &g); ready = true; }
    gallery_frame(ui, &g);
}

int main(int argc, char **argv) {
    gallery_init(&g);
    const char *tags[16];
    int n = kit_tr_gallery.nlangs < 16 ? kit_tr_gallery.nlangs : 16;
    for (int i = 0; i < n; i++) tags[i] = kit_tr_gallery.langs[i].tag;
    int lang = kit_tr_match(argc > 1 ? argv[1] : getenv("LANG"), tags, n);
    g.lang = lang < 0 ? 0 : lang;
    return cui_app_run(&(cui_app_desc){ .title = "YKit Gallery", .width = 1240, .height = 820, .min_width = 600, .min_height = 400 }, frame, NULL);
}
