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

/* ---- a time, a date, the days ---- */

static int minutes = 9 * 60;
static cui_date date = { 2026, 12, 31 };
static bool wrong;
static unsigned days = 1u << 1;

static void when_page(void) {
    cui_column(ui, .pad = 20, .gap = 8, .width = CUI_FILL) {
        cui_box(ui, .width = CUI_PX(KIT_TIME_FIELD_W)) { kit_time_field(ui, "time", &minutes); }
        cui_box(ui, .width = CUI_PX(180)) { kit_date_field(ui, "date", &date, .wrong = &wrong); }
        kit_weekdays(ui, "days", &days);
    }
}
static cui_rect in(const char *scope, const char *id) { cui_push_id(ui, scope); cui_rect r = cui_get_rect(ui, cui_make_id(ui, id)); cui_pop_id(ui); return r; }
static void retype(const char *scope, const char *text) {   /* the field's text replaced, the keyboard still in it */
    click(in(scope, "text"));
    CHECK(cui_wants_keyboard(ui));
    cui_input_key(ui, CUI_KEY_A, true, CUI_MOD_PRIMARY); frame(); cui_input_key(ui, CUI_KEY_A, false, 0);
    key(CUI_KEY_BACKSPACE);
    cui_input_text(ui, text); frame(); frame();
}
static void leave(void) { cui_input_mouse_move(ui, 580, 380); frame(); cui_input_mouse_button(ui, CUI_MOUSE_LEFT, true); frame(); cui_input_mouse_button(ui, CUI_MOUSE_LEFT, false); settle(); }
static bool at_time(const char *s, int want) { int m = -2; bool ok = kit_time_parse(s, &m); return want < 0 ? !ok : ok && m == want; }
static bool on(const char *s, int y, int m, int d) {
    cui_date r = { 0, 0, 0 };
    bool ok = kit_date_parse(s, (cui_date){ 2026, 12, 28 }, &r);
    return y ? ok && r.year == y && r.month == m && r.day == d : !ok;
}

static void test_when(void) {
    CHECK(at_time("9", 540) && at_time("9:30", 570) && at_time("930", 570) && at_time("0930", 570) && at_time(" 21.05 ", 1265) && at_time("9:5", 545));
    CHECK(at_time("9 pm", 1260) && at_time("12am", 0) && at_time("12:15 PM", 735) && at_time("9\xef\xbc\x9a""30", 570) && at_time("0:00", 0) && at_time("2359", 1439));
    CHECK(at_time("", -1) && at_time("24:00", -1) && at_time("9:60", -1) && at_time("abc", -1) && at_time("-1", -1) && at_time("13pm", -1) && at_time("1:2:3", -1) && at_time("99999999999999", -1));
    CHECK(on("2026-12-31", 2026, 12, 31) && on("26/1/2", 2026, 1, 2) && on("20270228", 2027, 2, 28) && on("12-31", 2026, 12, 31) && on("1-5", 2027, 1, 5) && on("12-28", 2026, 12, 28));
    CHECK(on("2028-02-29", 2028, 2, 29) && on("2026\xe5\xb9\xb4""12\xe6\x9c\x88""3\xe6\x97\xa5", 2026, 12, 3));
    CHECK(on("2027-02-29", 0, 0, 0) && on("2026-13-01", 0, 0, 0) && on("2026-4-31", 0, 0, 0) && on("soon", 0, 0, 0) && on("", 0, 0, 0) && on("5", 0, 0, 0) && on("1-2-3-4", 0, 0, 0));
    build = when_page;
    settle();
    retype("time", "745");
    CHECK(minutes == 465);
    leave();
    CHECK(minutes == 465);
    retype("time", "77:00");
    CHECK(minutes == -1);
    leave();
    CHECK(minutes == -1);            /* (what is typed stays, in the error's frame) */
    minutes = 600; settle();         /* the caller's: written over it */
    CHECK(minutes == 600);
    cui_popover_open(ui, "time-pop"); settle();
    cui_push_id_int(ui, (int)cui_make_id(ui, "time-pop")); cui_push_id(ui, "h"); cui_push_id_int(ui, 14);
    cui_rect hour = cui_get_rect(ui, cui_make_id(ui, "c"));
    cui_pop_id(ui); cui_pop_id(ui); cui_push_id(ui, "m"); cui_push_id_int(ui, 7);
    cui_rect minute = cui_get_rect(ui, cui_make_id(ui, "c"));
    cui_pop_id(ui); cui_pop_id(ui); cui_pop_id(ui);
    click(hour);
    CHECK(minutes == 14 * 60 && cui_popover_is_open(ui, "time-pop"));
    click(minute); settle();
    CHECK(minutes == 14 * 60 + 35 && !cui_popover_is_open(ui, "time-pop"));
    CHECK(!wrong);
    retype("date", "2027-1-9");
    CHECK(date.year == 2027 && date.month == 1 && date.day == 9 && !wrong);
    retype("date", "2027-2-30");
    CHECK(date.year == 0 && wrong);
    retype("date", ""); leave();
    CHECK(date.year == 0 && !wrong);
    cui_push_id(ui, "days"); cui_push_id_int(ui, 6);
    cui_rect sunday = cui_get_rect(ui, cui_make_id(ui, "d"));
    cui_pop_id(ui); cui_pop_id(ui);
    click(sunday);
    CHECK(days == ((1u << 1) | 1u));
    click(sunday);
    CHECK(days == 1u << 1);
}

int main(void) {
    cui_sw_renderer *sw = cui_sw_create();
    ui = cui_create(&(cui_ctx_desc){ .renderer = cui_sw_iface(sw) });
    kit_look_install(ui);
    cui_set_viewport(ui, 600, 400, 1);
    cui_input_focus(ui, true);
    test_confirm();
    test_when();
    cui_destroy(ui);
    cui_sw_destroy(sw);
    printf("%s: controls\n", fails ? "FAIL" : "ok");
    return fails != 0;
}
