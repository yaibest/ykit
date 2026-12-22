/* ykit/i18n.h: looking up, variables, plurals, the program's languages and falling back, cutting, packs, YKit's own
 * words and CUI's. The program's catalog is tests/i18n/locales (en-US, ja-JP, zh-CN and the pseudo ones), its pack for
 * YKit tests/i18n/pack (tools/gen-i18n.py: see en-US/test.ftl). Each part sets the language it needs; the packs are
 * added last (they stay). */
#include "ykit/i18n.h"
#include "ykit/look.h"
#include "ykit/kit.h"
#include "ykit/theme.h"
#include "i18n/test_tr_ids.h"

void kit__count(char *out, size_t cap, int kind, int n);   /* (YKit's own: src/kit_internal.h) */

#include <cui/cui_render.h>
#ifndef KIT_TR_PSEUDO
#define KIT_TR_PSEUDO 0   /* (YKit built without YKIT_PSEUDO_LOCALES) */
#endif
#include <stdio.h>
#include <string.h>

extern const kit_tr_pack kit_tr_pack_test[];   /* (tests/i18n/test_pack.c) */
extern const int kit_tr_pack_test_count;

static int fails, checks;

#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)
#define SAME(a, b) do { const char *a_ = (a), *b_ = (b); checks++; \
    if (strcmp(a_, b_)) { fails++; printf("FAIL %s:%d: \"%s\" is not \"%s\"\n", __FILE__, __LINE__, a_, b_); } } while (0)

static const kit_tr_catalog *C = &kit_tr_test;
static char buf[256];

static const char *F(int id, int n, const kit_targ *a) { return kit_tr_fmt(buf, sizeof buf, C, id, n, a); }
static const char *K(const char *name) { return kit_tr(&kit_tr_kit, kit_tr_find(&kit_tr_kit, name)); }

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
    SAME(kit_tr_locale(), "en-US");   /* until set */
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
    kit_tr_set_locale("zh-CN");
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
    SAME(kit_tr_lang_of(C), "zh-CN");
    SAME(kit_tr_lang_of(&kit_tr_kit), "zh-CN");
    kit_tr_set_locale("zh-TW");                  /* the same language: zh-CN's table */
    SAME(kit_tr_lang_of(C), "zh-CN");
    SAME(kit_tr(C, T_plain), "你好");
    kit_tr_set_locale("zh_CN.UTF-8");            /* as a system gives it */
    SAME(kit_tr_locale(), "zh-CN");
}

/* ja-JP: the program has it, YKit has not */
static void the_programs_language(void) {
    kit_tr_set_locale("ja-JP");
    SAME(kit_tr_lang_of(C), "ja-JP");
    SAME(kit_tr_lang_of(&kit_tr_kit), "en-US");  /* YKit's words: English */
    SAME(kit_tr(C, T_plain), "こんにちは");
    SAME(F(T_var, 1, (kit_targ[]){ KIT_TS("name", "Ada") }), "こんにちは、Ada");
    /* t-files is not in ja-JP: English's text, and English's plurals with it (Japanese's would say "other") */
    SAME(F(T_files, 1, (kit_targ[]){ KIT_TN("n", 1) }), "one file");
    SAME(K("kit-reset"), "Reset");
    SAME(kit_theme_label(kit_theme_default(true)), "Night");
    kit_tr_set_locale("fr-FR");                  /* nobody has it: English */
    SAME(kit_tr_lang_of(C), "en-US");
    SAME(kit_tr(C, T_plain), "Hello");
}

static void cutting(void) {
    kit_tr_set_locale("zh-CN");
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
    char tag[KIT_TR_TAG_CAP * 2];   /* a tag longer than kept: cut, no harm */
    memset(tag, 'z', sizeof tag - 1);
    tag[sizeof tag - 1] = 0;
    kit_tr_set_locale(tag);
    CHECK(strlen(kit_tr_locale()) == KIT_TR_TAG_CAP - 1);
    SAME(kit_tr_lang_of(C), "en-US");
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
    CHECK(C->nlangs == 5);                       /* the program's: en-US, ja-JP, zh-CN, en-XA, ar-XB */
    SAME(C->langs[0].tag, "en-US");
    static const char *const mine[] = { "en-US", "ja-JP", "zh-CN" };
    CHECK(kit_tr_match("zh-Hans-CN", mine, 3) == 2);
    CHECK(kit_tr_match("zh_CN", mine, 3) == 2);
    CHECK(kit_tr_match("ZH", mine, 3) == 2);
    CHECK(kit_tr_match("en_GB.UTF-8", mine, 3) == 0);
    CHECK(kit_tr_match("en_US@rg=cnzzzz", mine, 3) == 0);
    CHECK(kit_tr_match("ja", mine, 3) == 1);
    CHECK(kit_tr_match("fr-FR", mine, 3) == -1);
    CHECK(kit_tr_match("e", mine, 3) == -1);
    CHECK(kit_tr_match("", mine, 3) == -1);
    CHECK(kit_tr_match(NULL, mine, 3) == -1);
    CHECK(kit_tr_match("en", NULL, 0) == -1);
    SAME(kit_tr_plural_category(KIT_PLURAL_ONE_OTHER, 1), "one");
    SAME(kit_tr_plural_category(KIT_PLURAL_ONE_OTHER, 11), "other");
    SAME(kit_tr_plural_category(KIT_PLURAL_OTHER, 1), "other");

    kit_tr_set_locale("en-US");
    unsigned e = kit_tr_epoch();
    kit_tr_set_locale("en-us");
    CHECK(kit_tr_epoch() == e);                  /* the same language: no change */
    kit_tr_set_locale("zh-CN");
    CHECK(kit_tr_epoch() == e + 1);
    kit_tr_set_locale(NULL);
    kit_tr_set_locale("");
    kit_tr_set_locale(".UTF-8");
    SAME(kit_tr_locale(), "zh-CN");              /* nothing: ignored */
    CHECK(!kit_tr_rtl(C));
}

static void pseudo(void) {
    kit_tr_set_locale("en-XA");                  /* the program's catalog has them (--pseudo) */
    SAME(kit_tr_lang_of(C), "en-XA");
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
    CHECK(!kit_tr_rtl(C));
#if KIT_TR_PSEUDO
    SAME(kit_tr_lang_of(&kit_tr_kit), "en-XA");  /* YKit's own, built with YKIT_PSEUDO_LOCALES */
    CHECK(K("kit-reset")[0] == '[');
#else
    SAME(kit_tr_lang_of(&kit_tr_kit), "en-US");  /* without: YKit's words in English, the program's pseudo */
#endif
    kit_tr_set_locale("ar-XB");
    CHECK(kit_tr_rtl(C));
    s = kit_tr(C, T_plain);
    CHECK(!strcmp(s, "\xe2\x80\x8f" "Hello" "\xe2\x80\x8f"));   /* between right-to-left marks (U+200F) */
    s = kit_tr(C, T_format);
    CHECK(strstr(s, "%d") != NULL);
}

static void kit_words(void) {
    kit_tr_set_locale("en-US");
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
    kit_tr_set_locale("zh-CN");
    kit_duration_text(d, sizeof d, 190);
    SAME(d, "3 分 10 秒");
    SAME(kit_theme_label(kit_theme_default(true)), "夜");
    SAME(kit_tr_month_short(2), "3月");
}

static void host_count(char *out, size_t cap, int kind, int n) { if (kind == 2) kit_tr_fmt(out, cap, &kit_tr_test, T_files, 1, (kit_targ[]){ KIT_TN("n", n) }); }

static void host_words(void) {   /* a host's words for some kinds, YKit's for the rest (ykit/stack.h's counts) */
    kit_tr_set_locale("en-US");
    kit_set_host(&(kit_host){ .count = host_count });
    char n[48];
    kit__count(n, sizeof n, 2, 3);
    SAME(n, "3 files");
    kit__count(n, sizeof n, 0, 3);
    SAME(n, "3 waiting");
    kit_set_host(&(kit_host){ 0 });
    kit__count(n, sizeof n, 1, 2);
    SAME(n, "2 to review");
}

static void cui_words(void) {
    cui_sw_renderer *sw = cui_sw_create();
    cui_ctx *ui = cui_create(&(cui_ctx_desc){ .renderer = cui_sw_iface(sw) });
    kit_tr_set_locale("en-US");
    kit_tr_cui_strings(ui);
    const cui_strings *t = cui_get_strings(ui);
    CHECK(t != NULL);
    if (t) { SAME(t->today, "Today"); SAME(t->month[11], "December"); SAME(t->weekday_min[6], "Su"); SAME(t->files_empty, "This folder is empty"); }
    kit_tr_set_locale("zh-CN");
    kit_tr_cui_strings(ui);
    t = cui_get_strings(ui);
    if (t) { SAME(t->today, "今天"); SAME(t->month_year, "%Y年%M"); SAME(t->weekday[0], "星期一"); SAME(t->unchanged_lines, "%d 行未改动"); }
    kit_tr_set_locale("ja-JP");                  /* YKit has no Japanese: CUI's words in English */
    kit_tr_cui_strings(ui);
    t = cui_get_strings(ui);
    if (t) SAME(t->today, "Today");
    cui_destroy(ui);
    cui_sw_destroy(sw);
}

static void packs(void) {
    /* refused: for another catalog, or nothing YKit knows */
    CHECK(!kit_tr_add_pack(C, &kit_tr_pack_test[0]));
    static const char *const unknown_n[] = { "kit-no-such-word" }, *const unknown_p[] = { "?" };
    kit_tr_pack none = { "kit", "ja-JP", KIT_PLURAL_OTHER, false, 1, unknown_n, unknown_p };
    CHECK(!kit_tr_add_pack(&kit_tr_kit, &none));
    CHECK(!kit_tr_add_pack(&kit_tr_kit, NULL));
    unsigned e = kit_tr_epoch();
    for (int i = 0; i < kit_tr_pack_test_count; i++) CHECK(kit_tr_add_pack(&kit_tr_kit, &kit_tr_pack_test[i]));
    CHECK(kit_tr_epoch() == e + (unsigned)kit_tr_pack_test_count);   /* each pack: a change */

    kit_tr_set_locale("ja-JP");                  /* YKit in Japanese now, from the program's pack */
    SAME(kit_tr_lang_of(&kit_tr_kit), "ja-JP");
    SAME(K("kit-reset"), "リセット");
    char d[32];
    kit_duration_text(d, sizeof d, 190);
    SAME(d, "3 分 10 秒");
    SAME(K("kit-today"), "Today");               /* not in the pack: English */
    kit_tr_set_locale("zh-CN");                  /* the program's wording ahead of YKit's, YKit's for the rest */
    SAME(K("kit-reset"), "重置");
    SAME(K("kit-today"), "今天");
    kit_tr_set_locale("en-US");
    SAME(K("kit-reset"), "Reset");

    /* a pack with a name YKit no longer has fits still: the rest is taken */
    static const char *const mixed_n[] = { "kit-gone", "kit-today" }, *const mixed_p[] = { "x", "Aujourd'hui" };
    kit_tr_pack mixed = { "kit", "en-GB", KIT_PLURAL_ONE_OTHER, false, 2, mixed_n, mixed_p };
    CHECK(kit_tr_add_pack(&kit_tr_kit, &mixed));
    kit_tr_set_locale("en-GB");
    SAME(K("kit-today"), "Aujourd'hui");         /* the exact tag (the pack) before the same language (en-US) */
    SAME(K("kit-reset"), "Reset");
    int added = kit_tr_pack_test_count + 1;
    while (added < KIT_TR_PACKS_MAX) { CHECK(kit_tr_add_pack(&kit_tr_kit, &mixed)); added++; }
    CHECK(!kit_tr_add_pack(&kit_tr_kit, &mixed));   /* full */
}

int main(void) {
    english();
    chinese();
    the_programs_language();
    cutting();
    rotating();
    finding();
    languages();
    pseudo();
    kit_words();
    host_words();
    cui_words();
    packs();
    printf("%s: %d checks, %d failed%s\n", fails ? "FAIL" : "ok", checks, fails, KIT_TR_PSEUDO ? "" : " (YKit without its pseudo languages)");
    return fails ? 1 : 0;
}
