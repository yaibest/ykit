/* The commits of a repository with the lines of its branches (kit.h: kit_commit_graph). */
#include "ykit/kit.h"
#include "kit_internal.h"
#include <string.h>

#define ROW 30.0f          /* CUI's row */
#define NAME_CHARS 24      /* a branch's or tag's name shown: longer ones end with "…" */

int kit_commit_graph(cui_ctx *ui, const char *id, const kit_commit *commits, int n, int *picked, float max_h) {
    if (!commits || n <= 0) return -1;
    float h = (float)n * ROW + 2;   /* (its border) */
    if (max_h > 0 && h > max_h) h = max_h;
    const cui_commit_graph_result r = cui_commit_graph(ui, id, commits, n, .height = h, .selected = picked);
    return r.clicked >= 0 ? r.clicked : r.activated;
}

void kit_commit_refs(char *out, size_t cap, const char *refs, int most) {
    size_t at = 0;
    int k = 0, left = 0;
    if (!cap) return;
    out[0] = 0;
    for (const char *s = refs ? refs : ""; *s;) {
        while (*s == ' ' || *s == ',') s++;
        const char *e = s;
        while (*e && *e != ',') e++;
        size_t len = (size_t)(e - s);
        while (len && s[len - 1] == ' ') len--;
        if (len && k < most) {
            size_t cut = 0;   /* bytes of its first NAME_CHARS characters */
            int chars = 0;
            while (cut < len) {
                size_t next = cut + 1;
                while (next < len && next - cut < 4 && ((unsigned char)s[next] & 0xC0) == 0x80) next++;
                if (chars == NAME_CHARS) break;
                chars++;
                cut = next;
            }
            char one[NAME_CHARS * 4 + 8];
            const int w = kit__snprintf(one, sizeof one, "%s%.*s%s", at ? ", " : "", (int)cut, s, cut < len ? "\xe2\x80\xa6" : "");
            if (w > 0 && at + (size_t)w < cap) { memcpy(out + at, one, (size_t)w + 1); at += (size_t)w; k++; }
            else left++;
        } else if (len) left++;
        s = e;
    }
    if (left && at + 16 < cap) kit__snprintf(out + at, cap - at, "%s+%d", at ? ", " : "", left);
}
