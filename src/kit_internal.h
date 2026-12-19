/* cui-kit's own: what its files share. Not for applications (they include cuikit/look.h and cuikit/kit.h). */
#ifndef CUIKIT_INTERNAL_H
#define CUIKIT_INTERNAL_H

#include <cui/cui.h>
#include "cuikit/look.h"
#include "cuikit/kit.h"
#include "cuikit/split.h"
#include "cuikit/stack.h"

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
#define yc_snprintf kit__snprintf

/* the host's, when it gave them (kit_set_host) */
bool kit__has_brand(const char *name);
bool kit__brand(cui_ctx *ui, const char *name, float x, float y, float size, cui_color c);
#define ui_icon_brand kit__brand
const char *kit__reset(void);
void kit__count(char *out, size_t cap, int kind, int n);   /* a section's count (the host's words, else the number) */   /* the host's word for Reset */
const char *kit__keys(int id);
#define ui_keys kit__keys
const char *kit__tip(const char *text, int keys);
#define ui_tip kit__tip

#endif
