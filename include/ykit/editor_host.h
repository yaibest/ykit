/* What the editor asks of the program (kit_editor_set_host, once, before the first frame): its words, its shortcuts, its
 * settings, where its files and its project's data come from, and what its own pieces do (backups, links, blame, the
 * code's navigation, formatting). Each entry NULL: the editor does without (no such menu item, nothing shown). */
#ifndef KIT_EDITOR_HOST_H
#define KIT_EDITOR_HOST_H

#include <cui/cui.h>
#include "syntax/syntax.h"
#include "syntax/lint.h"
#include "syntax/langset.h"
#include "syntax/suggest.h"   /* yb_link (link_at) */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* a variable of a message (the program's message format): a text, or a number when s is NULL */
typedef struct { const char *name; const char *s; long long n; } kit_word_arg;

/* the editor's commands, a shortcut each (the program's: kit_editor_host.command / keys) */
enum {
    KIT_ED_NONE, KIT_ED_SELECT_NEXT, KIT_ED_FOLD, KIT_ED_UNFOLD, KIT_ED_SELECT_ALL, KIT_ED_COPY_REFERENCE, KIT_ED_COPY, KIT_ED_CUT,
    KIT_ED_PASTE, KIT_ED_BOOKMARK, KIT_ED_BOOKMARKS, KIT_ED_UNDO, KIT_ED_REDO, KIT_ED_SAVE, KIT_ED_FORMAT, KIT_ED_REPLACE,
    KIT_ED_FIND, KIT_ED_DEFINITION, KIT_ED_USAGES, KIT_ED_NEXT_PROBLEM, KIT_ED_PREV_PROBLEM, KIT_ED_COMMENT, KIT_ED_RENAME,
    KIT_ED_SUGGEST, KIT_ED_BLOCK_COMMENT, KIT_ED_TRANSLATE_SEL, KIT_ED_COMMANDS
};

/* the settings it reads (kit_editor_host.pref) */
enum {
    KIT_EDP_AUTO_CLOSE, KIT_EDP_CONTINUE_COMMENTS, KIT_EDP_PROBLEMS, KIT_EDP_PROBLEM_HINTS, KIT_EDP_SELECTION_SPACES, KIT_EDP_STICKY,
    KIT_EDP_SUGGEST, KIT_EDP_WORD_COMPLETE, KIT_EDP_COUNT
};

struct ed_doc;

/* a folder's listing (the program's, borrowed for the frame): its entries' names, which are folders, which git ignores */
typedef struct { char *const *names; const bool *dirs, *ignored; int n; } kit_ed_dir;
/* the project's file index (borrowed for the frame): its files' paths, nfiles of them first, then its folders ("a/") */
typedef struct { const char *const *p; int n, nfiles; } kit_ed_index;

typedef struct {
    /* a message's text by its name ("editor-find"), with its variables, valid for this frame; NULL: the name */
    const char *(*word)(const char *name, int n, const kit_word_arg *args);
    int (*command)(int mods, cui_key key);    /* the editor's command bound to it (KIT_ED_*), KIT_ED_NONE none */
    int (*keys)(int command);                 /* the program's key id for a command (kit_menu_item.keys), 0 none */
    int (*pref)(int which);                   /* KIT_EDP_*: a setting's value */
    const float *size, *line;                 /* the code's font size, its line's height (read each frame) */
    float (*line_top)(cui_ctx *ui, cui_font font, float size, float y, float lh);   /* a code line's text placement */
    void (*toast)(const char *text, int tone);                                      /* a passing message to the person */
    /* the languages: the set in use, a language by a file's name, one held for the analysis thread (and let go) */
    const yb_syn_set *(*syn_set)(void);
    const yb_language *(*syn_detect)(const char *path);
    const yb_syn_set *(*syn_hold)(void);
    void (*syn_drop)(const yb_syn_set *s);
    /* the project's: its files (for completing paths), the problems its checkers found in a file, its folders' listing */
    const kit_ed_index *(*file_index)(int64_t root, uint64_t *ver);   /* NULL: not there (yet) */
    const yb_problem *(*problems)(int64_t root, const char *path, int *n);   /* NULL: none checked yet */
    bool (*dir)(int64_t root, const char *path, kit_ed_dir *out, uint64_t *ver);   /* false: not listed (yet) */
    const cui_line_mark *(*marks)(int64_t root, const char *path, bool idle, int *n);   /* the gutter's change marks (git's) */
    uint64_t (*epoch)(void);   /* the source of those versions: a new one, the versions start again */
    /* its own pieces, given the current document (ykit/editor_internal.h's D): what they do */
    void (*save)(int64_t root, const char *path, const char *text, size_t n);   /* to the disk (the answer: kit_editor_saved) */
    void (*translate)(cui_ctx *ui, const char *text, size_t n, cui_rect at);
    size_t translate_in;                          /* the most of a selection it takes (cut at a character) */
    bool (*nav_shown)(void);                      /* navigate's results showing: Return, Esc, up and down are theirs */
    bool testing;                                 /* a self test runs: what it drew kept for it to ask */
    bool steady;                                  /* pictures compared byte for byte: the caret never blinks off, the
                                                   * overlay scrollbar shows only while hovered (no timed fade) */
    void (*navigate)(cui_ctx *ui, bool usages);   /* F12: the definitions (or uses) of the name at the caret, the project's */
    void (*open_query)(cui_ctx *ui, const char *q);   /* the program's picker on a query ("*" bookmarks) */
    bool (*follow_link)(cui_ctx *ui, size_t at);  /* the link at a byte followed (links: a path, a URL) */
    bool (*link_at)(size_t at, yb_link *out, size_t *line_start);
    void (*links_frame)(void);
    bool (*blame_text)(size_t line, char *out, size_t cap);
    bool (*fix_problems)(void);
    void (*ask_agent)(void);
    void (*format_doc)(void);
    void (*backup_tick)(double now);
    void (*put_away)(void);
    /* the program's marks in the completion list: a folder (15 x 12 at its top left), a file's kind, a symbol's kind */
    void (*icon_folder)(cui_ctx *ui, float x, float y, bool open, cui_color c);
    void (*icon_file)(cui_ctx *ui, float x, float cy, const char *name, bool dark);
    void (*icon_symbol)(cui_ctx *ui, float x, float y, int kind, cui_color c);
    /* a go-to the program asked for (a search's hit, a definition): its line from 1 (0 none), the column and length of
     * what to select there; taken (cleared) once done */
    bool (*goto_take)(int *line, int *at, int *len);
    int (*doc_sync)(int64_t root, const char *path);   /* the pane's document of that file, up to date: 1, 0 on its way, -1 none */
} kit_editor_host;

void kit_editor_set_host(const kit_editor_host *h);   /* copied */
extern kit_editor_host kit_ed_host;                   /* (the editor's pieces read it) */

/* the editor's words and their variables, through the host (EW: a message; EWS: with variables, for this frame;
 * EWF: into a buffer); a name is the program's message's ("editor-find"), its variables ES / EN */
const char *kit_ed_word(const char *name, int n, const kit_word_arg *args);
#define KIT_ED__N(...) ((int)(sizeof((kit_word_arg[]){ __VA_ARGS__ }) / sizeof(kit_word_arg)))
#define EW(name) kit_ed_word((name), 0, NULL)
#define EWS(name, ...) kit_ed_word((name), KIT_ED__N(__VA_ARGS__), (const kit_word_arg[]){ __VA_ARGS__ })
#define EWF(out, cap, name, ...) yb_snprintf((out), (cap), "%s", EWS(name, __VA_ARGS__))
#define ES(name, v) ((kit_word_arg){ (name), (v) ? (v) : "", 0 })
#define EN(name, v) ((kit_word_arg){ (name), NULL, (long long)(v) })
#define EK(cmd) (kit_ed_host.keys ? kit_ed_host.keys(cmd) : 0)
/* the host's pieces, called where they are there */
static inline void kit_ed_toast(const char *s, int tone) { if (kit_ed_host.toast) kit_ed_host.toast(s, tone); }
static inline void kit_ed_navigate(cui_ctx *ui, bool usages) { if (kit_ed_host.navigate) kit_ed_host.navigate(ui, usages); }
static inline void kit_ed_open_query(cui_ctx *ui, const char *q) { if (kit_ed_host.open_query) kit_ed_host.open_query(ui, q); }
static inline void kit_ed_translate(cui_ctx *ui, const char *s, size_t n, cui_rect at) { if (kit_ed_host.translate) kit_ed_host.translate(ui, s, n, at); }
#define EP(which) (kit_ed_host.pref ? kit_ed_host.pref(which) : 0)

#endif
