/* Bytes in hex (kit.h: kit_hex). */
#include "ykit/kit.h"
#include "kit_internal.h"

size_t kit_hex(cui_ctx *ui, const char *id, const unsigned char *bytes, size_t n, cui_hex_selection *sel) {
    if (!bytes || !n) return 0;
    return cui_hex_view(ui, id, bytes, n, sel, .height = -1, .size = KIT_FONT_SMALL).selection.length;
}
