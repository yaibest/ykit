/* Parts driven as a person drives them, a frame at a time: the pointer and the keys go in through CUI's input. */
#include <ykit/kit.h>
#include <ykit/look.h>
#include <ykit/term.h>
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

/* ---- kit_pairs ---- */

static kit_pair_list list;
static bool pairs_wrong, any_case;
static char sep = '=';
static const char *clip_text = "";
static const char *clip_get(void *u) { (void)u; return clip_text; }
static bool no_space(const char *n) { return !strchr(n, ' '); }
static bool a_key(const char *n, const char *v) { (void)v; return strstr(n, "KEY") != NULL; }
static void pairs_page(void) {
    cui_column(ui, .pad = 20, .gap = 8, .width = CUI_FILL) kit_pairs(ui, "p", &list, .sep = sep, .valid = no_space, .secret = a_key, .any_case = any_case, .wrong = &pairs_wrong, .most = 6);
}
static cui_rect pair_at(int i, const char *what) {
    cui_push_id(ui, "p"); cui_push_id_int(ui, (int)list.v[i]->id);
    cui_rect r = cui_get_rect(ui, cui_make_id(ui, what));
    cui_pop_id(ui); cui_pop_id(ui);
    return r;
}
static bool is(int i, const char *name, const char *value) { return i < list.n && !strcmp(list.v[i]->name, name) && !strcmp(list.v[i]->value, value); }
static void paste(void) { cui_input_key(ui, CUI_KEY_V, true, CUI_MOD_PRIMARY); frame(); cui_input_key(ui, CUI_KEY_V, false, 0); cui_input_key(ui, CUI_KEY_NONE, false, 0); settle(); }

static void test_pairs(void) {
    /* the text of them */
    CHECK(kit_pairs_add_lines(&list, "# a note\r\nexport A=1\r\n\n  B = \"two words\"  \nno sign\n=nameless\nC=x=y\nD='", '=') == 5);
    CHECK(list.n == 5 && is(0, "A", "1") && is(1, "B", "two words") && is(2, "no sign", "") && is(3, "C", "x=y") && is(4, "D", "'"));
    kit_pairs_clear(&list);
    CHECK(kit_pairs_add_lines(&list, "Authorization:Bearer a:b\nX-One:  1\n#x: y", ':') == 3 && is(0, "Authorization", "Bearer a:b") && is(1, "X-One", "1") && is(2, "#x", "y"));
    kit_pairs_clear(&list);
    for (int i = 0; i < KIT_PAIRS_MAX; i++) CHECK(kit_pairs_add(&list, "N", "v") != NULL);
    CHECK(!kit_pairs_add(&list, "N", "v") && kit_pairs_add_lines(&list, "A=1", '=') == 0 && list.n == KIT_PAIRS_MAX);
    kit_pairs_clear(&list);
    static char big[3 * KIT_PAIR_VALUE];
    memset(big, 'v', sizeof big - 1);
    CHECK(kit_pairs_add(&list, big, big) && strlen(list.v[0]->value) == sizeof big - 1 && strlen(list.v[0]->name) == KIT_PAIR_NAME - 1);   /* a value is never cut */
    kit_pairs_clear(&list);
    /* typed: "NAME=" goes on to the value; Enter makes the next row */
    build = pairs_page;
    settle();
    CHECK(list.n == 1 && kit_pair_blank(list.v[0]) && !pairs_wrong);
    click(pair_at(0, "name"));
    cui_input_text(ui, "ONE"); settle();
    cui_input_text(ui, "="); settle();
    cui_input_text(ui, "1=1"); settle();
    CHECK(is(0, "ONE", "1=1"));
    key(CUI_KEY_ENTER); settle();
    CHECK(list.n == 2 && kit_pair_blank(list.v[1]));
    key(CUI_KEY_ENTER); settle();
    CHECK(list.n == 2);              /* one blank row at a time */
    cui_input_text(ui, "one"); settle();
    CHECK(is(1, "one", "") && !pairs_wrong);
    any_case = true; settle();
    CHECK(pairs_wrong);
    any_case = false; settle();
    cui_input_text(ui, " x"); settle();
    CHECK(pairs_wrong);              /* not a name */
    click(pair_at(0, "value")); settle();
    click(pair_at(1, "value")); cui_input_text(ui, "v"); settle();
    unsigned second = list.v[1]->id;
    kit_test_press("Remove", 0); settle();
    CHECK(list.n == 1 && list.v[0]->id == second && is(0, "one x", "v"));
    kit_test_press("Remove", 0); settle();
    CHECK(list.n == 1 && kit_pair_blank(list.v[0]) && !pairs_wrong);   /* a line to write in is left */
    /* lines pasted into an empty name */
    clip_text = "KEY=abc\nURL=https://a.b/c?d=e\n# no\nMORE=1\n";
    click(pair_at(0, "name")); paste();
    CHECK(list.n == 3 && is(0, "KEY", "abc") && is(1, "URL", "https://a.b/c?d=e") && is(2, "MORE", "1"));
    /* as many as there may be */
    for (int i = 0; i < 9; i++) { kit_test_press("add", 0); settle(); kit_pair *last = list.v[list.n - 1]; if (!last->name[0]) snprintf(last->name, sizeof last->name, "N%d", i); settle(); }
    CHECK(list.n == 6 && !pairs_wrong);
    kit_pairs_add(&list, "SEVENTH", "7"); settle();
    CHECK(pairs_wrong);
    kit_pairs_clear(&list);
    /* one kept: until it is typed again; renamed, its value is asked for */
    kit_pairs_add_kept(&list, "TOKEN", "...9f3a"); settle();
    CHECK(kit_pair_kept(list.v[0]) && !pairs_wrong && !list.v[0]->value[0]);
    click(pair_at(0, "name")); cui_input_text(ui, "S"); settle();
    CHECK(strlen(list.v[0]->name) == 6 && !kit_pair_kept(list.v[0]) && pairs_wrong);
    click(pair_at(0, "value")); cui_input_text(ui, "n"); settle();
    CHECK(!kit_pair_kept(list.v[0]) && !pairs_wrong && !strcmp(list.v[0]->value, "n"));
    kit_pairs_clear(&list);
    CHECK(list.n == 0 && !list.v);
}

/* ---- kit_reveal_row: a picker's list in a popover, only the rows in view built ---- */

static int picked, seen_first, seen_last;
static bool picked_moved;
static void picker_page(void) {
    if (!cui_popover_is_open(ui, "picker")) cui_popover_open(ui, "picker");
    kit_popover(ui, "picker", .placement = CUI_PLACE_BOTTOM_START, .width = 200, .anchor = (cui_rect){ 20, 20, 10, 10 }) {
        if (picked_moved) { kit_reveal_row(ui, "rows", picked, 20, 100); picked_moved = false; }
        int first, last;
        cui_virtual_list(ui, "rows", 50, 20, CUI_PX(100), &first, &last)
            for (int i = first; i < last; i++) { cui_push_id_int(ui, i); cui_canvas(ui, "row", CUI_FILL, CUI_PX(20), NULL, NULL, 0); cui_pop_id(ui); }
        float y = cui_scroll_get(ui, "rows").y;
        seen_first = (int)(y / 20 + 0.99f);
        seen_last = (int)((y + 100) / 20) - 1;
    }
}
static void pick(int row) { picked = row; picked_moved = true; settle(); }
static void test_reveal(void) {
    build = picker_page; settle();
    CHECK(seen_first == 0 && seen_last == 4);
    pick(4); CHECK(seen_first == 0);
    pick(5); CHECK(seen_first == 1 && seen_last == 5);
    pick(49); CHECK(seen_last == 49);   /* (not built when it was picked) */
    pick(46); CHECK(seen_last == 49);
    pick(44); CHECK(seen_first == 44);
    pick(0); CHECK(seen_first == 0);
}

/* a path in a text that wraps: what holds it stays as wide as it is, `.anywhere` set or not */
static float path_w, beside_x;
static void path_page(void) {
    cui_row(ui, .width = CUI_FILL) {
        cui_column(ui, .id = "path-box", .width = CUI_FILL, .align = CUI_ALIGN_STRETCH)
            kit_text(ui, "see /a/folder/whose-name/has/no/place/to/break/in/as/a/path/of/an/agent_has_that_goes_on_and_on_and_on_and_on_for_longer_than_the_window_is_wide/x.c", .fill = true);
        cui_box(ui, .id = "path-next", .width = CUI_PX(40), .height = CUI_PX(20)) {}
    }
    path_w = cui_get_rect(ui, cui_make_id(ui, "path-box")).w;
    beside_x = cui_get_rect(ui, cui_make_id(ui, "path-next")).x;
}
static void test_path(void) {
    build = path_page; settle();
    CHECK(path_w > 0 && path_w <= 560);
    CHECK(beside_x > 0 && beside_x + 40 <= 600);
}

/* a picture before and after: of one size the divider can be picked, dragged and moved with the keys; of two sizes, or one
 * there alone, they are beside each other whatever was picked */
static cui_texture tex_a, tex_b;
static kit_compare cmp;
static kit_compare_side old_side, new_side;
static bool made;            /* only the second one */
static cui_rect cmp_over, cmp_one;
static void cmp_page(void) {
    cui_box(ui, .id = "cmp-box", .width = CUI_PX(500), .height = CUI_PX(300)) { kit_image_compare(ui, "cmp", made ? NULL : &old_side, &new_side, &cmp); }
    cui_push_id(ui, "cmp");
    cmp_over = cui_get_rect(ui, cui_make_id(ui, "divider"));
    cmp_one = cui_get_rect(ui, cui_make_id(ui, "one"));
    cui_pop_id(ui);
}
static void test_compare(void) {
    unsigned char px[8 * 4 * 4];
    memset(px, 200, sizeof px);
    tex_a = cui_image_create(ui, 8, 4, px);
    tex_b = cui_image_create(ui, 4, 8, px);
    old_side = (kit_compare_side){ "Before", tex_a, 8, 4, NULL };
    new_side = (kit_compare_side){ "After", tex_a, 8, 4, NULL };
    memset(&cmp, 0, sizeof cmp);
    build = cmp_page; settle();
    CHECK(cmp.pos == 0.5f && cmp_over.w == 0);
    cmp.mode = KIT_COMPARE_DIVIDER; settle();
    CHECK(cmp_over.w == 200 && cmp_over.h == 100);   /* (a small picture: LEAST) */
    cui_input_mouse_move(ui, cmp_over.x + 100, cmp_over.y + 50); settle();
    cui_input_mouse_button(ui, CUI_MOUSE_LEFT, true); settle();
    cui_input_mouse_move(ui, cmp_over.x + 150, cmp_over.y + 50); settle();
    cui_input_mouse_button(ui, CUI_MOUSE_LEFT, false); settle();
    CHECK(cmp.pos > 0.74f && cmp.pos < 0.76f);
    new_side.tex = tex_b; new_side.w = 4; new_side.h = 8;
    cmp_over = (cui_rect){ 0 }; settle(); settle();
    CHECK(cmp.mode == KIT_COMPARE_DIVIDER);
    old_side = (kit_compare_side){ "Before", 0, 0, 0, "not one" }; settle();
    made = true; settle();
    CHECK(cmp_one.w == 500 && cmp_one.h > 200);
    made = false;
    cui_image_destroy(ui, tex_a);
    cui_image_destroy(ui, tex_b);
}

/* commits: the list no higher than asked, a click opens a row and lights it, the arrows then Enter too; names made short */
static int commit_picked, commit_opened;
static cui_rect commits_at;
static void commits_page(void) {
    static kit_commit c[30];
    for (int i = 0; i < 30; i++) c[i] = (kit_commit){ "abcdef123456", "A change", "Ada", "12-28 10:40", i ? NULL : "main", { i + 1 < 30 ? i + 1 : -1, i == 0 ? 2 : -1 } };
    cui_box(ui, .width = CUI_PX(600)) {
        const int o = kit_commit_graph(ui, "commits", c, 30, &commit_picked, 200);
        if (o >= 0) commit_opened = o;
        commits_at = cui_get_rect(ui, cui_make_id(ui, "commits"));
        if (kit_commit_graph(ui, "none", NULL, 0, &commit_picked, 200) >= 0) commit_opened = 99;
    }
}
static void test_commits(void) {
    commit_picked = commit_opened = -1;
    build = commits_page; settle();
    CHECK(commits_at.h == 200 && commit_opened == -1);
    cui_input_mouse_move(ui, commits_at.x + 300, commits_at.y + 45); settle();
    cui_input_mouse_button(ui, CUI_MOUSE_LEFT, true); settle();
    cui_input_mouse_button(ui, CUI_MOUSE_LEFT, false); settle();
    CHECK(commit_picked == 1 && commit_opened == 1);
    cui_input_key(ui, CUI_KEY_DOWN, true, 0); settle();
    cui_input_key(ui, CUI_KEY_DOWN, false, 0); settle();
    CHECK(commit_picked == 2 && commit_opened == 1);
    cui_input_key(ui, CUI_KEY_ENTER, true, 0); settle();
    cui_input_key(ui, CUI_KEY_ENTER, false, 0); settle();
    CHECK(commit_opened == 2);

    char s[200];
    kit_commit_refs(s, sizeof s, "main, origin/main, tag: v1.2, a, b", 2);
    CHECK(!strcmp(s, "main, origin/main, +3"));
    kit_commit_refs(s, sizeof s, "main", 2);
    CHECK(!strcmp(s, "main"));
    kit_commit_refs(s, sizeof s, NULL, 2);
    CHECK(!s[0]);
    kit_commit_refs(s, sizeof s, "feature/a-very-long-name-of-a-branch", 2);
    CHECK(!strcmp(s, "feature/a-very-long-name\xe2\x80\xa6"));
    kit_commit_refs(s, sizeof s, "\xe5\x88\x86\xe6\x94\xaf", 2);
    CHECK(!strcmp(s, "\xe5\x88\x86\xe6\x94\xaf"));
    char tiny[8];
    kit_commit_refs(tiny, sizeof tiny, "a-long-name, b", 2);
    CHECK(strlen(tiny) < sizeof tiny);
}

/* bytes in hex: fills its box, a click selects one byte, all of them with the key, none at all is nothing */
static cui_hex_selection hex_sel;
static size_t hex_n;
static cui_rect hex_at;
static void hex_page(void) {
    static unsigned char b[1000];
    cui_box(ui, .width = CUI_PX(600), .height = CUI_PX(200)) {
        hex_n = kit_hex(ui, "hex", b, sizeof b, &hex_sel);
        hex_at = cui_get_rect(ui, cui_make_id(ui, "hex"));
        CHECK(kit_hex(ui, "no-bytes", NULL, 0, NULL) == 0);
    }
}
static void test_hex(void) {
    build = hex_page; settle();
    CHECK(hex_at.h == 200 && hex_n == 0);
    cui_input_mouse_move(ui, hex_at.x + hex_at.w / 3, hex_at.y + 60); settle();
    cui_input_mouse_button(ui, CUI_MOUSE_LEFT, true); settle();
    cui_input_mouse_button(ui, CUI_MOUSE_LEFT, false); settle();
    CHECK(hex_n == 1 && hex_sel.start > 0);
}

/* where a web address is in a terminal's text (ykit/term.h) */
static void test_urls(void) {
    static const struct { const char *text, *at, *want; } L[] = {   /* (at: where the pointer is, the first place of it) */
        { "  Local:   http://localhost:3000/", "local", "http://localhost:3000/" },
        { "open http://localhost:3000.", "3000", "http://localhost:3000" },
        { "\xef\xbc\x88http://127.0.0.1:8080/a?b=c&d=%20#e\xef\xbc\x8c\xe6\x89\x93\xe5\xbc\x80", "127", "http://127.0.0.1:8080/a?b=c&d=%20#e" },
        { "(see https://a.b/w_(x))", "a.b", "https://a.b/w_(x)" },
        { "**https://a.b/c**", "a.b", "https://a.b/c" },
        { "[x](http://[::1]:5173/)", "::1", "http://[::1]:5173/" },
        { "http://a/?u=https://b/", "b/", "http://a/?u=https://b/" },
        { "HTTPS://A.B", "A.B", "HTTPS://A.B" },
        { "url:http://a", "http", "http://a" },
        { "xhttp://a", "a", NULL }, { "http://", "http", NULL }, { "http://.", "http", NULL }, { "localhost:3000", "3000", NULL },
        { "file:///etc/passwd", "etc", NULL }, { "http://a b", "b", NULL }, { "\"http://a\"", "\"", NULL }, { "end http://a.", ".", NULL },
    };
    for (size_t i = 0; i < sizeof L / sizeof *L; i++) {
        const char *at = strstr(L[i].text, L[i].at);
        int from = 0, to = 0;
        bool r = kit_term_url_at(L[i].text, (int)strlen(L[i].text), (int)(at - L[i].text), &from, &to);
        CHECK(L[i].want ? r && to - from == (int)strlen(L[i].want) && !memcmp(L[i].text + from, L[i].want, (size_t)(to - from)) : !r);
    }
}

/* ---- a dialog's block left by a return: the frames after it as if it had not been ---- */

static bool dialog_open = true, leaves;
static cui_rect in_it;   /* (asked where it is built: under the dialog's own ids) */

static void dialog_page(void) {
    kit_dialog(ui, "Left", &dialog_open, .size = KIT_DIALOG_FORM) {
        cui_box(ui, .id = "in-it", .width = CUI_FILL, .height = CUI_PX(20)) {}
        in_it = cui_get_rect(ui, cui_make_id(ui, "in-it"));
        if (leaves) return;
        kit_dialog_footer(ui) kit_button(ui, "ok", "OK", KIT_BUTTON_PRIMARY, true);
    }
}

static void test_left_dialog(void) {
    build = dialog_page;
    settle();
    cui_rect before = in_it;
    CHECK(before.w > 0);
    leaves = true;
    settle();
    leaves = false;
    settle();
    cui_rect after = in_it;
    CHECK(after.w == before.w && after.x == before.x);   /* (its sides' padding is still there) */
    dialog_open = false;
    settle();
}

int main(void) {
    cui_sw_renderer *sw = cui_sw_create();
    ui = cui_create(&(cui_ctx_desc){ .renderer = cui_sw_iface(sw) });
    kit_look_install(ui);
    cui_set_viewport(ui, 600, 400, 1);
    cui_input_focus(ui, true);
    test_confirm();
    test_when();
    test_left_dialog();
    cui_set_platform(ui, &(cui_platform_iface){ .get_clipboard = clip_get });
    test_pairs();
    test_reveal();
    test_path();
    test_compare();
    test_commits();
    test_hex();
    test_urls();
    cui_destroy(ui);
    cui_sw_destroy(sw);
    printf("%s: controls\n", fails ? "FAIL" : "ok");
    return fails != 0;
}
