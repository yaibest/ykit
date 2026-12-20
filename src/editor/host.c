/* What the program gave the editor (editor_host.h) */
#include "ykit/editor_internal.h"

kit_editor_host kit_ed_host;

void kit_editor_set_host(const kit_editor_host *h) { kit_ed_host = *h; }

const char *kit_ed_word(const char *name, int n, const kit_word_arg *args) {
    const char *s = kit_ed_host.word ? kit_ed_host.word(name, n, args) : NULL;
    return s ? s : name;
}
