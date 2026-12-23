/* The editor: a code editor, a document per pane (kit_editor_use), drawn with kit_editor_view; what it asks of the
 * program in kit_editor_host (editor_host.h). From ycode (its batch 18 step 4.5), the same. */
#ifndef KIT_EDITOR_H
#define KIT_EDITOR_H

#include <cui/cui.h>
#include "syntax/syntax.h"
#include "syntax/symbols.h"
#include "syntax/lint.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void kit_editor_syntax_changed(void);             /* park.c: the documents' languages found again in the new set */
bool kit_editor_test_follow(cui_ctx *ui, int line, int col);   /* Cmd+click there: a link followed */
int kit_editor_view(cui_ctx *ui, int64_t root, const char *path, bool idle);   /* a pane's document drawn: 1, 0 on its way, -1 none */
bool kit_editor_shows(void);
int kit_editor_lines(void);
void kit_editor_first_line(char *out, size_t cap);
bool kit_editor_input(cui_ctx *ui, const cui_input_event *e);   /* keys and text while the editor has the keyboard */
void kit_editor_saved(int64_t root, const char *path, bool ok);   /* EV_FILE_SAVED */
bool kit_editor_dirty(int64_t root, const char *path);          /* the open file has unsaved edits */
void kit_editor_test_edit(int line, const char *text);
void kit_editor_test_insert(int line, const char *text);   /* self test: typed, not saved */
int kit_editor_test_park_max(int n);   /* self test: the park area this small (A3); returns how many were pushed out since the last call */
void kit_editor_test_find(const char *q, const char *repl, int *found, int *left);   /* self test */
void kit_editor_test_find_open(const char *q);   /* bench: the find bar open on q */
void kit_editor_test_find_frame(const char *q);   /* self test: the bar open on q, searched the frame's way */
int kit_editor_test_find_count(bool *out);        /* self test: its matches (-1: not for this query), *out a search out */
void kit_editor_test_undo(void);
const char *kit_editor_test_lang(const char *name, const char *word, bool *keyword);   /* Y5: its language's id; word a keyword of it */
bool kit_editor_contains(const char *s);
bool kit_editor_focused(void);
void kit_editor_focus_next(void);
typedef struct { int line, col; size_t selected; bool crlf, tabs, read_only, can_lock, generated; int indent; const char *language; int errors, warnings; } kit_doc_status;   /* errors, warnings: lint's */
bool kit_editor_status(kit_doc_status *s);
void kit_editor_toggle_lock(void);
const yb_symbol *kit_editor_symbols(int *n);      /* the open document's symbols (syntax/symbols.c), cached */
int kit_editor_caret_line(void);
bool kit_editor_name_at_caret(char *out, size_t cap, const yb_language **lang, const char **path);
char *kit_editor_text(size_t *n);
void kit_editor_test_caret(int line, int col);
int kit_editor_caret_paints(void);
void kit_editor_test_select(int l0, int c0, int l1, int c1);   /* self test */
bool kit_editor_test_fold_point(int line, float *x, float *y);   /* self test: where a line's fold arrow is */   /* self test: frames that painted the caret */
void kit_editor_test_comment(void);
void kit_editor_test_scroll(int line);
void kit_editor_test_reveal(void);          /* self test: the caret brought into view next frame */
bool kit_editor_test_view(double *sy, double *sx, float *text_w, float *view_h, float *caret_x);   /* self test: the scroll both ways */
double kit_editor_top_line(void);           /* this pane's editor: the line at the top of its view (fraction scrolled past), -1 none */
void kit_editor_scroll_line(double line);   /* and the view moved to show that line at the top */
void kit_editor_test_fold(bool fold);
void kit_editor_test_fold_moving(bool fold);
bool kit_editor_test_fold_motion(void);
int kit_editor_rows(void);
bool kit_editor_opening(void);
enum { KIT_EDR_SAVE, KIT_EDR_FIND, KIT_EDR_REPLACE, KIT_EDR_COMMENT, KIT_EDR_FOLD, KIT_EDR_UNFOLD, KIT_EDR_DEFINITION, KIT_EDR_USAGES,
       KIT_EDR_SELECT_NEXT, KIT_EDR_BOOKMARK, KIT_EDR_FORMAT, KIT_EDR_COPY_REFERENCE };   /* kit_editor_run's */
extern int kit_editor_smooth_caret;   /* the caret slides when it moves: 0 off, 1 snappy, 2 gliding (Winc's smooth caret) */
bool kit_editor_run(int what);
void kit_editor_formatted(int64_t root, int seq, const char *path, const char *text, const char *err, bool quiet);   /* EV_FORMATTED (quiet: an err that is no failure) */
int kit_editor_bookmarks(const size_t **lines);           /* the open document's bookmarked lines, from 0, in order */
void kit_editor_line_text(size_t line, char *out, size_t cap);   /* a line's text without its indent */
bool kit_editor_test_bookmark(size_t line);               /* self test: toggle one; whether the line has one now */
void kit_editor_test_format(void);
bool kit_editor_test_drew(cui_ctx *ui, const char *path, char *first, size_t cap);   /* self test: that file drawn this frame or the last, its first line then */
#define KIT_EDITOR_SLOTS 4   /* the editor's panes (editor_internal.h YC_EDITORS) */
long kit_editor_find_runs(void);
int kit_editor_problems(const yb_problem **out);   /* the open file's problems as shown (lint), by line */
const char *kit_editor_problem_text(const yb_problem *pr);
void kit_editor_test_next_problem(void);   /* self test: F8 (lint) */
bool kit_editor_test_problem_point(cui_ctx *ui, float *x, float *y);   /* self test: the middle of the first problem's span on screen */
bool kit_editor_test_card_open(cui_ctx *ui);                           /* self test: the problem's hover card is open */
bool kit_editor_test_fix(void);            /* self test: "Fix the problems" */   /* self test: the find bar's searches run so far (U12) */
void kit_editor_test_filter(const char *q, bool only);
bool kit_editor_test_menu_open(cui_ctx *ui);
void kit_editor_test_ask(void);   /* self test: Ask the agent about the selection */   /* a command palette entry on the focused document */
bool kit_editor_has(int64_t root, const char *path);
const char *kit_editor_base(int64_t root, const char *path);   /* its text as on disk, while a document has it */
const char *kit_editor_live_text(int64_t root, const char *path, size_t *len, uint64_t *key);
void kit_editor_follow_disk(int64_t root, const char *path);   /* a preview only: the editor's document of it takes in a new version on disk */
void kit_editor_disk_bar(cui_ctx *ui, int64_t root, const char *path);   /* a preview only: its document's conflict with the disk, if any */
/* a document without the editor's view (doc.c): a program draws it its own way (a formatted view) and moves the caret in
 * it; its undo, clipboard, saving, backups and conflicts with the disk stay the editor's. All are the pane's (kit_editor_use) */
typedef struct { size_t len, caret, anchor; unsigned long version; bool editable; int carets; } kit_editor_doc_info;   /* version: another one after each edit */
int kit_editor_doc_open(cui_ctx *ui, int64_t root, const char *path);   /* each frame, for kit_editor_view: 1 it is the pane's, 0 on its way, -1 none */
bool kit_editor_doc(kit_editor_doc_info *out);             /* false: the pane has none */
const char *kit_editor_doc_path(int64_t *root);            /* the pane's document's, NULL none */
void kit_editor_doc_select(size_t anchor, size_t caret);   /* one caret; cut to the text, and to whole characters */
/* one step of undo: `del` bytes at `at` for s, then this selection; typing: a letter, joined with those before it. False: not editable */
bool kit_editor_doc_replace(size_t at, size_t del, const char *s, size_t n, size_t anchor, size_t caret, bool typing);
const struct yb_text *kit_editor_doc_text(void);           /* its text, to read at once: any edit, or another document, ends it. NULL none */
char *kit_editor_doc_copy(size_t at, size_t n);            /* a part of its text, the caller's to free */
void kit_editor_doc_keys(bool (*keys)(cui_ctx *ui, const cui_input_event *e));   /* it has the keyboard this frame: `keys` is asked first (true: used), the editor does the rest */
bool kit_editor_doc_pass(cui_ctx *ui, const cui_input_event *e);   /* a key or typed text done the editor's way, `keys` not asked */
void kit_editor_doc_menu(cui_ctx *ui, bool (*paste)(cui_ctx *ui));   /* cut, copy and paste, in the context menu open around it; `paste` (NULL none) is asked first (true: done) */
void kit_editor_use(int slot);
void kit_editor_frame_begin(void);
void kit_editor_forget_all(void);       /* batch 9: another environment current: every document closed (edits to backups) */
void kit_editor_flush_backups(void);   /* main.c, on quit */   /* main.c, each frame: the keyboard only for editors drawn again */       /* the editor the calls below are for: each pane that shows a file has one */
int kit_editor_slot(void);
void kit_editor_release(int slot);   /* its pane closed */
void kit_editor_move(int from, int to, int64_t root, const char *path);   /* a file's tab moved to another pane: its edits go along */
bool kit_editor_view_held(cui_ctx *ui);     /* the pane's document as it was, no input: false none */
int kit_editor_test_rename(void);                         /* editor/complete.c: F2, the uses selected */
void kit_editor_test_one_caret(void);
bool kit_editor_test_editable(void);                      /* the front editor is src/ren.py's, with its history */
const char *kit_editor_test_ghost(void);                  /* word completion's ghost this frame */
bool kit_editor_test_tab(cui_ctx *ui);                    /* Tab taking it */
int kit_editor_test_suggest(char *first, size_t cap);     /* editor/suggest.c: the completion list's rows shown (0 none), its first */
bool kit_editor_test_suggest_has(const char *label, const char *insert);   /* a row with that label (and insertion, NULL any) */
bool kit_editor_test_suggest_picked(char *label, size_t cap);   /* the row the arrows are on */
bool kit_editor_test_suggest_key(cui_ctx *ui, int key);   /* a key to it (up, down, Tab, Return, Esc): used */
bool kit_editor_test_key(cui_ctx *ui, int key, int mods);   /* editor.c: a key through the editor's handling */
bool kit_editor_test_char(cui_ctx *ui, const char *s);       /* typed text, a character at a time (pairs, as a person types) */
bool kit_editor_test_use(const char *name);               /* the editor whose path ends with name made the current one */
const char *kit_editor_test_blame(void);                 /* editor/blame.c: the caret line's blame summary last frame, "" none */
void kit_editor_caret_drawn(float *drawn, float *target);
void kit_editor_test_down(cui_ctx *ui);
const char *kit_editor_sticky(void);
void kit_editor_test_carets_below(cui_ctx *ui, int n);
void kit_editor_test_select_next(int times);
void kit_editor_test_type(cui_ctx *ui, const char *s);
void kit_editor_test_undo_one(void);
bool kit_editor_test_disk_bar(void);   /* the pane's document offers the disk's version (a conflict) */
void kit_editor_test_use_disk(void);   /* as the bar's "use the disk version" */
int kit_editor_carets(void);
bool kit_editor_test_bracket(long *a, long *b);
bool kit_editor_selection_is(const char *s);
bool kit_editor_has_text(const char *s);                          /* self test: a disk change came in as one undoable step */            /* self test: type at a line's end, then save */

#endif
