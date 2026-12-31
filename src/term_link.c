/* Where a web address is in a terminal's text (ykit/term.h: kit_term_url_at). The text is a program's output: any bytes. */
#include "ykit/term.h"

static bool begins(const char *s, int n, const char *with) {   /* ASCII, either case */
    int i = 0;
    for (; with[i]; i++) if (i >= n || (s[i] | 32) != (with[i] | 32)) return false;
    return true;
}
static bool word(char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }

/* what an address is made of (RFC 3986's, and no more): a space, a quote, <, >, | or a character that is not ASCII ends it
 * ("http://localhost:3000，打开它") */
static bool part(char c) {
    static const char OTHER[] = "-._~:/?#[]@!$&'()*+,;=%";
    if (word(c)) return true;
    for (int i = 0; OTHER[i]; i++) if (OTHER[i] == c) return true;
    return false;
}

static int count(const char *s, int from, int to, char c) { int n = 0; for (int i = from; i < to; i++) n += s[i] == c; return n; }

bool kit_term_url_at(const char *s, int n, int at, int *from, int *to) {
    if (at < 0 || at >= n || !part(s[at])) return false;
    int a = at, b = at + 1;
    while (a > 0 && part(s[a - 1])) a--;
    while (b < n && part(s[b])) b++;
    /* the last scheme that begins at or before at ("url=http://a/?u=https://b" under b is the second's, as it is read) */
    int start = -1;
    for (int i = a; i <= at; i++) {
        if (i > a && word(s[i - 1])) continue;
        if (begins(s + i, b - i, "http://") || begins(s + i, b - i, "https://")) { if (start < 0 || s[i - 1] != '=') start = i; }
    }
    if (start < 0) return false;
    int host = start + (begins(s + start, b - start, "https://") ? 8 : 7);
    /* what the sentence around it ends with is not its: a stop, a comma, a bracket it did not open, Markdown's stars */
    for (bool more = true; more && b > host;) {
        char c = s[b - 1];
        more = c == '.' || c == ',' || c == ';' || c == ':' || c == '!' || c == '?' || c == '\'' || c == '*' ||
               (c == ')' && count(s, start, b, ')') > count(s, start, b, '(')) || (c == ']' && count(s, start, b, ']') > count(s, start, b, '['));
        if (more) b--;
    }
    if (b <= host || at >= b || !(word(s[host]) || s[host] == '[')) return false;
    *from = start;
    *to = b;
    return true;
}
