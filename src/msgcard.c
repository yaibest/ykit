/* A message card (msgcard.h): taken out of ycode's conversation (src/ui/views/msgcard.c, J60's cards), drawn the same. */
#include "kit_internal.h"
#include "ykit/msgcard.h"
#include <string.h>

float kit_card_body_guess(const char *text, size_t n, float width) {
    float per_line = (width > 40 ? width : 600) / 7.4f, lines = 1 + (float)n / per_line;
    for (size_t i = 0; i < n; i++) lines += text[i] == '\n';
    return lines * 22;
}

bool kit_card_body(cui_ctx *ui, const char *id, const char *text, size_t n, bool open, cui_code_block_fn code_block,
                   void *code_user, const char **link) {
    if (link) *link = NULL;
    if (!n) return false;
    char *body = cui_frame_alloc(ui, n + 1);
    if (!body) return false;
    memcpy(body, text, n);
    body[n] = 0;
    char fid[48];
    kit__snprintf(fid, sizeof fid, "%s-fold", id);
    float p = kit_fold_progress(ui, fid, open);
    cui_scroll_info si = cui_scroll_get(ui, id);
    float cap = KIT_CARD_BODY_SHUT + (KIT_CARD_BODY_OPEN - KIT_CARD_BODY_SHUT) * p;
    float content = si.content_h > 0 ? si.content_h : kit_card_body_guess(text, n, cui_get_rect(ui, cui_make_id(ui, id)).w);   /* (first
                                     * frame: from the text, not the cap: eight short bodies at the cap made the message
                                     * 1400 px too tall for a frame, and a conversation held at its end showed nothing) */
    float h = content < cap ? content : cap;
    cui_scroll(ui, .id = id, .width = CUI_FILL, .height = CUI_PX(h)) {
        cui_push_id(ui, id);   /* (the selection's and the markdown's ids under the body's: two bodies in one frame) */
        cui_selectable(ui, "sel") {
            cui_markdown_result r = cui_markdown(ui, "md", body, .size = KIT_FONT, .color = kit_c(kit_pal()->text), .code_block = code_block,
                                                 .code_block_user = code_user);
            if (r.link && link) *link = r.link;
        }
        cui_pop_id(ui);
    }
    return si.content_h > KIT_CARD_BODY_SHUT + 1 || open;
}

static void facts_of(cui_ctx *ui, const kit_card_fact *f, int n, bool nowrap) {
    for (int i = 0; i < n; i++)
        if (f[i].text) kit_text(ui, f[i].text, .small = true, .tone = f[i].tone, .nowrap = nowrap, .mono = f[i].mono);
}

kit_msg_card_result kit_msg_card_build(cui_ctx *ui, const char *body_id, const kit_msg_card *c) {
    kit_msg_card_result res = { false, NULL };
    const kit_palette *pal = kit_pal();
    cui_box(ui, .width = CUI_FILL, .bg = kit_c(pal->group_bg), .radius = 8, .pad = 12, .gap = 8) {
        /* what is said first goes last when the row is narrow: the facts wrap under, nothing is pushed out */
        cui_row(ui, .width = CUI_FILL, .gap = 8, .align = CUI_ALIGN_CENTER, .wrap = true) {
            kit_chip(ui, "who", .label = c->who, .brand = c->brand, .avatar = c->avatar, .inert = true, .tip = c->tip);
            facts_of(ui, c->head, c->nhead, true);
        }
        if (c->nfacts)
            cui_row(ui, .width = CUI_FILL, .gap = 8, .wrap = true) { facts_of(ui, c->facts, c->nfacts, false); }
        bool folds = kit_card_body(ui, body_id, c->body, c->body_len, c->open, c->code_block, c->code_user, &res.link);
        if (c->note) kit_text(ui, c->note, .small = true, .tone = KIT_TONE_DIM);
        cui_row(ui, .width = CUI_FILL, .gap = 12, .wrap = true) {   /* its actions on one row */
            if (folds && kit_link(ui, "fold", c->open ? c->less : c->more)) res.toggle = true;
            if (c->actions) c->actions(ui, c->u);
        }
    }
    return res;
}
