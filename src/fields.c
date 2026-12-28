/* Fields for a time, a date and the days of a week (kit.h): typed or picked. What is typed is read leniently and written
 * back in one form when the keyboard leaves the field. */
#include "ykit/kit.h"
#include "kit_internal.h"
#include "i18n/kit_tr_ids.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define FIELD_H 34.0f        /* a framed input's height (a dialog's form) */
#define CELL_W 36.0f         /* an hour, a minute, in the time's panel */
#define CELL_H 28.0f
#define DAY_D 28.0f          /* a day's toggle, across */

/* ---- reading ---- */

/* the numbers in s, up to most, whatever stands between them (":", "-", "年"); digits: each one's count. -1: a letter among them */
static int numbers(const char *s, int *v, int *digits, int most) {
    int n = 0;
    for (const unsigned char *c = (const unsigned char *)s; *c;) {
        if (*c >= '0' && *c <= '9') {
            if (n == most) return -1;
            int x = 0, d = 0;
            for (; *c >= '0' && *c <= '9'; c++, d++) if (d < 9) x = x * 10 + (*c - '0');
            v[n] = x; digits[n++] = d;
        } else if ((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z')) return -1;
        else c++;
    }
    return n;
}

bool kit_time_parse(const char *s, int *minutes) {
    char t[32];
    kit__snprintf(t, sizeof t, "%s", s ? s : "");
    size_t n = strlen(t);
    while (n && t[n - 1] == ' ') t[--n] = 0;
    int half = 0;   /* "9 pm", "9:30am" */
    if (n >= 2 && (t[n - 1] == 'm' || t[n - 1] == 'M') && strchr("aApP", t[n - 2])) { half = t[n - 2] == 'a' || t[n - 2] == 'A' ? 1 : 2; t[n - 2] = 0; }
    int v[2], d[2], k = numbers(t, v, d, 2), h, m = 0;
    if (strchr(t, '-') || k < 1) return false;
    h = v[0];
    if (k == 2) { m = v[1]; if (d[1] > 2 || d[0] > 2) return false; }
    else if (d[0] == 3 || d[0] == 4) { m = h % 100; h /= 100; }   /* 930, 0930 */
    else if (d[0] > 4) return false;
    if (half) { if (h < 1 || h > 12) return false; h = h % 12 + (half == 2 ? 12 : 0); }
    if (h > 23 || m > 59) return false;
    *minutes = h * 60 + m;
    return true;
}

static int month_days(int y, int m) {
    static const int D[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    return m == 2 && (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0)) ? 29 : D[m - 1];
}

bool kit_date_parse(const char *s, cui_date today, cui_date *out) {
    int v[3], d[3], k = numbers(s ? s : "", v, d, 3);
    cui_date r;
    if (k == 3) r = (cui_date){ d[0] <= 2 ? 2000 + v[0] : v[0], v[1], v[2] };
    else if (k == 1 && d[0] == 8) r = (cui_date){ v[0] / 10000, v[0] / 100 % 100, v[0] % 100 };
    else if (k == 2) {   /* no year: the next one there is */
        r = (cui_date){ today.year, v[0], v[1] };
        if (r.month < today.month || (r.month == today.month && r.day < today.day)) r.year++;
    } else return false;
    if (r.year < 1970 || r.year > 9998 || r.month < 1 || r.month > 12 || r.day < 1 || r.day > month_days(r.year, r.month)) return false;
    *out = r;
    return true;
}

static int weekday_of(cui_date d) {   /* Monday 0 */
    static const int T[12] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    int y = d.year - (d.month < 3);
    return (y + y / 4 - y / 100 + y / 400 + T[d.month - 1] + d.day + 6) % 7;
}

/* ---- a field with a button that opens its panel ---- */

typedef struct { char text[32]; bool begun, focused; int64_t value; } typed_state;   /* value: what the text stood for when it was last written */

/* true: the text changed. *opened: its panel's id, for kit_popover right after */
static bool typed_field(cui_ctx *ui, const char *id, typed_state *st, const char *hint, const char *after, const char *icon, const char *tip, bool wrong, const char *panel) {
    const kit_palette *p = kit_pal();
    bool changed = false, open = cui_popover_is_open(ui, panel);
    cui_row(ui, .id = id, .width = CUI_FILL, .min_width = KIT_TIME_FIELD_W, .height = CUI_PX(FIELD_H), .align = CUI_ALIGN_CENTER, .radius = KIT_RADIUS_ROW, .bg = kit_c(p->editor_bg), .border = 1,
            .border_color = kit_c(wrong && !st->focused ? p->error : st->focused || open ? p->accent : p->border), .pad_left = 10, .pad_right = 3, .gap = 4) {
        cui_push_id(ui, id);
        changed = (kit_field_text(ui, "text", st->text, sizeof st->text, hint, false, 24, &st->focused) & CUI_CHANGED) != 0;
        if (after) kit_text(ui, after, .small = true, .tone = KIT_TONE_DIM, .nowrap = true);
        bool press = kit_icon_button(ui, icon, tip);
        cui_pop_id(ui);
        if (press) cui_popover_toggle(ui, panel);
    }
    return changed;
}

typedef struct { char label[8]; bool on, hovered, round; } cell_paint;

static void paint_cell(cui_ctx *ui, cui_rect r, void *user) {
    const cell_paint *c = user;
    const kit_palette *p = kit_pal();
    cui_rect b = c->round ? r : (cui_rect){ r.x + 1, r.y + 1, r.w - 2, r.h - 2 };
    kit_color bg = c->on ? kit_alpha(p->accent_fill, c->hovered ? 0.88f : 1.0f) : c->hovered ? p->selected_inactive : p->hover;
    if (c->on || c->hovered || c->round) cui_draw_rect(ui, b, CUI_CORNERS(c->round ? b.h / 2 : KIT_RADIUS_ROW), kit_c(bg));
    float w = cui_measure_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, c->label, -1).width;
    cui_draw_text(ui, CUI_FONT_BODY, KIT_FONT_SMALL, (cui_vec2){ r.x + (r.w - w) / 2, kit_text_top(ui, CUI_FONT_BODY, KIT_FONT_SMALL, r.y, r.h) },
                  kit_c(c->on ? p->text_on_accent : c->hovered ? p->text : p->text_muted), c->label, -1);
}

static bool cell(cui_ctx *ui, const char *id, const char *label, float w, float h, bool on, bool round) {
    cell_paint c;
    memset(&c, 0, sizeof c);
    kit__snprintf(c.label, sizeof c.label, "%s", label);
    c.on = on;
    c.round = round;
    c.hovered = kit_hovering(ui, id);
    if (c.hovered) cui_set_cursor(ui, CUI_CURSOR_HAND);
    return kit_painted(ui, id, CUI_PX(w), CUI_PX(h), paint_cell, &c, sizeof c).clicked;
}

static bool cells(cui_ctx *ui, const char *id, int n, int step, int chosen, int *picked) {   /* 0, step, 2 step, ... six a row */
    bool hit = false;
    cui_push_id(ui, id);
    for (int i = 0; i < n; i += 6)
        cui_row(ui, .gap = 0) {
            for (int k = i; k < n && k < i + 6; k++) {
                char s[8];
                kit__snprintf(s, sizeof s, "%02d", k * step);
                cui_push_id_int(ui, k);
                if (cell(ui, "c", s, CELL_W, CELL_H, k * step == chosen, false)) { *picked = k * step; hit = true; }
                cui_pop_id(ui);
            }
        }
    cui_pop_id(ui);
    return hit;
}

static void panel_id(char *out, size_t cap, const char *id) { kit__snprintf(out, cap, "%s-pop", id); }

bool kit_time_field_ex(cui_ctx *ui, const char *id, int *minutes, const kit_time_field_opts *o) {
    char pop[96];
    panel_id(pop, sizeof pop, id);
    typed_state *st = cui_state(ui, cui_make_id(ui, id) ^ 0x54494D45u, sizeof *st);
    int was = *minutes;
    if (!st->begun || st->value != *minutes || (!st->focused && *minutes >= 0)) {   /* the caller's, or left: written in one form */
        if (*minutes >= 0) kit__snprintf(st->text, sizeof st->text, "%02d:%02d", *minutes / 60 % 24, *minutes % 60);
        else if (!st->begun || st->value != *minutes) st->text[0] = 0;
        st->begun = true;
    }
    if (typed_field(ui, id, st, o->placeholder ? o->placeholder : "09:00", NULL, CUI_ICON_CLOCK, kit_tr(&kit_tr_kit, KIT_TR_time_pick), st->text[0] && *minutes < 0, pop)
        && !kit_time_parse(st->text, minutes)) *minutes = -1;
    bool over = false;   /* (closed after it: inside, its id is under the panel's) */
    kit_popover(ui, pop, .placement = CUI_PLACE_BOTTOM_START, .anchor = cui_get_rect(ui, cui_make_id(ui, id)), .width = 6 * CELL_W + 20, .pad = 10, .gap = 0) {
        int h = *minutes < 0 ? -1 : *minutes / 60, m = *minutes < 0 ? -1 : *minutes % 60, v;
        kit_text(ui, kit_tr(&kit_tr_kit, KIT_TR_hour), .small = true, .tone = KIT_TONE_DIM);
        if (cells(ui, "h", 24, 1, h, &v)) *minutes = v * 60 + (m < 0 ? 0 : m);
        cui_gap(ui, 6);
        kit_text(ui, kit_tr(&kit_tr_kit, KIT_TR_minute), .small = true, .tone = KIT_TONE_DIM);
        if (cells(ui, "m", 12, 5, m, &v)) { *minutes = (h < 0 ? 0 : h) * 60 + v; over = true; }   /* (the hour first: the minute ends it) */
    }
    if (over) cui_popover_close(ui, pop);
    if (*minutes != was && *minutes >= 0 && !st->focused) kit__snprintf(st->text, sizeof st->text, "%02d:%02d", *minutes / 60, *minutes % 60);   /* picked */
    st->value = *minutes;
    return *minutes != was;
}

static int64_t date_key(cui_date d) { return d.year <= 0 ? 0 : (int64_t)d.year * 10000 + d.month * 100 + d.day; }
static void date_text(char *out, size_t cap, cui_date d) { kit__snprintf(out, cap, "%04d-%02d-%02d", d.year, d.month, d.day); }

bool kit_date_field_ex(cui_ctx *ui, const char *id, cui_date *date, const kit_date_field_opts *o) {
    char pop[96];
    panel_id(pop, sizeof pop, id);
    typed_state *st = cui_state(ui, cui_make_id(ui, id) ^ 0x44415445u, sizeof *st);
    int64_t was = date_key(*date);
    if (!st->begun || st->value != was || (!st->focused && was)) {
        if (was) date_text(st->text, sizeof st->text, *date);
        else if (!st->begun || st->value != was) st->text[0] = 0;
        st->begun = true;
    }
    static const int WS[7] = { KIT_TR_weekday_short_1, KIT_TR_weekday_short_2, KIT_TR_weekday_short_3, KIT_TR_weekday_short_4, KIT_TR_weekday_short_5, KIT_TR_weekday_short_6, KIT_TR_weekday_short_7 };
    const char *day = was ? kit_tr(&kit_tr_kit, WS[weekday_of(*date)]) : NULL;
    if (typed_field(ui, id, st, o->placeholder ? o->placeholder : "2026-12-31", day, CUI_ICON_CALENDAR, kit_tr(&kit_tr_kit, KIT_TR_date_pick), st->text[0] && !was, pop)
        && !kit_date_parse(st->text, cui_date_today(), date)) *date = (cui_date){ 0, 0, 0 };
    bool over = false;
    kit_popover(ui, pop, .placement = CUI_PLACE_BOTTOM_START, .anchor = cui_get_rect(ui, cui_make_id(ui, id)), .pad = 12, .max_height = 400) {
        cui_date d = *date;
        cui_push_id_int(ui, (int)date_key(*date));   /* (one typed: its month shown) */
        if (cui_calendar(ui, "days", &d) && d.year) { *date = d; over = true; }
        cui_pop_id(ui);
    }
    if (over) cui_popover_close(ui, pop);
    int64_t now = date_key(*date);
    if (now != was && now && !st->focused) date_text(st->text, sizeof st->text, *date);
    st->value = now;
    if (o->wrong) *o->wrong = st->text[strspn(st->text, " ")] && !now;
    return now != was;
}

bool kit_weekdays(cui_ctx *ui, const char *id, unsigned *days) {
    static const int WM[7] = { KIT_TR_weekday_min_1, KIT_TR_weekday_min_2, KIT_TR_weekday_min_3, KIT_TR_weekday_min_4, KIT_TR_weekday_min_5, KIT_TR_weekday_min_6, KIT_TR_weekday_min_7 };
    static const int WD[7] = { KIT_TR_weekday_1, KIT_TR_weekday_2, KIT_TR_weekday_3, KIT_TR_weekday_4, KIT_TR_weekday_5, KIT_TR_weekday_6, KIT_TR_weekday_7 };
    unsigned was = *days;
    cui_push_id(ui, id);
    cui_row(ui, .gap = 4, .align = CUI_ALIGN_CENTER) {
        for (int i = 0; i < 7; i++) {   /* Monday first, as the calendars */
            unsigned bit = 1u << ((i + 1) % 7);
            cui_push_id_int(ui, i);
            if (cell(ui, "d", kit_tr(&kit_tr_kit, WM[i]), DAY_D, DAY_D, (*days & bit) != 0, true)) *days ^= bit;
            if (kit_hovering(ui, "d")) cui_tooltip(ui, kit_tr(&kit_tr_kit, WD[i]));
            cui_pop_id(ui);
        }
    }
    cui_pop_id(ui);
    return *days != was;
}
