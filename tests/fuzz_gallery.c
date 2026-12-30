/* The gallery driven by random input for many frames (docs: ycode's docs/design/libs/ykit-gallery.md KG5): pointer
 * moves, presses, drags and scrolls, keys and text (multi-byte, emoji, CJK), pastes, the window resized, and every so
 * often another page, language (the pseudo ones too), theme or host. What it looks for is a crash or a sanitizer's
 * report: run it in a build with ASan and UBSan. Not a parser fuzzer (no corpus): the interaction state machines.
 *   ykit_fuzz [frames] [seed]        (20000 frames, seed 12345) */
#include "../examples/gallery_ui.h"

#include <cui/cui.h>
#include <cui/cui_render.h>
#include <ykit/look.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned rng_state;
static unsigned rnd(void) { rng_state = rng_state * 1664525u + 1013904223u; return rng_state >> 8; }
static float frand(float lo, float hi) { return lo + (hi - lo) * (float)(rnd() % 10000) / 10000.0f; }

static char clip[256] = "pasted \xc3\xa9\xe2\x82\xac \xe4\xb8\xad\xe6\x96\x87";
static void set_clip(void *u, const char *s) { (void)u; snprintf(clip, sizeof clip, "%s", s ? s : ""); }
static const char *get_clip(void *u) { (void)u; return clip; }

int main(int argc, char **argv) {
    int frames = argc > 1 ? atoi(argv[1]) : 20000;
    rng_state = argc > 2 ? (unsigned)atoi(argv[2]) : 12345u;
    cui_sw_renderer *sw = cui_sw_create();
    cui_ctx *ui = cui_create(&(cui_ctx_desc){ .renderer = cui_sw_iface(sw) });
    cui_set_platform(ui, &(cui_platform_iface){ .set_clipboard = set_clip, .get_clipboard = get_clip });
    static gallery g;
    gallery_init(&g);
    gallery_setup(ui, &g);
    float W = 1100, H = 760;
    cui_set_viewport(ui, W, H, 1);
    static const char *texts[] = { "a", "Hello", " ", "@", "/", "\xc3\xa9", "\xe2\x82\xac", "\xf0\x9f\x98\x80", "1234", "\t",
                                   "\xe6\x97\xa5\xe6\x9c\xac", "\xd8\xb3\xd9\x84\xd8\xa7\xd9\x85", "\xe2\x80\x8f", "\xcc\x81" };
    static const cui_key keys[] = { CUI_KEY_TAB, CUI_KEY_ENTER, CUI_KEY_ESCAPE, CUI_KEY_BACKSPACE, CUI_KEY_DELETE, CUI_KEY_SPACE,
                                    CUI_KEY_LEFT, CUI_KEY_RIGHT, CUI_KEY_UP, CUI_KEY_DOWN, CUI_KEY_HOME, CUI_KEY_END,
                                    CUI_KEY_PAGE_UP, CUI_KEY_PAGE_DOWN, CUI_KEY_A, CUI_KEY_C, CUI_KEY_V, CUI_KEY_X, CUI_KEY_Z };
    int switches = 0;
    for (int f = 0; f < frames; f++) {
        if (f % 400 == 0) {   /* another page, and now and then another language, theme or host */
            g.page = (int)(rnd() % GP_COUNT);
            if (rnd() % 3 == 0) g.lang = (int)(rnd() % (unsigned)kit_tr_gallery.nlangs);
            if (rnd() % 4 == 0) g.dark = !g.dark;
            if (rnd() % 4 == 0) g.own_host = !g.own_host;
            if (rnd() % 5 == 0) kit_motion_enable(rnd() % 2 == 0);
            gallery_apply(ui, &g);
            switches++;
            if (getenv("YKIT_FUZZ_SAY")) fprintf(stderr, "fuzz: frame %d, page %s, %s\n", f, gallery_page_slug(g.page), kit_tr_locale());
        }
        if (f % 997 == 0) {   /* the window resized, down to the smallest the gallery allows and below */
            W = frand(320, 1600);
            H = frand(240, 1100);
            cui_set_viewport(ui, W, H, rnd() % 4 == 0 ? 2 : 1);
        }
        int n = (int)(rnd() % 4);
        for (int e = 0; e < n; e++) {
            switch (rnd() % 11) {
            case 0: case 1: case 2: cui_input_mouse_move(ui, frand(-20, W + 20), frand(-20, H + 20)); break;
            case 3: cui_input_mouse_button(ui, (cui_mouse_button)(rnd() % 3), rnd() % 2); break;
            case 4: cui_input_scroll(ui, frand(-3, 3), frand(-8, 8)); break;
            case 5: case 6: {
                int mods = (int)(rnd() % 16);
                cui_key k = keys[rnd() % (sizeof keys / sizeof keys[0])];
                cui_input_key(ui, k, true, mods);
                cui_input_key(ui, k, false, mods);
                break;
            }
            case 7: case 8: cui_input_text(ui, texts[rnd() % (sizeof texts / sizeof texts[0])]); break;
            case 9: cui_input_mouse_leave(ui); break;
            default: g.open = (int)(rnd() % (GO_PICK_DIALOG + 1)); g.opened_page = -1; break;   /* a state the pictures open */
            }
        }
        cui_begin_frame(ui, 1.0f / 60.0f);
        gallery_frame(ui, &g);
        cui_end_frame(ui);
        if (f % 50 == 0) {   /* drawn now and then, the software renderer's path too */
            const cui_draw_data *dd = cui_get_draw_data(ui);
            if (dd->width_px > 0 && dd->height_px > 0) {
                unsigned char *px = malloc((size_t)dd->width_px * (size_t)dd->height_px * 4);
                if (px) { cui_sw_render(sw, dd, px, dd->width_px, dd->height_px, dd->width_px * 4, CUI_SW_RGBA); free(px); }
            }
        }
    }
    cui_destroy(ui);
    cui_sw_destroy(sw);
    printf("ok: %d frames, %d switches of page, language, theme or host\n", frames, switches);
    return 0;
}
