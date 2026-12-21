/* The interface's text (ykit/i18n.h): looking a message up in the language in use and filling in its variables.
 * Taken from ycode (src/ui/lang/tr.c, 2026-12-21), made to hold several catalogs and YKit's list of languages. The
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

static int current;       /* KIT_LOCALE_* */
static unsigned epoch;

void kit_tr_set_locale(int locale) {
    if (locale < 0 || locale >= KIT_TR_LOCALES || locale == current) return;
    current = locale;
    epoch++;
}

int kit_tr_locale(void) { return current; }
unsigned kit_tr_epoch(void) { return epoch; }
int kit_tr_locales(void) { return KIT_TR_LOCALES; }
const kit_tr_locale_info *kit_tr_locale_at(int locale) { return locale >= 0 && locale < KIT_TR_LOCALES ? &kit_tr_locale_table[locale] : NULL; }
const char *kit_tr_tag(int locale) { const kit_tr_locale_info *l = kit_tr_locale_at(locale); return l ? l->tag : ""; }
const char *kit_tr_native_name(int locale) { const kit_tr_locale_info *l = kit_tr_locale_at(locale); return l ? l->native : ""; }
bool kit_tr_rtl(void) { return kit_tr_locale_table[current].rtl; }

static char lower(char c) { return c >= 'A' && c <= 'Z' ? (char)(c + 32) : c; }

/* By the first subtag: zh-Hans-CN and zh-TW are Chinese (the nearest there is), en-GB English. macOS may add _ or @
 * (zh_CN, en_US@rg=cnzzzz). A pseudo language matches only by its whole tag (en-XA, ar-XB). */
int kit_tr_match(const char *tag) {
    if (!tag) return -1;
    for (int i = KIT_LOCALES_REAL; i < KIT_TR_LOCALES; i++) {
        const char *t = kit_tr_locale_table[i].tag, *s = tag;
        while (*t && *s && lower(*t) == lower(*s == '_' ? '-' : *s)) { t++; s++; }
        if (!*t && !*s) return i;
    }
    char lang[8];
    size_t n = 0;
    while (tag[n] && tag[n] != '-' && tag[n] != '_' && tag[n] != '@' && tag[n] != '.' && n < sizeof lang - 1) { lang[n] = lower(tag[n]); n++; }
    lang[n] = 0;
    if (!n) return -1;
    for (int i = 0; i < KIT_LOCALES_REAL; i++) {
        const char *t = kit_tr_locale_table[i].tag;
        size_t k = 0;
        while (t[k] && t[k] != '-' && lower(t[k]) == lang[k]) k++;
        if (k == n && (!t[k] || t[k] == '-')) return i;
    }
    return -1;
}

const char *kit_tr_plural_category(int locale, long long n) {
    const kit_tr_locale_info *l = kit_tr_locale_at(locale);
    switch (l ? l->plural : KIT_PLURAL_OTHER) {
    case KIT_PLURAL_ONE_OTHER: return n == 1 ? "one" : "other";
    case KIT_PLURAL_OTHER: default: return "other";
    }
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

static const char *pattern(const kit_tr_catalog *c, int locale, int id) {
    const char *const *t = c->tables[locale];
    const char *p = t ? t[id] : NULL;
    if (!p) p = c->tables[KIT_LOCALE_EN_US] ? c->tables[KIT_LOCALE_EN_US][id] : NULL;
    return p ? p : c->names[id];
}

/* ---- formatting ---- */

typedef struct { char *out; size_t cap, n; const kit_targ *args; int nargs; int locale; bool cut; } fmt;   /* cut: full, nothing more goes in */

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
    else if (a) { kit__snprintf(value, sizeof value, "%lld", a->n); val = value; cat = kit_tr_plural_category(f->locale, a->n); }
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
    fmt f = { out, cap, 0, args, nargs > 0 ? nargs : 0, current, false };
    run(&f, pattern(c, current, id), 0);
    return out;
}

const char *kit_tr_rot(const kit_tr_catalog *c, int id, int nargs, const kit_targ *args) {
    static char bufs[KIT_TR_ROT_BUFS][KIT_TR_ROT_CAP];
    static unsigned next;
    char *b = bufs[next++ % KIT_TR_ROT_BUFS];
    return kit_tr_fmt(b, sizeof bufs[0], c, id, nargs, args);
}

/* A message with only $platform in it, formatted once per language: the catalog's messages and the languages are
 * fixed, so this stays bounded (at most count strings per language, each under KIT_TR_CACHE_CAP). */
const char *kit_tr(const kit_tr_catalog *c, int id) {
    if (!c || id < 0 || id >= c->count) return "";
    if (c->kinds[id] == 0) return pattern(c, current, id);
    assert(c->kinds[id] == 1 && "a message with variables: use kit_tr_fmt or kit_tr_rot");
    if (c->kinds[id] != 1) return kit_tr_rot(c, id, 0, NULL);
    char **slot = &c->cache[(size_t)current * (size_t)c->count + (size_t)id];
    if (!*slot) {
        char buf[KIT_TR_CACHE_CAP];
        kit_tr_fmt(buf, sizeof buf, c, id, 0, NULL);
        size_t n = strlen(buf) + 1;
        *slot = malloc(n);
        if (!*slot) abort();   /* (a small allocation: failing is fatal, as everywhere) */
        memcpy(*slot, buf, n);
    }
    return *slot;
}

/* ---- CUI's words ---- */

#define K(id) kit_tr(&kit_tr_kit, KIT_TR_##id)

const char *kit_tr_month_short(int m) {
    static const int M[12] = { KIT_TR_month_short_1, KIT_TR_month_short_2, KIT_TR_month_short_3, KIT_TR_month_short_4,
                               KIT_TR_month_short_5, KIT_TR_month_short_6, KIT_TR_month_short_7, KIT_TR_month_short_8,
                               KIT_TR_month_short_9, KIT_TR_month_short_10, KIT_TR_month_short_11, KIT_TR_month_short_12 };
    return kit_tr(&kit_tr_kit, M[((m % 12) + 12) % 12]);
}

void kit_tr_cui_strings(cui_ctx *ui) {
    static cui_strings t;
    static int built = -1;   /* the language t is in (a message's text is static for a language: the pointers stay good) */
    if (built != current) {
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
        t.details = K(details);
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
        built = current;
    }
    cui_set_strings(ui, &t);
}
