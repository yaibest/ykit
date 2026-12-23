/* A message card (step 4.6 of ycode's batch 18): a message from another agent or thread drawn as a card in a
 * conversation. Who it is from (a chip: the agent's mark or a role's avatar, the name), facts after it on its row (a
 * kind, how it ended, the model, a time, tokens: each a small text in its tone; the row wraps when narrow, so what is
 * said first goes last), a second row of facts when any, the body as markdown folded at KIT_CARD_BODY_SHUT ("Show
 * all" opens it up to KIT_CARD_BODY_OPEN, the rest in its own scroll), a note under it, then the actions' row: the fold
 * link and the program's own links. The program keeps whether a body is open and what the words are. */
#ifndef KIT_MSGCARD_H
#define KIT_MSGCARD_H

#include <cui/cui.h>
#include "ykit/kit.h"
#include <stdbool.h>
#include <stddef.h>

#define KIT_CARD_BODY_SHUT 200.0f   /* a body's height folded (about 10 lines); a longer one has the fold link */
#define KIT_CARD_BODY_OPEN 560.0f   /* opened: at most this, the rest in its own scroll */

typedef struct { const char *text; int tone; bool mono; } kit_card_fact;   /* tone: KIT_TONE_*; text NULL: left out */

typedef struct {
    const char *who, *brand, *tip;      /* the chip: its name, the agent's mark (NULL none), its tooltip (NULL none) */
    const kit_avatar *avatar;           /* a role's avatar in the mark's place, NULL none */
    const kit_card_fact *head;          /* after the chip, on its row (each kept on one line) */
    int nhead;
    const kit_card_fact *facts;         /* a second row (none when nfacts is 0; each may wrap) */
    int nfacts;
    const char *body;                   /* markdown, body_len bytes (not NUL ended); 0 none */
    size_t body_len;
    bool open;                          /* the body opened */
    const char *note;                   /* under the body, dim; NULL none */
    const char *more, *less;            /* the fold link's words */
    const cui_markdown_opts *md;        /* the markdown's options, the program's (code blocks, code links; its size and color are
                                         * the card's); NULL: CUI's own */
    void (*actions)(cui_ctx *ui, void *u);   /* the program's links on the actions' row, after the fold link; NULL none */
    void *u;
} kit_msg_card;

typedef struct { bool toggle; const char *link; } kit_msg_card_result;   /* the fold link clicked; a link in the body (frame memory) */

/* the card, body_id the id of its body's scroll (unique among the cards built together) */
kit_msg_card_result kit_msg_card_build(cui_ctx *ui, const char *body_id, const kit_msg_card *c);

/* a body alone, folded or open (its height from the last frame's content, between the caps as it opens): true when it can
 * be folded (longer than folded, or open), the caller then shows the fold link; *link a link in it clicked */
bool kit_card_body(cui_ctx *ui, const char *id, const char *text, size_t n, bool open, const cui_markdown_opts *md,
                   const char **link);
float kit_card_body_guess(const char *text, size_t n, float width);   /* its height before it is measured */

#endif
