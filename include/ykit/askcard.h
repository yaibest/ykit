/* A request card (step 4.6 of ycode's batch 18): what an agent waits on the person for, in the composer's place: a
 * permission to allow or a form of questions. The card (a floating popup's look, fading in over 180 ms), its body
 * scrolling past the share of the pane the program gives it (the head and the buttons stay seen), buttons that show the
 * key answering the same ("Esc", "↵"), and a question's option as a row (its number, the label and its description, a
 * tick). What it says and what the answers do are the program's. */
#ifndef KIT_ASKCARD_H
#define KIT_ASKCARD_H

#include <cui/cui.h>
#include "ykit/kit.h"
#include <stdbool.h>

/* the card's column (its id "ask-card"), since: how long it has shown, seconds (it fades in) */
void kit_ask_card_begin(cui_ctx *ui, double since);
void kit_ask_card_end(cui_ctx *ui);
#define kit_ask_card(ui, since) for (int kit__a = (kit_ask_card_begin((ui), (since)), 1); kit__a; kit__a = 0, kit_ask_card_end(ui))

/* its body (the scroll "ask-body"): as tall as its content, at most `most`; gap between its parts */
void kit_ask_body_begin(cui_ctx *ui, float most, float gap);
void kit_ask_body_end(cui_ctx *ui);
#define kit_ask_body(ui, most, gap) for (int kit__b = (kit_ask_body_begin((ui), (most), (gap)), 1); kit__b; kit__b = 0, kit_ask_body_end(ui))

/* a button with the key that answers the same after its label, lighter (keys NULL none); true when clicked */
bool kit_key_button(cui_ctx *ui, const char *id, const char *label, const char *keys, bool primary);

/* a question's option: number n (the key choosing it), its label and description (NULL none), chosen (a tick; in a box
 * when several may be chosen); true when clicked */
bool kit_choice_row(cui_ctx *ui, int n, bool chosen, bool multi, const char *label, const char *desc);

#endif
