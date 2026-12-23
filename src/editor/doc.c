/* A document without the editor's view: a program draws it its own way and moves the caret in it (ykit/editor.h). */
#include "ykit/editor_internal.h"

int kit_editor_doc_open(cui_ctx *ui, int64_t root, const char *path) {
    D.ui = ui;
    int got = kit_ed_host.doc_sync ? kit_ed_host.doc_sync(root, path) : -1;
    if (got > 0) backup_tick(cui_time(ui));
    return got;
}

bool kit_editor_doc(kit_editor_doc_info *out) {
    if (!D.text) return false;
    *out = (kit_editor_doc_info){ yb_text_len(D.text), D.caret, D.anchor, yb_history_version(D.hist), !D.read_only && !D.locked && !D.map, 1 + D.nex };
    return true;
}

const char *kit_editor_doc_path(int64_t *root) {
    if (!D.text) return NULL;
    if (root) *root = D.root;
    return D.path;
}

static size_t doc_offset(size_t at) {   /* in the text, not inside a character */
    size_t len = yb_text_len(D.text);
    if (at > len) at = len;
    for (int k = 0; k < 3 && at && (yb_text_byte(D.text, at) & 0xC0) == 0x80 && at < len; k++) at--;
    return at;
}

void kit_editor_doc_select(size_t anchor, size_t caret) {
    if (!D.text) return;
    D.nex = 0;
    D.anchor = doc_offset(anchor);
    D.caret = doc_offset(caret);
    D.want_x = -1;
    D.reveal = true;
    D.blink_t = D.ui ? cui_time(D.ui) : 0;
}

bool kit_editor_doc_replace(size_t at, size_t del, const char *s, size_t n, size_t anchor, size_t caret, bool typing) {
    if (!D.text || D.read_only || D.locked || D.map) return false;
    size_t len = yb_text_len(D.text);
    if (at > len || del > len - at) return false;
    D.nex = 0;
    if (D.nfold) {
        size_t l0 = yb_text_line_of(D.text, at), l1 = yb_text_line_of(D.text, at + del);
        long added = 0;
        for (size_t k = 0; k < n; k++) added += s[k] == '\n';
        folds_edited(l0, l1, added - (long)(l1 - l0));
    }
    yb_history_begin(D.hist, D.anchor, D.caret);
    yb_history_replace(D.hist, D.text, at, del, s, n);
    D.anchor = doc_offset(anchor);
    D.caret = doc_offset(caret);
    yb_history_commit(D.hist, D.anchor, D.caret, typing ? YB_EDIT_TYPING : YB_EDIT_OTHER, 0, D.ui ? cui_time(D.ui) : 0);
    yb_highlighter_invalidate_from(D.hl, yb_text_line_of(D.text, at));
    D.want_x = -1;
    D.reveal = true;
    D.blink_t = D.ui ? cui_time(D.ui) : 0;
    return true;
}

const yb_text *kit_editor_doc_text(void) { return D.text; }

char *kit_editor_doc_copy(size_t at, size_t n) {
    if (!D.text) return NULL;
    size_t len = yb_text_len(D.text);
    if (at > len) at = len;
    return yb_text_dup(D.text, at, n < len - at ? n : len - at);
}

void kit_editor_doc_keys(bool (*keys)(cui_ctx *ui, const cui_input_event *e)) {
    if (!D.text) return;
    D.focused = true;
    D.keys = keys;
}

void kit_editor_doc_menu(cui_ctx *ui, bool (*own_paste)(cui_ctx *ui)) {
    if (!D.text) return;
    bool editable = !D.read_only && !D.locked, sel = D.caret != D.anchor;
    if (kit_menu_item(ui, EW("cmd-cut"), .keys = EK(KIT_ED_CUT), .disabled = !editable || !sel)) ed_copy_selection(true);
    if (kit_menu_item(ui, EW("cmd-copy"), .keys = EK(KIT_ED_COPY), .disabled = !sel)) ed_copy_selection(false);
    if (kit_menu_item(ui, EW("cmd-paste"), .keys = EK(KIT_ED_PASTE), .disabled = !editable) && !(own_paste && own_paste(ui))) paste(ui);
}

bool kit_editor_doc_pass(cui_ctx *ui, const cui_input_event *e) {
    if (!D.text) return false;
    bool (*keys)(cui_ctx *, const cui_input_event *) = D.keys;
    bool focused = D.focused;
    D.keys = NULL;
    D.focused = true;
    bool used = ed_input(ui, e);
    ed_suggest_cancel();   /* its list is drawn by the editor's view */
    D.keys = keys;
    D.focused = focused;
    return used;
}
