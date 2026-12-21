/* ykit/i18n.h: looking up, variables, plurals, falling back, cutting, the languages, YKit's own words and CUI's.
 * The catalog is tests/i18n (tools/gen-i18n.py, see its en-US/test.ftl). */
#include "ykit/i18n.h"
#include "ykit/look.h"
#include "ykit/kit.h"
#include "ykit/theme.h"
#include "i18n/test_tr_ids.h"

#include <cui/cui_render.h>
#include <stdio.h>
#include <string.h>

static int fails, checks;

#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)
#define SAME(a, b) do { const char *a_ = (a), *b_ = (b); checks++; \
    if (strcmp(a_, b_)) { fails++; printf("FAIL %s:%d: \"%s\" is not \"%s\"\n", __FILE__, __LINE__, a_, b_); } } while (0)

static const kit_tr_catalog *C = &kit_tr_test;
static char buf[256];

static const char *F(int id, int n, const kit_targ *a) { return kit_tr_fmt(buf, sizeof buf, C, id, n, a); }

static bool valid_utf8(const char *s) {
    const unsigned char *p = (const unsigned char *)s;
    while (*p) {
        int n = *p < 0x80 ? 1 : (*p & 0xE0) == 0xC0 ? 2 : (*p & 0xF0) == 0xE0 ? 3 : (*p & 0xF8) == 0xF0 ? 4 : 0;
        if (!n) return false;
        for (int i = 1; i < n; i++) if ((p[i] & 0xC0) != 0x80) return false;
        p += n;
    }
    return true;
}

static void english(void) {
    kit_tr_set_locale(KIT_LOCALE_EN_US);
    SAME(kit_tr(C, T_plain), "Hello");
    SAME(F(T_var, 1, (kit_targ[]){ KIT_TS("name", "Ada") }), "Hello, Ada");
    SAME(F(T_var, 1, (kit_targ[]){ KIT_TS("name", NULL) }), "Hello, ");
    SAME(F(T_two, 2, (kit_targ[]){ KIT_TS("a", "1"), KIT_TS("b", "2") }), "1 and 2");
    SAME(F(T_files, 1, (kit_targ[]){ KIT_TN("n", 1) }), "one file");
    SAME(F(T_files, 1, (kit_targ[]){ KIT_TN("n", 2) }), "2 files");
    SAME(F(T_files, 1, (kit_targ[]){ KIT_TN("n", 0) }), "0 files");
    SAME(F(T_files, 1, (kit_targ[]){ KIT_TN("n", -1) }), "-1 files");
    SAME(F(T_zero, 1, (kit_targ[]){ KIT_TN("n", 0) }), "nothing");   /* an exact key before the plural category */
    SAME(F(T_zero, 1, (kit_targ[]){ KIT_TN("n", 7) }), "7 items");
    SAME(F(T_word, 1, (kit_targ[]){ KIT_TS("kind", "cat") }), "a cat");
    SAME(F(T_word, 1, (kit_targ[]){ KIT_TS("kind", "dog") }), "something else");
    SAME(F(T_nested, 2, (kit_targ[]){ KIT_TS("a", "x"), KIT_TN("n", 1) }), "x and one");
    SAME(F(T_nested, 2, (kit_targ[]){ KIT_TS("a", "x"), KIT_TN("n", 3) }), "x and 3");
    SAME(F(T_nested, 2, (kit_targ[]){ KIT_TS("a", "y"), KIT_TN("n", 3) }), "not x");
    SAME(kit_tr(C, T_literal), "braces {here}");
    SAME(kit_tr(C, T_multi), "first line\nsecond line");
    SAME(kit_tr(C, T_format), "%d unchanged lines");
#if defined(__APPLE__)
    SAME(kit_tr(C, T_key), "Command");
#elif defined(_WIN32)
    SAME(kit_tr(C, T_key), "Control (Windows)");
#else
    SAME(kit_tr(C, T_key), "Control");
#endif
    CHECK(kit_tr(C, T_key) == kit_tr(C, T_key));   /* $platform only: made once, kept */
    SAME(kit_tr(C, -1), "");
    SAME(kit_tr(C, T_COUNT), "");
    SAME(kit_tr(NULL, 0), "");
    SAME(F(T_COUNT, 0, NULL), "");
}

static void chinese(void) {
    kit_tr_set_locale(KIT_LOCALE_ZH_CN);
    SAME(kit_tr(C, T_plain), "你好");
    SAME(F(T_two, 2, (kit_targ[]){ KIT_TS("a", "1"), KIT_TS("b", "2") }), "2 和 1");   /* its own word order */
    SAME(F(T_files, 1, (kit_targ[]){ KIT_TN("n", 1) }), "1 个文件");                   /* only "other" in Chinese */
    SAME(F(T_zero, 1, (kit_targ[]){ KIT_TN("n", 0) }), "没有");
    SAME(F(T_nested, 2, (kit_targ[]){ KIT_TS("a", "x"), KIT_TN("n", 1) }), "x 和 1");
    SAME(kit_tr(C, T_only_en), "Only English");                                          /* not translated: English */
    SAME(kit_tr(C, T_multi), "第一行\n第二行");
#if defined(__APPLE__)
    SAME(kit_tr(C, T_key), "Command");
#else
    SAME(kit_tr(C, T_key), "Ctrl");
#endif
}

static void cutting(void) {
    kit_tr_set_locale(KIT_LOCALE_ZH_CN);
    char small[8];   /* "你好，" is 9 bytes: cut at a character, never inside one */
    for (size_t cap = 0; cap <= sizeof small; cap++) {
        memset(small, 'x', sizeof small);
        kit_tr_fmt(small, cap, C, T_var, 1, (kit_targ[]){ KIT_TS("name", "Ada") });
        if (cap) { CHECK(strlen(small) < cap); CHECK(valid_utf8(small)); }
        else CHECK(small[0] == 'x');   /* nothing written into no room */
    }
    kit_tr_fmt(small, sizeof small, C, T_var, 1, (kit_targ[]){ KIT_TS("name", "Ada") });
    SAME(small, "你好");
    char big[KIT_TR_ROT_CAP * 2];
    memset(big, 'a', sizeof big - 1);
    big[sizeof big - 1] = 0;
    const char *r = kit_tr_rot(C, T_var, 1, (kit_targ[]){ KIT_TS("name", big) });
    CHECK(strlen(r) == KIT_TR_ROT_CAP - 1);
}

static void rotating(void) {
    const char *first = kit_tr_rot(C, T_files, 1, (kit_targ[]){ KIT_TN("n", 1) });
    const char *seen[KIT_TR_ROT_BUFS];
    seen[0] = first;
    for (int i = 1; i < KIT_TR_ROT_BUFS; i++) seen[i] = kit_tr_rot(C, T_files, 1, (kit_targ[]){ KIT_TN("n", i) });
    for (int i = 1; i < KIT_TR_ROT_BUFS; i++) CHECK(seen[i] != first);
    CHECK(kit_tr_rot(C, T_plain, 0, NULL) == first);   /* the 33rd reuses the first's */
}

static void finding(void) {
    CHECK(kit_tr_find(C, "t-plain") == T_plain);
    CHECK(kit_tr_find(C, "t-format") == T_format);
    CHECK(kit_tr_find(C, "t-none") == -1);
    CHECK(kit_tr_find(C, NULL) == -1);
    CHECK(kit_tr_find(NULL, "t-plain") == -1);
}

static void languages(void) {
    CHECK(kit_tr_locales() == KIT_TR_LOCALES);
    SAME(kit_tr_tag(KIT_LOCALE_EN_US), "en-US");
    SAME(kit_tr_tag(KIT_LOCALE_ZH_CN), "zh-CN");
    SAME(kit_tr_tag(-1), "");
    SAME(kit_tr_tag(KIT_TR_LOCALES), "");
    SAME(kit_tr_native_name(KIT_LOCALE_ZH_CN), "简体中文");
    CHECK(kit_tr_locale_at(KIT_TR_LOCALES) == NULL);
    CHECK(kit_tr_match("zh-Hans-CN") == KIT_LOCALE_ZH_CN);
    CHECK(kit_tr_match("zh_CN") == KIT_LOCALE_ZH_CN);
    CHECK(kit_tr_match("zh-TW") == KIT_LOCALE_ZH_CN);
    CHECK(kit_tr_match("ZH") == KIT_LOCALE_ZH_CN);
    CHECK(kit_tr_match("en_GB.UTF-8") == KIT_LOCALE_EN_US);
    CHECK(kit_tr_match("en_US@rg=cnzzzz") == KIT_LOCALE_EN_US);
    CHECK(kit_tr_match("fr-FR") == -1);
    CHECK(kit_tr_match("e") == -1);
    CHECK(kit_tr_match("") == -1);
    CHECK(kit_tr_match(NULL) == -1);
#if KIT_TR_PSEUDO
    CHECK(kit_tr_match("en-XA") == KIT_LOCALE_EN_XA);
    CHECK(kit_tr_match("ar_XB") == KIT_LOCALE_AR_XB);
#else
    CHECK(kit_tr_match("en-XA") == KIT_LOCALE_EN_US);
#endif
    SAME(kit_tr_plural_category(KIT_LOCALE_EN_US, 1), "one");
    SAME(kit_tr_plural_category(KIT_LOCALE_EN_US, 11), "other");
    SAME(kit_tr_plural_category(KIT_LOCALE_ZH_CN, 1), "other");

    kit_tr_set_locale(KIT_LOCALE_EN_US);
    unsigned e = kit_tr_epoch();
    kit_tr_set_locale(KIT_LOCALE_EN_US);
    CHECK(kit_tr_epoch() == e);                  /* the same language: no change */
    kit_tr_set_locale(KIT_LOCALE_ZH_CN);
    CHECK(kit_tr_epoch() == e + 1);
    kit_tr_set_locale(-1);
    kit_tr_set_locale(KIT_TR_LOCALES);
    CHECK(kit_tr_locale() == KIT_LOCALE_ZH_CN);  /* out of range: ignored */
    CHECK(!kit_tr_rtl());
}

static void pseudo(void) {
#if KIT_TR_PSEUDO
    kit_tr_set_locale(KIT_LOCALE_EN_XA);
    const char *s = kit_tr(C, T_plain);
    CHECK(s[0] == '[' && s[strlen(s) - 1] == ']');
    CHECK(strlen(s) > strlen("[Hello]"));       /* accented and longer */
    CHECK(!strstr(s, "Hello"));
    CHECK(valid_utf8(s));
    s = kit_tr(C, T_format);
    CHECK(strstr(s, "%d") != NULL);              /* CUI's own formats kept */
    s = F(T_files, 1, (kit_targ[]){ KIT_TN("n", 1) });
    CHECK(!strstr(s, "1"));                      /* "one file": still the plural variant */
    s = F(T_var, 1, (kit_targ[]){ KIT_TS("name", "Ada") });
    CHECK(strstr(s, "Ada") != NULL);             /* variables as they are */
    CHECK(!kit_tr_rtl());

    kit_tr_set_locale(KIT_LOCALE_AR_XB);
    CHECK(kit_tr_rtl());
    s = kit_tr(C, T_plain);
    CHECK(strstr(s, "\xe2\x80\xae" "Hello" "\xe2\x80\xac") != NULL);   /* U+202E Hello U+202C */
    s = kit_tr(C, T_format);
    CHECK(strstr(s, "%d") != NULL);
#endif
}

static void kit_words(void) {
    kit_tr_set_locale(KIT_LOCALE_EN_US);
    char d[32];
    kit_duration_text(d, sizeof d, 190);
    SAME(d, "3m 10s");
    kit_duration_text(d, sizeof d, 45);
    SAME(d, "45s");
    SAME(kit_theme_label(kit_theme_default(true)), "Night");
    SAME(kit_theme_label(kit_theme_default(false)), "Day");
    SAME(kit_tr_month_short(0), "Jan");
    SAME(kit_tr_month_short(-1), "Dec");
    SAME(kit_tr_month_short(12), "Jan");
    kit_tr_set_locale(KIT_LOCALE_ZH_CN);
    kit_duration_text(d, sizeof d, 190);
    SAME(d, "3 分 10 秒");
    SAME(kit_theme_label(kit_theme_default(true)), "夜");
    SAME(kit_tr_month_short(2), "3月");
    kit_set_host(&(kit_host){ .elapsed = NULL });
}

static void cui_words(void) {
    cui_sw_renderer *sw = cui_sw_create();
    cui_ctx *ui = cui_create(&(cui_ctx_desc){ .renderer = cui_sw_iface(sw) });
    kit_tr_set_locale(KIT_LOCALE_EN_US);
    kit_tr_cui_strings(ui);
    const cui_strings *t = cui_get_strings(ui);
    CHECK(t != NULL);
    if (t) { SAME(t->today, "Today"); SAME(t->month[11], "December"); SAME(t->weekday_min[6], "Su"); SAME(t->files_empty, "This folder is empty"); }
    kit_tr_set_locale(KIT_LOCALE_ZH_CN);
    kit_tr_cui_strings(ui);
    t = cui_get_strings(ui);
    if (t) { SAME(t->today, "今天"); SAME(t->month_year, "%Y年%M"); SAME(t->weekday[0], "星期一"); SAME(t->unchanged_lines, "%d 行未改动"); }
    cui_destroy(ui);
    cui_sw_destroy(sw);
}

int main(void) {
    english();
    chinese();
    cutting();
    rotating();
    finding();
    languages();
    pseudo();
    kit_words();
    cui_words();
    printf("%s: %d checks, %d failed%s\n", fails ? "FAIL" : "ok", checks, fails, KIT_TR_PSEUDO ? " (with the pseudo languages)" : "");
    return fails ? 1 : 0;
}
