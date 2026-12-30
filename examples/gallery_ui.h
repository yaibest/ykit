/* YKit's gallery (docs: ycode's docs/design/libs/ykit-gallery.md): one set of pages for three programs, the
 * interactive gallery (gallery.c), the headless pictures (tests/shots.c) and the random input (tests/fuzz_gallery.c,
 * later). Its words are its own catalog (examples/locales, kit_tr_gallery), the way a program has them. */
#ifndef YKIT_GALLERY_UI_H
#define YKIT_GALLERY_UI_H

#include <ykit/kit.h>
#include <cui/cui.h>
#include <ykit/i18n.h>
#include <stdbool.h>
#include "gallery_tr_ids.h"

enum { GP_LANGUAGE, GP_LOOK, GP_ROWS, GP_FIELDS, GP_BUTTONS, GP_CONTROLS, GP_SETTINGS, GP_MENUS, GP_OVERLAYS, GP_FEEDBACK,
       GP_CHARTS, GP_DATA, GP_LAYOUT, GP_WORKBENCH, GP_AGENT, GP_STRESS, GP_TERMINAL, GP_EDITOR, GP_COUNT };

/* what is open on a page when it is pictured (tests/shots.c sets it before the frames; the page opens it once) */
enum { GO_NONE, GO_MENU, GO_LONG_MENU, GO_SELECT_FIELD, GO_DIALOG, GO_LONG_DIALOG, GO_MODAL, GO_POPOVER, GO_CONFIRM, GO_TIME, GO_DATE, GO_RANGE, GO_MENTIONS,
       GO_COMMANDS, GO_CHIP_MENU, GO_BIG_SELECT, GO_FORM_DIALOG, GO_PICK_DIALOG };

typedef struct gallery {
    int page;
    bool dark;
    bool own_host;               /* the gallery's kit_host words (its catalog's g-host-*), else YKit's own */
    int lang;                    /* kit_tr_gallery.langs[lang] */
    int open;                    /* GO_*: opened on the page's first frames */
    int opened_page;             /* (the page `open` was done for; -1 not yet) */
    int shown_page;              /* (the page `since` is for) */
    double since;                /* when the page was shown (skeletons) */
    /* the parts' values */
    bool fold[2];
    float fold_in;       /* the inner group's height, the frame before */
    char field[64], input[64], framed[64], key[64], area[512], search[64];
    bool field_focus, case_on, word_on;
    bool sw[2], check[3];
    int stepper, seg, seg_narrow, select, select_field, menu_color;
    bool wrap;
    bool dialog, long_dialog, modal, form_dialog, pick_dialog;
    char form_name[64], form_text[512], pick_query[64];
    bool form_sw[2], picked[40];
    cui_date_range range;
    int minutes;                 /* the Controls page's time, 0: 00:00 */
    cui_date date;
    unsigned days;
    int nav;
    float meter;
    /* step 4's pages (gallery_pages2.c) */
    cui_texture picture;         /* a made-up picture (gallery_setup), 0 none */
    cui_texture picture_was;     /* ... as it was before a change */
    kit_compare cmp, cmp_new;    /* the Data page's comparisons */
    int commit;                  /* its commit picked */
    char fb_path[256];
    bool split_open, sec_open[1], sec_closed, card_open;
    float split_w, sec_h, grip_h;
    int choice, chip, big_select;
    char draft[256];
    cui_rect composer_at;        /* where the composer was laid out (its lists float above it next frame) */
    int confirmed;               /* the Overlays page's questions answered with their action */
    int stress_built;            /* rows of the 500 built last frame (only those in view) */
    int toast;                   /* the Overlays page's toast with a button (its handle), 0 none */
    cui_image_view iv;           /* the Data page's picture, zoomed and moved */
    bool split_max, sec_hidden, body_open;
    /* step 5's (gallery_pages3.c) */
    struct kit_term *term;       /* the Terminal page's (made on its first frame, freed by gallery_teardown) */
    bool term_fed;
    int term_frames;
} gallery;

void gallery_init(gallery *g);
kit_pair_list *gallery_pairs(void);   /* the Controls page's names and values */
/* once with the context, before the first frame: the look, a CJK font for the Chinese and Japanese text (the system's,
 * when there is one), the gallery's pack for YKit (Japanese), then the language, theme and host g asks for */
void gallery_setup(cui_ctx *ui, gallery *g);
void gallery_apply(cui_ctx *ui, const gallery *g);   /* the language, theme and host of g (after changing them) */
void gallery_frame(cui_ctx *ui, gallery *g);
const char *gallery_page_slug(int page);         /* "language", "look": the pictures' names */
int gallery_lang_find(const char *tag);          /* kit_tr_gallery's index of a tag; -1 none */

/* the pages (gallery_pages.c) */
void gallery_page(cui_ctx *ui, gallery *g);
void gallery_page2(cui_ctx *ui, gallery *g);   /* (gallery_pages2.c: Data, Layout, Workbench, Agent, Stress) */
void gallery_page3(cui_ctx *ui, gallery *g);   /* (gallery_pages3.c: Terminal, Editor, when YKit has them) */
void gallery_teardown(gallery *g);             /* before its context goes: what the pages made for it */
void gallery_editor_install(void);             /* (with the editor: its host, once) */

/* the gallery's words (G(id) static text, GF(...) with variables in a rotating buffer) */
#define G(id) kit_tr(&kit_tr_gallery, GT_##id)
#define GF(id, ...) kit_tr_rot(&kit_tr_gallery, GT_##id, (int)(sizeof((kit_targ[]){ __VA_ARGS__ }) / sizeof(kit_targ)), (const kit_targ[]){ __VA_ARGS__ })

#endif
