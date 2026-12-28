/* The interface's text (ykit/i18n.h): looking a message up in the language in use and filling in its variables.
 * Taken from ycode (src/ui/lang/tr.c, 2026-12-21), made to hold several catalogs, each with the languages it has, the
 * program saying which is in use by its tag. The
 * patterns come from tools/gen-i18n.py: text as it is, and between control bytes \x01name\x02 (a variable),
 * \x03name\x02 (a select on a variable), \x04key\x02 ... \x05 (one of its variants, the default's key starred), \x06
 * (the select's end). Plural rules after Winc's locales (crates/winc-i18n, Apache-2.0): English has one and other,
 * Chinese only other. */
#include "kit_internal.h"
#include "ykit/i18n.h"
#include "i18n/kit_tr_ids.h"

#include <assert.h>
#include <stdlib.h>

#if defined(__APPLE__)
#define TR_PLATFORM "macos"
#elif defined(_WIN32)
#define TR_PLATFORM "windows"
#else
#define TR_PLATFORM "linux"
#endif

static char current[KIT_TR_TAG_CAP] = "en-US";   /* the program's language (kit_tr_set_locale), tidied */
static unsigned epoch;                            /* a catalog's state.epoch is epoch + 1 when its chain is current */

static char lower(char c) { return c >= 'A' && c <= 'Z' ? (char)(c + 32) : c; }

/* a system's tag as a tag: up to . or @ ("zh_CN.UTF-8", "en_US@rg=cnzzzz"), _ read as -, ASCII only, cut to fit */
static void tidy(const char *in, char *out, size_t cap) {
    size_t n = 0;
    for (; in && in[n] && in[n] != '.' && in[n] != '@' && n + 1 < cap; n++) {
        unsigned char ch = (unsigned char)in[n];
        if (ch >= 0x80 || ch <= ' ') break;
        out[n] = ch == '_' ? '-' : (char)ch;
    }
    out[n] = 0;
}

static bool same_tag(const char *a, const char *b) {
    while (*a && *b && lower(*a) == lower(*b)) { a++; b++; }
    return !*a && !*b;
}

/* the same language: the first part ("zh" of zh-TW and zh-CN) */
static bool same_language(const char *a, const char *b) {
    if (!*a || *a == '-' || !*b || *b == '-') return false;
    while (*a && *a != '-' && *b && *b != '-' && lower(*a) == lower(*b)) { a++; b++; }
    return (!*a || *a == '-') && (!*b || *b == '-');
}

void kit_tr_set_locale(const char *tag) {
    char t[KIT_TR_TAG_CAP];
    tidy(tag, t, sizeof t);
    if (!t[0] || same_tag(t, current)) return;
    memcpy(current, t, sizeof t);
    epoch++;
}

const char *kit_tr_locale(void) { return current; }
unsigned kit_tr_epoch(void) { return epoch; }

int kit_tr_match(const char *tag, const char *const *tags, int n) {
    char t[KIT_TR_TAG_CAP];
    tidy(tag, t, sizeof t);
    if (!t[0] || !tags) return -1;
    for (int i = 0; i < n; i++) if (tags[i] && same_tag(t, tags[i])) return i;
    for (int i = 0; i < n; i++) if (tags[i] && same_language(t, tags[i])) return i;
    return -1;
}

const char *kit_tr_plural_category(kit_plural rules, long long n) {
    switch (rules) {
    case KIT_PLURAL_ONE_OTHER: return n == 1 ? "one" : "other";
    case KIT_PLURAL_OTHER: default: return "other";
    }
}

/* the tables c's text comes from now: the same tag (a pack before c's own), else the same language, then en-US */
static void resolve(const kit_tr_catalog *c) {
    kit_tr_state *st = c->state;
    if (st->epoch == epoch + 1) return;
    st->nchain = 0;
    for (int level = 0; level < 2 && !st->nchain; level++) {
        bool (*match)(const char *, const char *) = level == 0 ? same_tag : same_language;
        for (int i = st->npacks - 1; i >= 0; i--)   /* (the latest pack first) */
            if (match(current, st->packs[i].tag)) { st->chain[st->nchain++] = &st->packs[i]; break; }
        for (int i = 0; i < c->nlangs; i++)
            if (match(current, c->langs[i].tag)) { st->chain[st->nchain++] = &c->langs[i]; break; }
    }
    if (st->nchain < 3 && (!st->nchain || st->chain[st->nchain - 1] != &c->langs[0])) st->chain[st->nchain++] = &c->langs[0];
    st->epoch = epoch + 1;
}

const char *kit_tr_lang_of(const kit_tr_catalog *c) {
    if (!c || !c->nlangs) return "";
    resolve(c);
    return c->state->chain[0]->tag;
}

bool kit_tr_rtl(const kit_tr_catalog *c) {
    if (!c || !c->nlangs) return false;
    resolve(c);
    return c->state->chain[0]->rtl;
}

int kit_tr_find(const kit_tr_catalog *c, const char *name) {
    if (!c || !name) return -1;
    int lo = 0, hi = c->count - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2, d = strcmp(c->names[mid], name);
        if (!d) return mid;
        if (d < 0) lo = mid + 1; else hi = mid - 1;
    }
    return -1;
}

static void cache_clear(const kit_tr_catalog *c) {
    kit_tr_state *st = c->state;
    for (int i = 0; i < KIT_TR_CACHE_LANGS; i++) {
        if (st->cache[i]) {
            for (int k = 0; k < c->count; k++) free(st->cache[i][k]);
            free(st->cache[i]);
        }
        st->cache[i] = NULL;
        st->cached[i] = NULL;
    }
}

bool kit_tr_add_pack(const kit_tr_catalog *c, const kit_tr_pack *p) {
    if (!c || !p || !p->catalog || strcmp(p->catalog, c->name) || !p->tag || c->state->npacks >= KIT_TR_PACKS_MAX) return false;
    const char **table = calloc((size_t)(c->count > 0 ? c->count : 1), sizeof *table);
    if (!table) abort();   /* (a small allocation: failing is fatal) */
    int known = 0;
    for (int i = 0; i < p->n; i++) {
        int id = kit_tr_find(c, p->names[i]);
        if (id >= 0 && p->patterns[i]) { table[id] = p->patterns[i]; known++; }
    }
    if (!known) { free(table); return false; }
    kit_tr_state *st = c->state;
    st->packs[st->npacks++] = (kit_tr_lang){ p->tag, p->plural, p->rtl, table };
    cache_clear(c);   /* (the chains change: what was kept may come from another table now) */
    epoch++;
    return true;
}

/* the pattern of id and the rules of the table it comes from */
static const char *pattern(const kit_tr_catalog *c, int id, kit_plural *rules) {
    resolve(c);
    const kit_tr_state *st = c->state;
    for (int i = 0; i < st->nchain; i++) {
        const char *p = st->chain[i]->table ? st->chain[i]->table[id] : NULL;
        if (p) { *rules = st->chain[i]->plural; return p; }
    }
    *rules = c->langs[0].plural;
    return c->names[id];
}

/* ---- formatting ---- */

typedef struct { char *out; size_t cap, n; const kit_targ *args; int nargs; kit_plural rules; bool cut; } fmt;   /* cut: full, nothing more goes in */

static void put(fmt *f, const char *s, size_t len) {
    if (f->cap == 0 || f->cut) return;
    size_t room = f->cap - 1 - f->n;   /* cut where it does not fit, but not inside a character */
    if (len > room) {
        f->cut = true;
        len = room;
        while (len > 0 && ((unsigned char)s[len] & 0xC0) == 0x80) len--;
    }
    memcpy(f->out + f->n, s, len);
    f->n += len;
    f->out[f->n] = 0;
}

static const kit_targ *arg(const fmt *f, const char *name, size_t len) {
    for (int i = 0; i < f->nargs; i++)
        if (f->args[i].name && strlen(f->args[i].name) == len && !memcmp(f->args[i].name, name, len)) return &f->args[i];
    return NULL;
}

/* skips one variant body or a nested select from p (just past its \x02) to its \x05 */
static const char *skip_body(const char *p) {
    int depth = 0;
    for (; *p; p++) {
        if (*p == '\x03') depth++;
        else if (*p == '\x06') depth--;
        else if (*p == '\x05' && depth == 0) return p;
    }
    return p;
}

static const char *run(fmt *f, const char *p, char stop);

static bool is_platform(const char *name, size_t n) { return n == 8 && !memcmp(name, "platform", 8); }

/* a select at p (just past \x03); returns past its \x06 */
static const char *select_at(fmt *f, const char *p) {
    const char *name = p;
    while (*p && *p != '\x02') p++;
    size_t nlen = (size_t)(p - name);
    if (*p) p++;
    const kit_targ *a = is_platform(name, nlen) ? NULL : arg(f, name, nlen);
    char value[32];
    const char *val = "", *cat = NULL;
    if (is_platform(name, nlen)) val = TR_PLATFORM;
    else if (a && a->s) val = a->s;
    else if (a) { kit__snprintf(value, sizeof value, "%lld", a->n); val = value; cat = kit_tr_plural_category(f->rules, a->n); }
    /* first pass: which variant (an exact key, then the plural category, then the default) */
    const char *chosen = NULL, *by_cat = NULL, *dflt = NULL;
    const char *q = p;
    while (*q == '\x04') {
        q++;
        bool star = *q == '*';
        if (star) q++;
        const char *key = q;
        while (*q && *q != '\x02') q++;
        size_t klen = (size_t)(q - key);
        if (*q) q++;
        if (!chosen && strlen(val) == klen && !memcmp(key, val, klen)) chosen = q;
        if (!by_cat && cat && strlen(cat) == klen && !memcmp(key, cat, klen)) by_cat = q;
        if (star) dflt = q;
        q = skip_body(q);
        if (*q) q++;   /* the \x05 */
    }
    const char *body = chosen ? chosen : by_cat ? by_cat : dflt;
    if (body) run(f, body, '\x05');
    return *q == '\x06' ? q + 1 : q;
}

/* writes text from p up to `stop` (0: the end), filling placeables; returns where it stopped */
static const char *run(fmt *f, const char *p, char stop) {
    while (*p && *p != stop) {
        const char *s = p;
        while (*p && *p != stop && *p != '\x01' && *p != '\x03') p++;
        put(f, s, (size_t)(p - s));
        if (*p == '\x01') {
            const char *name = ++p;
            while (*p && *p != '\x02') p++;
            size_t nlen = (size_t)(p - name);
            if (*p) p++;
            if (is_platform(name, nlen)) put(f, TR_PLATFORM, strlen(TR_PLATFORM));
            else {
                const kit_targ *a = arg(f, name, nlen);
                if (a && a->s) put(f, a->s, strlen(a->s));
                else if (a) { char num[32]; int k = kit__snprintf(num, sizeof num, "%lld", a->n); put(f, num, (size_t)(k > 0 ? k : 0)); }
                else { assert(!"a message's variable not given"); put(f, name, nlen); }   /* (release: its name, seen in the text) */
            }
        } else if (*p == '\x03') p = select_at(f, p + 1);
    }
    return p;
}

const char *kit_tr_fmt(char *out, size_t cap, const kit_tr_catalog *c, int id, int nargs, const kit_targ *args) {
    if (cap) out[0] = 0;
    if (!c || id < 0 || id >= c->count) return out;
    fmt f = { out, cap, 0, args, nargs > 0 ? nargs : 0, KIT_PLURAL_OTHER, false };
    const char *p = pattern(c, id, &f.rules);
    run(&f, p, 0);
    return out;
}

const char *kit_tr_rot(const kit_tr_catalog *c, int id, int nargs, const kit_targ *args) {
    static char bufs[KIT_TR_ROT_BUFS][KIT_TR_ROT_CAP];
    static unsigned next;
    char *b = bufs[next++ % KIT_TR_ROT_BUFS];
    return kit_tr_fmt(b, sizeof bufs[0], c, id, nargs, args);
}

/* A message with only $platform in it, formatted once per table it comes from: a catalog's messages and its tables
 * are bounded (count strings for each of at most KIT_TR_CACHE_LANGS tables, each under KIT_TR_CACHE_CAP). */
const char *kit_tr(const kit_tr_catalog *c, int id) {
    if (!c || id < 0 || id >= c->count) return "";
    kit_plural rules;
    if (c->kinds[id] == 0) return pattern(c, id, &rules);
    assert(c->kinds[id] == 1 && "a message with variables: use kit_tr_fmt or kit_tr_rot");
    if (c->kinds[id] != 1) return kit_tr_rot(c, id, 0, NULL);
    resolve(c);
    kit_tr_state *st = c->state;
    const kit_tr_lang *key = st->chain[0];
    int slot = -1;
    for (int i = 0; i < KIT_TR_CACHE_LANGS && slot < 0; i++)
        if (st->cached[i] == key || !st->cached[i]) slot = i;
    if (slot < 0) return kit_tr_rot(c, id, 0, NULL);   /* (more tables than kept: formatted each time) */
    if (!st->cached[slot]) {
        st->cache[slot] = calloc((size_t)c->count, sizeof *st->cache[slot]);
        if (!st->cache[slot]) abort();
        st->cached[slot] = key;
    }
    char **text = &st->cache[slot][id];
    if (!*text) {
        char buf[KIT_TR_CACHE_CAP];
        kit_tr_fmt(buf, sizeof buf, c, id, 0, NULL);
        size_t n = strlen(buf) + 1;
        *text = malloc(n);
        if (!*text) abort();   /* (a small allocation: failing is fatal, as everywhere) */
        memcpy(*text, buf, n);
    }
    return *text;
}

/* ---- CUI's words ---- */

#define K(id) kit_tr(&kit_tr_kit, KIT_TR_##id)

const char *kit_tr_month_short(int m) {
    static const int M[12] = { KIT_TR_month_short_1, KIT_TR_month_short_2, KIT_TR_month_short_3, KIT_TR_month_short_4,
                               KIT_TR_month_short_5, KIT_TR_month_short_6, KIT_TR_month_short_7, KIT_TR_month_short_8,
                               KIT_TR_month_short_9, KIT_TR_month_short_10, KIT_TR_month_short_11, KIT_TR_month_short_12 };
    return kit_tr(&kit_tr_kit, M[((m % 12) + 12) % 12]);
}

void kit_tr_cui_strings(struct cui_ctx *ui) {
    static cui_strings t;
    static unsigned built;   /* epoch + 1 of t (a message's text stays while the language and the packs do: the pointers stay good) */
    if (built != epoch + 1) {
        static const int M[12] = { KIT_TR_month_1, KIT_TR_month_2, KIT_TR_month_3, KIT_TR_month_4, KIT_TR_month_5, KIT_TR_month_6,
                                   KIT_TR_month_7, KIT_TR_month_8, KIT_TR_month_9, KIT_TR_month_10, KIT_TR_month_11, KIT_TR_month_12 };
        static const int W[7] = { KIT_TR_weekday_1, KIT_TR_weekday_2, KIT_TR_weekday_3, KIT_TR_weekday_4, KIT_TR_weekday_5,
                                  KIT_TR_weekday_6, KIT_TR_weekday_7 };
        static const int WS[7] = { KIT_TR_weekday_short_1, KIT_TR_weekday_short_2, KIT_TR_weekday_short_3, KIT_TR_weekday_short_4,
                                   KIT_TR_weekday_short_5, KIT_TR_weekday_short_6, KIT_TR_weekday_short_7 };
        static const int WM[7] = { KIT_TR_weekday_min_1, KIT_TR_weekday_min_2, KIT_TR_weekday_min_3, KIT_TR_weekday_min_4,
                                   KIT_TR_weekday_min_5, KIT_TR_weekday_min_6, KIT_TR_weekday_min_7 };
        memset(&t, 0, sizeof t);
        for (int i = 0; i < 12; i++) { t.month[i] = kit_tr(&kit_tr_kit, M[i]); t.month_short[i] = kit_tr_month_short(i); }
        for (int i = 0; i < 7; i++) {
            t.weekday[i] = kit_tr(&kit_tr_kit, W[i]);
            t.weekday_short[i] = kit_tr(&kit_tr_kit, WS[i]);
            t.weekday_min[i] = kit_tr(&kit_tr_kit, WM[i]);
        }
        t.today = K(today);
        t.month_year = K(month_year);
        t.prev_month = K(prev_month);
        t.next_month = K(next_month);
        t.prev_year = K(prev_year);
        t.next_year = K(next_year);
        t.prev_years = K(prev_years);
        t.next_years = K(next_years);
        t.choose_month = K(choose_month);
        t.choose_year = K(choose_year);
        t.back_to_days = K(back_to_days);
        t.details = K(details);
        t.alert[0] = K(alert_note);
        t.alert[1] = K(alert_tip);
        t.alert[2] = K(alert_important);
        t.alert[3] = K(alert_warning);
        t.alert[4] = K(alert_caution);
        t.unchanged_line = K(unchanged_line);
        t.unchanged_lines = K(unchanged_lines);
        t.files_back = K(files_back);
        t.files_forward = K(files_forward);
        t.files_up = K(files_up);
        t.files_reload = K(files_reload);
        t.files_filter = K(files_filter);
        t.files_name = K(files_name);
        t.files_modified = K(files_modified);
        t.files_size = K(files_size);
        t.files_unreadable = K(files_unreadable);
        t.files_no_match = K(files_no_match);
        t.files_empty = K(files_empty);
        built = epoch + 1;
    }
    cui_set_strings(ui, &t);
}
