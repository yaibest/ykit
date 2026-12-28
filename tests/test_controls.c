/* Parts driven as a person drives them, a frame at a time: the pointer and the keys go in through CUI's input. */
#include <ykit/kit.h>
#include <ykit/look.h>
#include <cui/cui.h>
#include <cui/cui_render.h>
#include <stdio.h>
#include <string.h>

static int fails;
#define CHECK(c) do { if (!(c)) { fails++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

static cui_ctx *ui;
static void (*build)(void);

static void frame(void) { cui_begin_frame(ui, 1.0f / 60); build(); cui_end_frame(ui); }
static void settle(void) { for (int i = 0; i < 30; i++) frame(); }
static cui_rect at(const char *scope, const char *id) {
    if (scope) cui_push_id_int(ui, (int)cui_make_id(ui, scope));   /* (a popover's content, under its id: cui__popup_begin) */
    cui_rect r = cui_get_rect(ui, cui_make_id(ui, id));
    if (scope) cui_pop_id(ui);
    return r;
}
static void click(cui_rect r) {
    CHECK(r.w > 0);
    cui_input_mouse_move(ui, r.x + r.w / 2, r.y + r.h / 2); frame();
    cui_input_mouse_button(ui, CUI_MOUSE_LEFT, true); frame();
    cui_input_mouse_button(ui, CUI_MOUSE_LEFT, false); frame();
}
static void key(cui_key k) { cui_input_key(ui, k, true, 0); frame(); cui_input_key(ui, k, false, 0); frame(); }

/* ---- kit_confirm ---- */

static int answered;
static bool open_now;   /* the button pressed with the keyboard */
static char field[32];
static const char *asked = "Delete one?";

static void ask_page(void) {
    cui_column(ui, .pad = 20, .gap = 8, .width = CUI_FILL) {
        kit_input(ui, "field", field, sizeof field, .framed = true);
        if (kit_link(ui, "delete", "Delete") || open_now) { cui_popover_open(ui, "ask"); open_now = false; }
        if (kit_confirm(ui, "ask", .title = asked, .description = "It is gone then.", .action = "Delete")) answered++;
        kit_text(ui, "below");
    }
}

static void test_confirm(void) {
    build = ask_page;
    settle();
    key(CUI_KEY_ENTER);
    CHECK(answered == 0);                               /* closed: Enter is nobody's */
    click(at(NULL, "delete")); settle();
    CHECK(cui_popover_is_open(ui, "ask") && answered == 0);
    click(at("ask", "kit-no")); settle();
    CHECK(!cui_popover_is_open(ui, "ask") && answered == 0);
    click(at(NULL, "delete")); settle();
    click(at("ask", "kit-yes")); settle();
    CHECK(!cui_popover_is_open(ui, "ask") && answered == 1);   /* once */
    click(at(NULL, "delete")); settle();
    key(CUI_KEY_ESCAPE); settle();
    CHECK(!cui_popover_is_open(ui, "ask") && answered == 1);
    click(at(NULL, "delete")); settle();
    key(CUI_KEY_ENTER); settle();
    CHECK(!cui_popover_is_open(ui, "ask") && answered == 2);
    /* opened by an Enter that stays down and repeats: it does not answer, the next one does */
    open_now = true;
    cui_input_key(ui, CUI_KEY_ENTER, true, 0); frame();
    for (int i = 0; i < 20; i++) { cui_input_key(ui, CUI_KEY_ENTER, true, 0); frame(); }
    CHECK(cui_popover_is_open(ui, "ask") && answered == 2);
    cui_input_key(ui, CUI_KEY_ENTER, false, 0); frame(); frame();
    key(CUI_KEY_ENTER); settle();
    CHECK(answered == 3);
    /* the pointer came from a text field: the click takes the keyboard from it, so Enter answers */
    click(at(NULL, "field")); settle();
    CHECK(cui_wants_keyboard(ui));
    click(at(NULL, "delete")); settle();
    CHECK(cui_popover_is_open(ui, "ask"));
    key(CUI_KEY_ENTER); settle();
    CHECK(answered == 4);
    /* the row under it became another thing's: it closes, and nothing is answered */
    click(at(NULL, "delete")); settle();
    asked = "Delete two?";
    key(CUI_KEY_ENTER); settle();
    CHECK(!cui_popover_is_open(ui, "ask") && answered == 4);
    /* a press elsewhere: no */
    click(at(NULL, "delete")); settle();
    cui_input_mouse_move(ui, 580, 380); frame();
    cui_input_mouse_button(ui, CUI_MOUSE_LEFT, true); frame();
    cui_input_mouse_button(ui, CUI_MOUSE_LEFT, false); settle();
    CHECK(!cui_popover_is_open(ui, "ask") && answered == 4);
}

int main(void) {
    cui_sw_renderer *sw = cui_sw_create();
    ui = cui_create(&(cui_ctx_desc){ .renderer = cui_sw_iface(sw) });
    kit_look_install(ui);
    cui_set_viewport(ui, 600, 400, 1);
    cui_input_focus(ui, true);
    test_confirm();
    cui_destroy(ui);
    cui_sw_destroy(sw);
    printf("%s: controls\n", fails ? "FAIL" : "ok");
    return fails != 0;
}
