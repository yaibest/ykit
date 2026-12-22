/* YKit's gallery: the Terminal and Editor pages (step 5 of docs/design/libs/ykit-gallery.md), built when YKit has the
 * terminal and the editor (ykit_term, ykit_editor: ybase and its libraries, cmake/deps.cmake; GALLERY_TERM,
 * GALLERY_EDITOR). The terminal is fed fixed bytes (colors, styles, wide characters, a prompt); its keys go nowhere.
 * The editor opens two made-up files (C and Markdown) through the gallery's kit_editor_host: its words are the
 * program's by name (YKit does not carry the editor's words yet), so the gallery gives none and they show as names. */
#include "gallery_ui.h"

#include <ykit/look.h>
#include <ykit/kit.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef GALLERY_TERM
#include <ykit/term.h>
#endif
#ifdef GALLERY_EDITOR
#include <ykit/editor.h>
#include <ykit/editor_host.h>
#include <ykit/editor_internal.h>
#include "base/util.h"
#endif

/* ---- Terminal ---- */

#ifdef GALLERY_TERM
static const char term_bytes[] =
    "\x1b[1m~/Projects/ykit\x1b[0m \x1b[2m(main)\x1b[0m $ ctest --test-dir build\r\n"
    "    Start 1: ykit_i18n\r\n"
    "1/7 Test #1: ykit_i18n ........................   \x1b[32mPassed\x1b[0m    0.03 sec\r\n"
    "2/7 Test #2: ykit_gen_i18n ....................   \x1b[32mPassed\x1b[0m    0.41 sec\r\n"
    "3/7 Test #3: ykit_contexts ....................   \x1b[31;1mFailed\x1b[0m    0.02 sec\r\n"
    "\r\n"
    "\x1b[1mstyles\x1b[0m  \x1b[3mitalic\x1b[0m  \x1b[4munderline\x1b[0m  \x1b[7mreverse\x1b[0m  \x1b[9mstruck\x1b[0m\r\n"
    "\x1b[1mwide\x1b[0m    \xe4\xb8\xad\xe6\x96\x87\xe5\xae\xbd\xe5\xad\x97\xe7\xac\xa6  \xe6\x97\xa5\xe6\x9c\xac\xe8\xaa\x9e  "
    "\xf0\x9f\x98\x80 \xe2\x9c\x93 \xe2\x94\x8c\xe2\x94\x80\xe2\x94\x90\r\n"
    "\x1b[1m16\x1b[0m      \x1b[30;40m  \x1b[31;41m  \x1b[32;42m  \x1b[33;43m  \x1b[34;44m  \x1b[35;45m  \x1b[36;46m  \x1b[37;47m  \x1b[0m"
    "\x1b[90;100m  \x1b[91;101m  \x1b[92;102m  \x1b[93;103m  \x1b[94;104m  \x1b[95;105m  \x1b[96;106m  \x1b[97;107m  \x1b[0m\r\n"
    "\x1b[1m256\x1b[0m     ";

static void term_write(void *u, const char *data, size_t len) { (void)u; (void)data; (void)len; }   /* (keys go nowhere) */
static bool term_size(void *u, int what, int cols, int rows) { (void)u; (void)what; (void)cols; (void)rows; return false; }

static void page_terminal(cui_ctx *ui, gallery *g) {
    if (!g->term) g->term = kit_term_new(&(kit_term_host){ .write = term_write, .size = term_size });
    kit_term *t = g->term;
    if (!g->term_fed) {   /* (the second frame: opened by the first view) */
        if (g->term_frames++ >= 1) {
            kit_term_feed(t, term_bytes, sizeof term_bytes - 1);
            char ramp[1400];
            size_t n = 0;
            for (int c = 16; c < 232 && n + 24 < sizeof ramp; c += 6) n += (size_t)snprintf(ramp + n, sizeof ramp - n, "\x1b[48;5;%dm ", c);
            n += (size_t)snprintf(ramp + n, sizeof ramp - n, "\x1b[0m\r\n\x1b[1m~/Projects/ykit\x1b[0m $ ");
            kit_term_feed(t, ramp, n);
            g->term_fed = true;
        }
    }
    cui_column(ui, .width = CUI_FILL, .gap = 8) {
        kit_text(ui, G(term_title), .tone = KIT_TONE_DIM, .small = true);
        cui_box(ui, .width = CUI_FILL, .radius = 8, .clip = true, .border = 1) {
            kit_term_view(ui, t, 300, &(kit_term_look){ .face = CUI_FONT_MONO, .size = 13, .copy = G(tip_copy), .paste = G(term_paste),
                                                       .select_all = G(term_select_all) });
        }
    }
}
#endif

/* ---- Editor ---- */

#ifdef GALLERY_EDITOR
static const char demo_c[] =
    "/* A made-up file in the gallery's editor: highlighted, folded, with its blocks' guides. */\n"
    "#include <stdio.h>\n"
    "#include <string.h>\n"
    "\n"
    "#define ROWS 300   /* a tree's rows */\n"
    "\n"
    "typedef struct { const char *name; int depth; bool open; } row;\n"
    "\n"
    "static int visible(const row *rows, int n, int first, int last) {\n"
    "    int shown = 0;\n"
    "    for (int i = first; i <= last && i < n; i++) {\n"
    "        if (rows[i].depth > 0 && !rows[i - 1].open) continue;   // folded away\n"
    "        shown++;\n"
    "    }\n"
    "    return shown;\n"
    "}\n"
    "\n"
    "int main(void) {\n"
    "    row rows[ROWS];\n"
    "    memset(rows, 0, sizeof rows);\n"
    "    printf(\"%d rows in view\\n\", visible(rows, ROWS, 0, 24));\n"
    "    return 0;\n"
    "}\n";

static const char demo_md[] =
    "# The gallery\n"
    "\n"
    "Every part of **YKit** on a page, in each *language* the gallery has.\n"
    "\n"
    "## Pictures\n"
    "\n"
    "- `tests/shots.c` takes them headless\n"
    "- `tools/shot-diff.sh` compares two runs byte for byte\n"
    "\n"
    "```c\n"
    "kit_tr_set_locale(\"zh-CN\");\n"
    "```\n"
    "\n"
    "> Languages are the program's; YKit carries only its own parts' words.\n";

static float code_size = 13, code_line = 20;

static int ed_pref(int which) { return which == KIT_EDP_SUGGEST || which == KIT_EDP_WORD_COMPLETE ? 0 : 1; }
static float ed_line_top(cui_ctx *ui, cui_font font, float size, float y, float lh) { return kit_text_top(ui, font, size, y, lh); }
static const yb_syn_set *ed_syn_set(void) { return yb_syn_builtin(); }
static const yb_language *ed_syn_detect(const char *path) { return yb_syn_set_detect(yb_syn_builtin(), path, NULL); }
static void ed_syn_drop(const yb_syn_set *s) { (void)s; }

/* the pane's document of that file: the made-up text opened once, then kept (it is never written anywhere) */
static int ed_doc_sync(int64_t root, const char *path) {
    if (!path) return -1;
    if (D.text && D.path && !strcmp(D.path, path)) return 1;
    const char *src = strstr(path, ".md") ? demo_md : demo_c;
    size_t n = strlen(src);
    D.owned = yb_strndup(src, n);
    D.text = yb_text_new(D.owned, n, true);
    D.base = yb_strndup(src, n);
    D.root = root;
    D.path = yb_strdup(path);
    D.hist = yb_history_new();
    const char *nl = strchr(src, '\n');
    char first[256];
    snprintf(first, sizeof first, "%.*s", nl ? (int)(nl - src) : (int)n, src);
    D.lang = yb_syn_set_detect(yb_syn_builtin(), path, first);
    D.hl = yb_highlighter_new(D.lang);
    return 1;
}

void gallery_editor_install(void) {
    static bool done;
    if (done) return;
    done = true;
    kit_editor_set_host(&(kit_editor_host){ .pref = ed_pref, .size = &code_size, .line = &code_line, .line_top = ed_line_top,
                                            .syn_set = ed_syn_set, .syn_detect = ed_syn_detect, .syn_hold = ed_syn_set,
                                            .syn_drop = ed_syn_drop, .steady = true, .doc_sync = ed_doc_sync });
}

static void page_editor(cui_ctx *ui, gallery *g) {
    (void)g;
    cui_column(ui, .width = CUI_FILL, .gap = 8) {
        kit_text(ui, G(editor_title), .tone = KIT_TONE_DIM, .small = true);
        cui_row(ui, .width = CUI_FILL, .gap = 12, .wrap = true) {
            static const char *const files[2] = { "demo/rows.c", "demo/README.md" };
            for (int i = 0; i < 2; i++) {
                cui_push_id_int(ui, i);
                cui_box(ui, .width = CUI_FILL, .min_width = 320, .height = CUI_PX(380), .radius = 8, .clip = true, .border = 1,
                        .bg = kit_c(kit_pal()->editor_bg)) {
                    kit_editor_use(i);
                    kit_editor_view(ui, 1, files[i], i == 1);
                }
                cui_pop_id(ui);
            }
        }
    }
}
#endif

/* the page when YKit was built without it: says so */
static void absent(cui_ctx *ui, const char *what) {
    cui_box(ui, .width = CUI_FILL, .pad = 24) { kit_empty(ui, what, CUI_ICON_PACKAGE, G(absent_desc), NULL); }
}

void gallery_page3(cui_ctx *ui, gallery *g) {
    if (g->page == GP_TERMINAL) {
#ifdef GALLERY_TERM
        page_terminal(ui, g);
#else
        absent(ui, G(term_title));
#endif
    } else if (g->page == GP_EDITOR) {
#ifdef GALLERY_EDITOR
        page_editor(ui, g);
#else
        absent(ui, G(editor_title));
#endif
    }
}

void gallery_teardown(gallery *g) {   /* (a context going: what was made for it) */
#ifdef GALLERY_TERM
    if (g->term) { kit_term_free(g->term); g->term = NULL; }
    g->term_fed = false;
    g->term_frames = 0;
#else
    (void)g;
#endif
}
