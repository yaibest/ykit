/* YKit with more than one cui_ctx, one after another (a test's pictures) or side by side (windows): the stroke icons'
 * masks are textures of the context that made them (icons.c). Until 2026-12-22 the cache was shared, and a second
 * context drew the first one's textures (solid boxes on the software renderer). */
#include <ykit/look.h>
#include <cui/cui.h>
#include <cui/cui_render.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fails;
#define CHECK(c) do { if (!(c)) { fails++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

static void paint(cui_ctx *ui, cui_rect r, void *user) {
    (void)user;
    kit_icon_check(ui, r.x + 16, r.y + 16, 12, (cui_color){ 255, 255, 255, 255 });
    kit_icon_gear(ui, r.x + 48, r.y + 16, (cui_color){ 255, 255, 255, 255 });
}

/* the picture of one frame of a context of its own: w x h at 2x */
static unsigned char *picture(int *bytes, cui_ctx **keep, cui_sw_renderer **keep_sw) {
    cui_sw_renderer *sw = cui_sw_create();
    cui_ctx *ui = cui_create(&(cui_ctx_desc){ .renderer = cui_sw_iface(sw), .theme = CUI_THEME_DARK });
    kit_look_install(ui);
    cui_set_viewport(ui, 64, 32, 2);
    for (int f = 0; f < 2; f++) {
        cui_begin_frame(ui, 1.0f / 60.0f);
        cui_canvas(ui, "icons", CUI_PX(64), CUI_PX(32), paint, NULL, 0);
        cui_end_frame(ui);
    }
    const cui_draw_data *dd = cui_get_draw_data(ui);
    int w = dd->width_px, h = dd->height_px;
    unsigned char *px = calloc((size_t)w * (size_t)h, 4);
    if (!px) abort();
    cui_sw_render(sw, dd, px, w, h, w * 4, CUI_SW_RGBA);
    *bytes = w * h * 4;
    if (keep) { *keep = ui; *keep_sw = sw; }   /* (freed by the caller: LeakSanitizer on Linux counts them) */
    else { cui_destroy(ui); cui_sw_destroy(sw); }
    return px;
}

int main(void) {
    int n1, n2, n3;
    unsigned char *a = picture(&n1, NULL, NULL);   /* a context, gone */
    unsigned char *b = picture(&n2, NULL, NULL);   /* the next one (likely at the same address) */
    cui_ctx *alive = NULL;
    cui_sw_renderer *alive_sw = NULL;
    unsigned char *c = picture(&n3, &alive, &alive_sw);   /* one more, kept alive */
    unsigned char *d;
    int n4;
    d = picture(&n4, NULL, NULL);                  /* drawn while another context is alive */
    CHECK(n1 == n2 && n2 == n3 && n3 == n4);
    CHECK(!memcmp(a, b, (size_t)n1));
    CHECK(!memcmp(a, c, (size_t)n1));
    CHECK(!memcmp(a, d, (size_t)n1));
    int lit = 0, partly = 0;   /* the icons are lines: some pixels lit, some only partly (antialiased), most dark */
    for (int i = 0; i < n1; i += 4) { if (a[i] > 200) lit++; else if (a[i] > 40) partly++; }
    CHECK(lit > 10 && partly > 10 && lit < n1 / 4 / 4);
    printf("%s: contexts (%d lit, %d partly lit pixels)\n", fails ? "FAIL" : "ok", lit, partly);
    free(a); free(b); free(c); free(d);
    cui_destroy(alive);
    cui_sw_destroy(alive_sw);
    return fails ? 1 : 0;
}
