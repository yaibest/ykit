#define _POSIX_C_SOURCE 200809L   /* (nanosleep) */
/* The gallery's pages pictured headless with CUI's software renderer (docs: ycode's docs/design/libs/ykit-gallery.md
 * KG4): every page in Night and Day, with YKit's words and the gallery's, at two sizes, in English; every page in the
 * other languages (Chinese, Japanese and the pseudo ones) once; the open states (menus, dialogs, popovers, the
 * composer's lists) at the sizes that matter, and the long pages whole (a tall picture). Animations off, the pointer
 * away, a fixed number of frames of 1/60 s: the same each time.
 * tools/shot-diff.sh compares two runs byte for byte.
 *   ykit_shots <folder> [filter]     (filter: only pictures whose name has it) */
#include "../examples/gallery_ui.h"

#include <cui/cui.h>
#include <cui/cui_render.h>
#include <ykit/look.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define FRAMES 30   /* frames run before the picture: popovers placed, skeletons shown, folds still */

static const char *out_dir, *filter;
static int written, failed;

static double now_ms(void) { return (double)clock() * 1000.0 / CLOCKS_PER_SEC; }

#ifdef _WIN32
#include <windows.h>
static void nap_ms(int ms) { Sleep((DWORD)ms); }
#else
static void nap_ms(int ms) { struct timespec t = { 0, ms * 1000000L }; nanosleep(&t, NULL); }
#endif

static void shoot(const char *name, int page, bool dark, bool own_host, const char *lang, float w, float h, int open) {
    if (filter && !strstr(name, filter)) return;
    double t0 = now_ms();
    cui_sw_renderer *sw = cui_sw_create();
    cui_ctx *ui = cui_create(&(cui_ctx_desc){ .renderer = cui_sw_iface(sw), .theme = dark ? CUI_THEME_DARK : CUI_THEME_LIGHT });
    cui_set_viewport(ui, w, h, 2);
    static gallery g;
    gallery_init(&g);
    g.page = page;
    g.dark = dark;
    g.own_host = own_host;
    g.lang = gallery_lang_find(lang);
    g.open = open;
    gallery_setup(ui, &g);
    kit_motion_enable(false);
    cui_input_mouse_leave(ui);
    for (int f = 0; f < FRAMES; f++) {
        cui_begin_frame(ui, 1.0f / 60.0f);
        gallery_frame(ui, &g);
        cui_end_frame(ui);
        /* the editor's analysis (folds, guides) is a thread's: on its page, time for it between frames */
        if (page == GP_EDITOR && f < 10) nap_ms(30);
    }
    const cui_draw_data *dd = cui_get_draw_data(ui);
    int pw = dd->width_px, ph = dd->height_px, vertices = dd->vertex_count;
    unsigned char *px = malloc((size_t)pw * (size_t)ph * 4);
    char path[1024];
    snprintf(path, sizeof path, "%s/%s.png", out_dir, name);
    bool ok = px != NULL;
    if (ok) {
        cui_sw_render(sw, dd, px, pw, ph, pw * 4, CUI_SW_RGBA);
        ok = cui_write_png(path, px, pw, ph, pw * 4);
    }
    free(px);
    gallery_teardown(&g);
    cui_destroy(ui);
    cui_sw_destroy(sw);
    if (ok) written++; else failed++;
    printf("%s %s (%d vertices, %.0f ms)\n", ok ? "wrote" : "FAILED", name, vertices, now_ms() - t0);
}

int main(int argc, char **argv) {
    if (argc < 2) { fprintf(stderr, "usage: ykit_shots <folder> [filter]\n"); return 2; }
    out_dir = argv[1];
    filter = argc > 2 ? argv[2] : NULL;
    static const struct { float w, h; const char *name; } sizes[] = { { 1240, 820, "1240x820" }, { 900, 700, "900x700" } };
    char name[160];
    for (int p = 0; p < GP_COUNT; p++)
        for (int dark = 1; dark >= 0; dark--)
            for (int own = 0; own < 2; own++)
                for (int s = 0; s < 2; s++) {
                    snprintf(name, sizeof name, "%s-%s-%s-%s", gallery_page_slug(p), dark ? "night" : "day", own ? "gallery" : "kit", sizes[s].name);
                    shoot(name, p, dark, own, "en-US", sizes[s].w, sizes[s].h, GO_NONE);
                }
    static const char *const langs[] = { "zh-CN", "ja-JP", "en-XA", "ar-XB" };
    for (int p = 0; p < GP_COUNT; p++)
        for (int l = 0; l < 4; l++) {
            snprintf(name, sizeof name, "%s-%s-900x700", gallery_page_slug(p), langs[l]);
            shoot(name, p, true, true, langs[l], 900, 700, GO_NONE);
        }
    static const struct { int page, open; const char *state; float w, h; } states[] = {
        { GP_MENUS, GO_MENU, "menu", 900, 700 },
        { GP_MENUS, GO_SELECT_FIELD, "select-field", 900, 700 },
        { GP_MENUS, GO_LONG_MENU, "long-menu", 900, 700 },
        { GP_MENUS, GO_LONG_MENU, "long-menu", 600, 400 },
        { GP_OVERLAYS, GO_DIALOG, "dialog", 900, 700 },
        { GP_OVERLAYS, GO_LONG_DIALOG, "long-dialog", 900, 700 },
        { GP_OVERLAYS, GO_LONG_DIALOG, "long-dialog", 600, 400 },
        { GP_OVERLAYS, GO_MODAL, "modal", 900, 700 },
        { GP_OVERLAYS, GO_FORM_DIALOG, "form-dialog", 1240, 820 },
        { GP_OVERLAYS, GO_FORM_DIALOG, "form-dialog", 600, 400 },
        { GP_OVERLAYS, GO_PICK_DIALOG, "pick-dialog", 900, 700 },
        { GP_OVERLAYS, GO_PICK_DIALOG, "pick-dialog", 600, 400 },
        { GP_OVERLAYS, GO_MODAL, "modal", 600, 400 },
        { GP_OVERLAYS, GO_POPOVER, "popover", 900, 700 },
        { GP_OVERLAYS, GO_CONFIRM, "confirm", 900, 700 },
        { GP_CONTROLS, GO_TIME, "time", 900, 700 },
        { GP_CONTROLS, GO_DATE, "date", 900, 700 },
        { GP_CONTROLS, GO_RANGE, "range", 1240, 820 },
        /* step 4: the long pages whole (taller than a window), the composer's lists and chip menu, the stress page small */
        { GP_DATA, GO_NONE, "tall", 1240, 2200 },
        { GP_LAYOUT, GO_NONE, "tall", 1240, 1100 },
        { GP_AGENT, GO_NONE, "tall", 1240, 2200 },
        { GP_AGENT, GO_MENTIONS, "mentions", 1240, 2200 },
        { GP_AGENT, GO_COMMANDS, "commands", 1240, 2200 },
        { GP_AGENT, GO_CHIP_MENU, "chip-menu", 1240, 2200 },
        { GP_STRESS, GO_NONE, "tall", 1240, 1600 },
        { GP_STRESS, GO_NONE, "small", 600, 400 },
        { GP_STRESS, GO_BIG_SELECT, "big-select", 900, 700 },
        { GP_STRESS, GO_BIG_SELECT, "big-select", 600, 400 },
    };
    for (size_t i = 0; i < sizeof states / sizeof states[0]; i++)
        for (int l = 0; l < 2; l++) {
            const char *lang = l ? "zh-CN" : "en-US";
            snprintf(name, sizeof name, "%s-%s-%s-%.0fx%.0f", gallery_page_slug(states[i].page), states[i].state, lang, states[i].w, states[i].h);
            shoot(name, states[i].page, true, true, lang, states[i].w, states[i].h, states[i].open);
        }
    printf("%s: %d pictures written, %d failed\n", failed ? "FAIL" : "ok", written, failed);
    return failed ? 1 : 0;
}
