/* ykit's own: what its files share. Not for applications (they include ykit/look.h and ykit/kit.h). */
#ifndef YKIT_INTERNAL_H
#define YKIT_INTERNAL_H

#include <cui/cui.h>
#include "ykit/look.h"
#include "ykit/kit.h"
#include "ykit/split.h"
#include "ykit/stack.h"

#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* snprintf that never ends in half a UTF-8 character (the kit's text is cut to fit) */
int kit__snprintf(char *out, size_t cap, const char *fmt, ...)
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((format(printf, 3, 4)))
#endif
    ;

/* the host's, when it gave them (kit_set_host) */
bool kit__has_brand(const char *name);
bool kit__brand(cui_ctx *ui, const char *name, float x, float y, float size, cui_color c);
#define ui_icon_brand kit__brand
bool kit__test_pressed(const char *id, const char *label);   /* (kit_test_press) */
const char *kit__reset(void);   /* (the host's word for Reset, else YKit's) */
void kit__count(char *out, size_t cap, int kind, int n);   /* a section's count (the host's words, else YKit's) */
void kit__elapsed(char *out, size_t cap, long m, long s);  /* "3m 10s" (the host's words, else YKit's) */
const char *kit__keys(int id);
void kit__icons_new_context(cui_ctx *ui);   /* icons.c: masks left at this address are another (freed) context's */
#define ui_keys kit__keys
bool kit__over_shown(cui_ctx *ui, bool open);   /* a menu, a popover or a dialog is built (open: what its begin said, given back) */
bool kit__over(cui_ctx *ui);   /* one was open this frame or the last: what is pressed is its, or closes it */
const char *kit__tip(const char *text, int keys);
/* the buttons built now answer a dialog or a confirm (dialog.c): higher, the cancel filled with a line round it, the
 * one that deletes filled with the error's color */
bool kit__answers(void);
void kit__answers_begin(void);
void kit__answers_end(void);
/* a boxed field's frame (controls.c), in a paint callback; one with parts of the caller's in a row inside it */
void kit__field_frame(cui_ctx *ui, cui_rect r, bool hovered, bool focused);
void kit__field_box_begin(cui_ctx *ui, const char *id, bool focused, float pad_left, float pad_right, float gap);
void kit__field_box_end(cui_ctx *ui);
bool kit__switch_end(cui_ctx *ui, const char *id, bool on);   /* a switch that ends where its row does */
#define ui_tip kit__tip

#endif
