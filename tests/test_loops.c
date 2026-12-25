/* Loops (look.h): with the window in front they move and ask for at most 30 frames a second, seen beside the one with the
 * focus for at most 15; with nobody seeing it, or the Animations setting off, they ask for none, stand where they were,
 * and go on from there. */
#include <ykit/kit.h>
#include <ykit/look.h>
#include <cui/cui.h>
#include <cui/cui_render.h>
#include <stdio.h>

static int fails;
#define CHECK(c) do { if (!(c)) { fails++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

static double at;       /* the loops' clock in the last frame */
static float wake;      /* when the next frame was asked for, < 0 never */

static void frame(cui_ctx *ui, float dt) {
    cui_begin_frame(ui, dt);
    at = kit_anim_time(ui);
    kit_loader(ui, KIT_LOADER_ORBIT, 14);
    kit_shimmer(ui, "Working on it");
    kit_glow(ui, "glow", 1, 8) { cui_text(ui, "in it"); }
    kit_skeleton(ui, "skel", 2, 20, 0, -10);
    cui_end_frame(ui);
    wake = cui_next_wakeup(ui);
}

int main(void) {
    cui_sw_renderer *sw = cui_sw_create();
    cui_ctx *ui = cui_create(&(cui_ctx_desc){ .renderer = cui_sw_iface(sw) });
    kit_look_install(ui);
    cui_set_viewport(ui, 300, 200, 1);
    cui_input_focus(ui, true);
    for (int i = 0; i < 90; i++) frame(ui, 1.0f / 30);   /* (what comes in at the start is over) */
    double before = at;
    frame(ui, 1.0f / 30);
    CHECK(at > before + 0.03 && at < before + 0.04);
    CHECK(wake > 0.03f && wake < 0.04f);

    cui_input_focus(ui, false);   /* another window beside it: they go on, seldomer */
    before = at;
    frame(ui, 1.0f / 15);
    CHECK(at > before + 0.06 && at < before + 0.07);
    CHECK(wake > 0.06f && wake < 0.07f);

    cui_input_visible(ui, false);   /* covered, minimized */
    double away = at;
    frame(ui, 1);
    CHECK(at == away && wake < 0);
    frame(ui, 60);
    CHECK(at == away && wake < 0);
    cui_input_focus(ui, true);
    frame(ui, 5);
    CHECK(at == away && wake > 0);   /* the first frame back: the one it stood at */
    frame(ui, 1.0f / 30);
    CHECK(at > away && at < away + 0.04);

    kit_motion_enable(false);
    double off = at;
    frame(ui, 1);
    CHECK(at == off && wake < 0 && !kit_anim_on(ui));
    kit_motion_enable(true);
    frame(ui, 1.0f / 30);
    frame(ui, 1.0f / 30);
    CHECK(at > off);
    printf("%s: loops\n", fails ? "FAIL" : "ok");
    cui_destroy(ui);
    cui_sw_destroy(sw);
    return fails ? 1 : 0;
}
