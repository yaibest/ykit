/* Names and values, a line each (kit.h: kit_pairs): a process's variables, a request's headers. */
#include "ykit/kit.h"
#include "kit_internal.h"
#include "ykit/i18n.h"
#include "i18n/kit_tr_ids.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- the list ---- */

/* CUI paints a field from its buffer when the frame ends: a row built this frame (a line taken out, a form closed by its
 * button) is only wiped then, and freed when a list is built in a later one. At most what two forms held stays so, wiped */
static kit_pair *dead;
static uint64_t built;                /* the frame a list was last built in */

static void bury(kit_pair *p) {
    memset(p->value, 0, p->cap);      /* a value may be a key */
    memset(p->name, 0, sizeof p->name);
    if (!p->built) { free(p->value); free(p); return; }
    p->next = dead;
    dead = p;
}

static void begin(cui_ctx *ui) {
    uint64_t now = cui_frame_count(ui);
    if (now == built) return;
    built = now;
    while (dead) { kit_pair *p = dead; dead = p->next; free(p->value); free(p); }
}

void kit_pairs_clear(kit_pair_list *l) {
    for (int i = 0; i < l->n; i++) bury(l->v[i]);
    free(l->v);
    l->v = NULL;
    l->n = l->cap = 0;
}

static kit_pair *add(kit_pair_list *l, const char *name, size_t nn, const char *value, size_t nv) {
    if (l->n == KIT_PAIRS_MAX) return NULL;
    if (l->n == l->cap) {
        int cap = l->cap ? l->cap * 2 : 8;
        kit_pair **v = realloc(l->v, sizeof *v * (size_t)cap);
        if (!v) abort();
        l->v = v;
        l->cap = cap;
    }
    kit_pair *p = calloc(1, sizeof *p);
    if (!p) abort();
    p->cap = nv + 1 > KIT_PAIR_VALUE ? nv + 1 : KIT_PAIR_VALUE;   /* (what it had is never cut) */
    p->value = calloc(1, p->cap);
    if (!p->value) abort();
    kit__snprintf(p->name, sizeof p->name, "%.*s", (int)(nn < sizeof p->name ? nn : sizeof p->name), name);
    memcpy(p->value, value, nv);
    static unsigned next;   /* (never another row's: what CUI keeps for a field, a value shown with its eye, is by it) */
    p->id = ++next;
    l->v[l->n++] = p;
    return p;
}

kit_pair *kit_pairs_add(kit_pair_list *l, const char *name, const char *value) {
    return add(l, name ? name : "", name ? strlen(name) : 0, value ? value : "", value ? strlen(value) : 0);
}

kit_pair *kit_pairs_add_kept(kit_pair_list *l, const char *name, const char *hint) {
    kit_pair *p = kit_pairs_add(l, name, NULL);
    if (!p) return NULL;
    kit__snprintf(p->was, sizeof p->was, "%s", p->name);
    kit__snprintf(p->hint, sizeof p->hint, "%s", hint ? hint : "");
    return p;
}

bool kit_pair_kept(const kit_pair *p) { return p->was[0] && !p->value[0] && !strcmp(p->was, p->name); }
static bool renamed(const kit_pair *p) { return p->was[0] && p->name[0] && !p->value[0] && strcmp(p->was, p->name) != 0; }
bool kit_pair_blank(const kit_pair *p) { return !p->name[0] && !p->value[0]; }

static bool space(char c) { return c == ' ' || c == '\t' || c == '\r'; }

/* the row at `into` (a blank one, NULL none) takes the first line */
static int add_lines(kit_pair_list *l, const char *text, char sep, int into) {
    int got = 0;
    for (const char *s = text; *s;) {
        const char *e = s + strcspn(s, "\n"), *a = s, *b = e;
        s = *e ? e + 1 : e;
        while (a < b && space(*a)) a++;
        while (b > a && space(b[-1])) b--;
        if (a == b || (sep == '=' && *a == '#')) continue;
        if (sep == '=' && b - a > 7 && !strncmp(a, "export ", 7)) for (a += 7; a < b && space(*a);) a++;
        const char *at = memchr(a, sep, (size_t)(b - a)), *ne = at ? at : b, *v = at ? at + 1 : b, *ve = b;
        while (ne > a && space(ne[-1])) ne--;
        while (v < ve && space(*v)) v++;
        if (sep == '=' && ve - v >= 2 && (*v == '"' || *v == '\'') && ve[-1] == *v) { v++; ve--; }   /* (a file of variables quotes them) */
        if (ne == a || (size_t)(ne - a) >= KIT_PAIR_NAME) continue;
        if (into >= 0 && !got && ve - v < (long)l->v[into]->cap) {
            kit_pair *p = l->v[into];
            kit__snprintf(p->name, sizeof p->name, "%.*s", (int)(ne - a), a);
            memcpy(p->value, v, (size_t)(ve - v));
            p->value[ve - v] = 0;
        } else if (!add(l, a, (size_t)(ne - a), v, (size_t)(ve - v))) break;
        got++;
    }
    return got;
}

int kit_pairs_add_lines(kit_pair_list *l, const char *text, char sep) { return text ? add_lines(l, text, sep, -1) : 0; }

/* ---- the editor ---- */

/* the hints' line i, in frame memory (none: *name and *value stay) */
static void hint_of(cui_ctx *ui, const char *hints, char sep, int i, const char **name, const char **value) {
    for (const char *s = hints; s && *s; i--) {
        size_t n = strcspn(s, "\n");
        const char *at = i == 0 ? memchr(s, sep, n) : NULL;
        if (at) {
            char *c = cui_frame_alloc(ui, n + 1);
            if (!c) return;
            memcpy(c, s, n);
            c[n] = 0;
            c[at - s] = 0;
            *name = c;
            for (*value = c + (at - s) + 1; space(**value);) ++*value;
            return;
        }
        s += n;
        if (*s) s++;
    }
}

typedef struct { unsigned focus; bool on_value; } pairs_state;   /* the row to give the keyboard next frame */

/* what a one-line field makes of a paste: is that all `field` holds, as far as it goes? (a paste into an empty name) */
static bool pasted(const char *field, const char *clip) {
    size_t n = 0;
    for (; *clip && field[n]; clip++) {
        if (*clip == '\r') continue;
        if (field[n] != (*clip == '\n' || *clip == '\t' ? ' ' : *clip)) return false;
        n++;
    }
    while (*clip == '\r') clip++;
    return n > 0 && !field[n] && (!*clip || n >= KIT_PAIR_NAME - 5);   /* (cut at the name's length, or before a whole character) */
}

static char fold(char c, bool any_case) { return any_case && c >= 'A' && c <= 'Z' ? (char)(c + 32) : c; }
static bool same(const char *a, const char *b, bool any_case) {
    for (; *a && fold(*a, any_case) == fold(*b, any_case); a++) b++;
    return !*a && !*b;
}

/* what is wrong with row i: a message's id, 0 nothing */
static int wrong_with(const kit_pair_list *l, int i, int most, const kit_pairs_opts *o) {
    const kit_pair *p = l->v[i];
    if (kit_pair_blank(p)) return 0;
    if (i >= most) return KIT_TR_pairs_many;
    if (!p->name[0]) return KIT_TR_pairs_nameless;
    if (o->valid && !o->valid(p->name)) return KIT_TR_pairs_bad;
    for (int k = 0; k < i; k++) if (same(l->v[k]->name, p->name, o->any_case)) return KIT_TR_pairs_twice;
    return renamed(p) ? KIT_TR_pairs_again : 0;
}

bool kit_pairs_ex(cui_ctx *ui, const char *id, kit_pair_list *l, const kit_pairs_opts *o) {
    const char sep = o->sep ? o->sep : '=';
    int most = o->most > 0 && o->most < KIT_PAIRS_MAX ? o->most : KIT_PAIRS_MAX, gone = -1;
    bool changed = false, wrong = false, more = false;
    pairs_state *st = cui_state(ui, cui_make_id(ui, id) ^ 0x50414952u, sizeof *st);
    begin(ui);
    if (!l->n) kit_pairs_add(l, NULL, NULL);   /* (a line to write in, with the hints; blank ones are the caller's to skip) */
    unsigned focus = st->focus;
    bool on_value = st->on_value;
    st->focus = 0;
    cui_push_id(ui, id);
    cui_column(ui, .width = CUI_FILL, .gap = 6, .align = CUI_ALIGN_START) {
        for (int i = 0; i < l->n; i++) {
            kit_pair *p = l->v[i];
            bool blank = kit_pair_blank(p), in_name = false;
            unsigned row = p->id;
            p->built = true;
            const char *name_hint = kit_tr(&kit_tr_kit, KIT_TR_pairs_name), *value_hint = kit_tr(&kit_tr_kit, KIT_TR_pairs_value);
            hint_of(ui, o->hints, sep, i, &name_hint, &value_hint);
            cui_push_id_int(ui, (int)row);
            cui_row(ui, .width = CUI_FILL, .gap = 6, .align = CUI_ALIGN_CENTER) {
                int f = 0;
                cui_box(ui, .width = CUI_GROW(2), .min_width = 80) {
                    f = kit_input(ui, "name", p->name, sizeof p->name, .framed = true, .placeholder = name_hint, .autofocus = focus == row && !on_value);
                    in_name = cui_focused_id(ui) == cui_last_id(ui) && cui_window_focused(ui);
                }
                if (f & CUI_CHANGED) {
                    changed = true;
                    const char *clip = blank && strchr(p->name, sep) ? cui_get_clipboard_text(ui) : NULL;
                    if (clip && pasted(p->name, clip)) {   /* lines pasted: a row each */
                        p->name[0] = 0;
                        add_lines(l, clip, sep, i);
                        st->focus = l->v[l->n - 1]->id; st->on_value = true;
                    } else {
                        char *at = strchr(p->name, sep);
                        if (at && at > p->name && !p->value[0]) {   /* "NAME=": on to its value */
                            char *v = at + 1;
                            while (space(*v)) v++;
                            kit__snprintf(p->value, p->cap, "%s", v);
                            while (at > p->name && space(at[-1])) at--;
                            *at = 0;
                            st->focus = row; st->on_value = true;
                        }
                    }
                }
                bool kept = kit_pair_kept(p), hide = p->value[0] && o->secret && o->secret(p->name, p->value);
                const char *hint = kept ? (p->hint[0] ? p->hint : kit_tr(&kit_tr_kit, KIT_TR_pairs_kept)) : value_hint;
                cui_box(ui, .width = CUI_GROW(3), .min_width = 80)
                    f |= kit_input(ui, "value", p->value, p->cap, .framed = true, .password = hide, .placeholder = hint, .autofocus = focus == row && on_value) << 8;
                if (f >> 8 & CUI_CHANGED) changed = true;
                if ((f | f >> 8) & CUI_SUBMITTED) more = !kit_pair_blank(l->v[l->n - 1]);
                if (kit_icon_button(ui, CUI_ICON_X, kit_tr(&kit_tr_kit, KIT_TR_pairs_remove))) gone = i;
            }
            int bad = wrong_with(l, i, most, o);
            if (bad) wrong = true;
            if (bad && !in_name) {   /* (not while it is being typed) */
                char s[KIT_PAIR_NAME + 200];
                kit_tr_fmt(s, sizeof s, &kit_tr_kit, bad, 2, (kit_targ[]){ KIT_TS("name", p->name), KIT_TN("n", most) });
                kit_text(ui, s, .small = true, .tone = KIT_TONE_WARNING);
            }
            cui_pop_id(ui);
        }
        if (kit_link(ui, "add", o->add ? o->add : kit_tr(&kit_tr_kit, KIT_TR_pairs_add))) more = true;
    }
    cui_pop_id(ui);
    if (gone >= 0) {
        bury(l->v[gone]);
        memmove(l->v + gone, l->v + gone + 1, sizeof *l->v * (size_t)(l->n - gone - 1));
        l->n--;
        changed = true;
    } else if (more) {   /* (one blank row at a time) */
        kit_pair *last = l->v[l->n - 1];
        if (!kit_pair_blank(last)) last = l->n < most ? kit_pairs_add(l, NULL, NULL) : NULL;
        if (last) { st->focus = last->id; st->on_value = false; }
    }
    if (st->focus || changed) cui_request_redraw(ui);
    if (o->wrong) *o->wrong = wrong;
    return changed;
}
