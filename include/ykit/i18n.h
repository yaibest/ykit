/* The interface's text in the language chosen: Fluent messages (a subset), one folder per language, turned into C
 * tables by tools/gen-i18n.py (generated files are not edited: change the .ftl and run it). Taken from ycode
 * (src/ui/lang/tr.c, 2026-12-21), which does it the way Winc does (crates/winc-i18n, Apache-2.0).
 *
 * The languages are the program's. A catalog is one set of messages with the languages it has: the program's own
 * (its generator run, its enum), YKit's (its parts' words and CUI's: kit_tr_kit, internal). The program says which
 * language is in use, by its tag (kit_tr_set_locale("zh-CN")); each catalog then takes its closest table: the same
 * tag, else the same language (zh-TW: zh-CN), else en-US, the source. A catalog without the language shows English
 * (YKit's words, when the program has a language YKit has not), with English's plurals. The program may give a catalog
 * a pack of its own (kit_tr_add_pack: YKit's words in another language, or other wording), ahead of the catalog's own.
 *
 *   kit_tr(&kit_tr_app, TR_settings_title)                    a message with no variables: static text
 *   kit_tr_fmt(buf, sizeof buf, &cat, ID, 1, (kit_targ[]){ KIT_TN("n", 3) })   one with variables, into buf
 *   kit_tr_rot(&cat, ID, 1, (kit_targ[]){ ... })               the same in a rotating buffer (a label for this frame)
 *
 * A program wraps these in its own short macros (ycode's TR, TRF, TRS). Variables are strings (KIT_TS) or numbers
 * (KIT_TN); a number picks a plural variant by the rules of the table the text comes from ([one], [other]).
 * $platform is always there: macos, windows or linux. When a message is missing from the table chosen, the next one
 * down gives it (a pack, the catalog's own table of that language, en-US), and the id itself when none has it.
 *
 * Looking up is an array index; a message with only $platform in it is formatted once per table and kept. Nothing
 * allocates per frame. UI thread only. No CUI in this header: a program's part without a window (a tray in its own
 * process) may use it. */
#ifndef KIT_I18N_H
#define KIT_I18N_H

#include <stdbool.h>
#include <stddef.h>

/* rule sets choosing a plural variant (i18n.c kit_tr_plural_category); the generator knows which language has which
 * (tools/gen-i18n.py LANGS); a language with other rules needs one more here and its tests */
typedef enum { KIT_PLURAL_ONE_OTHER, KIT_PLURAL_OTHER } kit_plural;

typedef struct {
    const char *tag;                     /* "zh-CN" */
    kit_plural plural;
    bool rtl;                            /* written right to left: the program sets its root's direction (kit_tr_rtl) */
    const char *const *table;            /* [the catalog's count]: a pattern, or NULL (the next table down gives it) */
} kit_tr_lang;

#define KIT_TR_PACKS_MAX 8               /* packs a catalog takes (kit_tr_add_pack: false past it) */
#define KIT_TR_CACHE_LANGS 24            /* tables whose $platform-only messages are kept; past it they are formatted each time */
#define KIT_TR_TAG_CAP 32                /* bytes of a language tag kept (kit_tr_set_locale); longer is cut */

typedef struct {                         /* a catalog's changing part: the generator gives each catalog one, zeroed */
    unsigned epoch;                      /* the tables below are for this kit_tr_epoch()+1 (0: not yet) */
    const kit_tr_lang *chain[3];         /* where text comes from, first first: a pack, the catalog's own, en-US */
    int nchain;
    kit_tr_lang packs[KIT_TR_PACKS_MAX]; /* (tables made by kit_tr_add_pack, by the catalog's ids) */
    int npacks;
    const kit_tr_lang *cached[KIT_TR_CACHE_LANGS];
    char **cache[KIT_TR_CACHE_LANGS];    /* [count] each, made on first use */
} kit_tr_state;

typedef struct {                         /* what gen-i18n.py makes */
    const char *name;                    /* "kit" */
    int count;
    const char *const *names;            /* the ids, sorted */
    const unsigned char *kinds;          /* 0 plain text, 1 only $platform in it, 2 other variables */
    const kit_tr_lang *langs;            /* the languages it has, langs[0] en-US (the source: every message) */
    int nlangs;
    kit_tr_state *state;
} kit_tr_catalog;

/* a program's text for another catalog's messages (gen-i18n.py --for): by the messages' names, so a pack made for an
 * older or newer version of that catalog still fits (names it no longer has are left out) */
typedef struct {
    const char *catalog;                 /* the one it is for: "kit" */
    const char *tag;
    kit_plural plural;
    bool rtl;
    int n;
    const char *const *names, *const *patterns;
} kit_tr_pack;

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

/* the language in use, the program's: one for the whole program; "en-US" until set. The tag as the system gives it
 * is fine ("zh_CN.UTF-8", "en_US@rg=cnzzzz": only the part before . or @, _ read as -). */
void kit_tr_set_locale(const char *tag);
const char *kit_tr_locale(void);                       /* the tag set, tidied: "zh-CN" */
unsigned kit_tr_epoch(void);                           /* one more at each change (and each pack): part of a key for text kept by its words */
const char *kit_tr_lang_of(const kit_tr_catalog *c);   /* the tag c's text comes in now: "en-US" when it has not the language */
bool kit_tr_rtl(const kit_tr_catalog *c);              /* that table is written right to left (the program asks of its own catalog) */
/* a system's tag against the program's languages: the same tag, else the same language; -1 none */
int kit_tr_match(const char *tag, const char *const *tags, int n);
const char *kit_tr_plural_category(kit_plural rules, long long n);   /* "one", "other" */
/* a pack for c (its name must be c's): ahead of c's own table of that language; false when it is not for c, c has
 * KIT_TR_PACKS_MAX already, or it has no message c knows. Once at the start; the pack stays the program's (static). */
bool kit_tr_add_pack(const kit_tr_catalog *c, const kit_tr_pack *p);

/* CUI's own words (calendars, a Markdown <details>, a diff's folded rows, the file browser) in the language in use,
 * from YKit's catalog: call it each frame for each context (cheap; the table is rebuilt only after a change). */
struct cui_ctx;
void kit_tr_cui_strings(struct cui_ctx *ui);
const char *kit_tr_month_short(int m);                 /* m 0..11 (wrapped): "Jan", "1月" */
extern const kit_tr_catalog kit_tr_kit;                /* YKit's own: for kit_tr_add_pack and kit_tr_lang_of */

#endif
