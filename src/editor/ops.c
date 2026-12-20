/* The editor's small operations every program's editor has: paste, copy a reference to the lines, bookmarks, whether
 * the document differs from its file; and the documents put away (parked: their list, which the program's lifecycle,
 * ycode's park.c, fills and empties). */
#include "ykit/editor_internal.h"

ed_doc parked[MAX_PARKED];
int nparked;
int park_max = MAX_PARKED;   /* self test: fewer (kit_editor_test_park_max), to fill it with a few files */
int parked_dropped;          /* self test: how many went (kit_editor_test_park_max) */

void paste(cui_ctx *ui) {
    if (D.read_only) return;
    const char *clip = cui_get_clipboard_text(ui);
    if (clip && *clip) { ed_action act = { 0, false, false, false, clip, strlen(clip) }; apply_all(ui, &act, YB_EDIT_OTHER); }
}

/* "path:line", or "path:first-last" over a selection's lines (Winc's copy reference) */
void copy_reference(void) {
    if (!D.text || !D.path) return;
    size_t a = sel_from(), b = sel_to();
    size_t l0 = yb_text_line_of(D.text, a) + 1, l1 = yb_text_line_of(D.text, b > a ? b - 1 : b) + 1;
    char ref[1100];
    if (l0 == l1) yb_snprintf(ref, sizeof ref, "%s:%zu", D.path, l0);
    else yb_snprintf(ref, sizeof ref, "%s:%zu-%zu", D.path, l0, l1);
    cui_set_clipboard_text(D.ui, ref);
}

bool line_bookmarked(void) { return D.text && D.bm && yb_bookmarks_has(D.bm, yb_text_line_of(D.text, D.caret)); }
void toggle_bookmark(void) { if (D.text && D.bm) yb_bookmarks_toggle(D.bm, yb_text_line_of(D.text, D.caret)); }

/* edited since the last save: an edit undone back to the file's text is not one */
bool dirty(void) {
    if (!D.hist) return false;
    unsigned long v = yb_history_version(D.hist);
    if (v == D.saved) return false;
    if (v != D.same_for) {
        D.same_for = v;
        D.same = false;
        size_t n = yb_text_len(D.text);
        if (D.base && n == strlen(D.base)) {
            char *now = yb_text_dup(D.text, 0, n);
            D.same = now && !memcmp(now, D.base, n);
            free(now);
        }
    }
    return !D.same;
}
