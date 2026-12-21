/* The interface's text in the language chosen: Fluent messages (a subset), one folder per language, turned into C
 * tables by tools/gen-i18n.py (generated files are not edited: change the .ftl and run it). Taken from ycode
 * (src/ui/lang/tr.c, 2026-12-21), which does it the way Winc does (crates/winc-i18n, Apache-2.0): en-US is the source,
 * a message missing from another language shows its English text, and the id itself shows when even English has none.
 *
 * A catalog is one set of messages: YKit's own (kit_tr_kit: its parts' words and CUI's), and each program's (its own
 * generator run, its own enum). All of them share one list of languages, YKit's (src/i18n/locales.txt, the order of
 * KIT_LOCALE_*), and one language in use, set once for the whole program.
 *
 *   kit_tr(&kit_tr_app, TR_settings_title)                    a message with no variables: static text
 *   kit_tr_fmt(buf, sizeof buf, &cat, ID, 1, (kit_targ[]){ KIT_TN("n", 3) })   one with variables, into buf
 *   kit_tr_rot(&cat, ID, 1, (kit_targ[]){ ... })               the same in a rotating buffer (a label for this frame)
 *
 * A program wraps these in its own short macros (ycode's TR, TRF, TRS). Variables are strings (KIT_TS) or numbers
 * (KIT_TN); a number picks a plural variant by the language's rules ([one], [other]). $platform is always there:
 * macos, windows or linux.
 *
 * Looking up is an array index; a message with only $platform in it is formatted once per language and kept (at most
 * one string per message and language). Nothing allocates per frame. UI thread only. */
#ifndef KIT_I18N_H
#define KIT_I18N_H

#include <cui/cui.h>
#include <stdbool.h>
#include <stddef.h>

#include "ykit/i18n_locales.h"   /* KIT_LOCALE_*, KIT_TR_LOCALES (generated from src/i18n/locales.txt) */

typedef enum { KIT_PLURAL_ONE_OTHER, KIT_PLURAL_OTHER } kit_plural;   /* rule sets (i18n.c kit_tr_plural); more with a language that needs them */

typedef struct {
    const char *tag;        /* "en-US" */
    const char *native;     /* "简体中文": the language's name in itself */
    kit_plural plural;
    bool rtl;               /* written right to left: the program sets its root's direction (CUI_DIRECTION_RTL) */
} kit_tr_locale_info;

typedef struct {            /* what gen-i18n.py makes: static, but for the cache */
    const char *name;                    /* "kit" */
    int count;
    const char *const *names;            /* the ids, sorted */
    const unsigned char *kinds;          /* 0 plain text, 1 only $platform in it, 2 other variables */
    const char *const *const *tables;    /* [KIT_TR_LOCALES][count]: a pattern, or NULL (English's then); a NULL table: none */
    char **cache;                        /* [KIT_TR_LOCALES * count]: kind 1's text, made on first use */
} kit_tr_catalog;

typedef struct { const char *name; const char *s; long long n; } kit_targ;
#define KIT_TS(name, v) ((kit_targ){ (name), (v) ? (v) : "", 0 })
#define KIT_TN(name, v) ((kit_targ){ (name), NULL, (long long)(v) })

#define KIT_TR_ROT_BUFS 32   /* kit_tr_rot's buffers: the 33rd call reuses the first's (labels are used the same frame) */
#define KIT_TR_ROT_CAP 512   /* bytes each; longer text is cut at a character */
#define KIT_TR_CACHE_CAP 1024   /* bytes of a $platform-only message kept (cut at a character) */

const char *kit_tr(const kit_tr_catalog *c, int id);    /* "" for an id out of range */
const char *kit_tr_fmt(char *out, size_t cap, const kit_tr_catalog *c, int id, int nargs, const kit_targ *args);
const char *kit_tr_rot(const kit_tr_catalog *c, int id, int nargs, const kit_targ *args);
int kit_tr_find(const kit_tr_catalog *c, const char *name);   /* "settings-title" -> its id, -1 when none */

/* the language in use: one for the program, KIT_LOCALE_EN_US until set */
void kit_tr_set_locale(int locale);                    /* out of range: ignored */
int kit_tr_locale(void);
unsigned kit_tr_epoch(void);                           /* one more at each change: part of a key for text kept by its words */
int kit_tr_locales(void);                              /* KIT_TR_LOCALES */
const kit_tr_locale_info *kit_tr_locale_at(int locale);   /* NULL out of range */
const char *kit_tr_tag(int locale);                    /* "en-US"; "" out of range */
const char *kit_tr_native_name(int locale);            /* "English", "简体中文" */
bool kit_tr_rtl(void);                                 /* the language in use is written right to left */
int kit_tr_match(const char *tag);                     /* "zh-Hans-CN", "en_GB.UTF-8" -> a language (by its first part); -1 none */
const char *kit_tr_plural_category(int locale, long long n);   /* "one", "other" */

/* CUI's own words (calendars, a Markdown <details>, a diff's folded rows, the file browser) in the language in use,
 * from YKit's catalog: call it each frame for each context (cheap; the table is rebuilt only after a change). */
void kit_tr_cui_strings(cui_ctx *ui);
const char *kit_tr_month_short(int m);                 /* m 0..11 (wrapped): "Jan", "1月" */

extern const kit_tr_locale_info kit_tr_locale_table[KIT_TR_LOCALES];   /* (generated: src/i18n/kit_tr_table.c) */

#endif
