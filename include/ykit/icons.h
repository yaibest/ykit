/* Line icons drawn in code, and the stroke rasterizer under them.
 *
 * Translated from Winc (https://github.com/DEEIX-AI/Winc), crates/winc-render/src/draw/canvas.rs
 * (Stroke, StrokeRaster: coverage from each pixel center's distance to the
 * nearest shape, `clamp(half + 0.5 - d) * 255`), crates/winc-render/src/cache.rs
 * (masks kept per shape set) and crates/winc-app/src/icons.rs (the icons),
 * Apache-2.0. The coverage is computed the same way, so the icons match
 * Winc's pixels. */
#ifndef KIT_ICONS_H
#define KIT_ICONS_H

#include <stdbool.h>
#include <stdint.h>

typedef enum { KIT_STROKE_LINE, KIT_STROKE_CIRCLE, KIT_STROKE_ARC } kit_stroke_kind;

/* Line: x0 y0 x1 y1 (round ends). Circle: cx cy r. Arc: cx cy r from to
 * (radians, from < to, 0 points right, y grows down; round ends). Logical points. */
typedef struct { kit_stroke_kind kind; float v[5]; } kit_stroke;

typedef struct { int x0, y0, x1, y1; } kit_irect;   /* physical pixels, right and bottom exclusive */

/* The pixels a stroke set may cover at `width` (logical) and `scale`. False when n is 0. */
bool kit_stroke_area(const kit_stroke *s, int n, float width, float scale, kit_irect *out);
/* Coverage 0..255 of every pixel of `area`, row by row (w * h bytes). */
void kit_stroke_mask(const kit_stroke *s, int n, float width, float scale, kit_irect area, uint8_t *out);

/* Winc's stroke widths */
#define KIT_STROKE_W 1.25f        /* every line icon: no gaps in round ends at 1x and 2x */
#define KIT_CHEVRON_W 1.2f        /* arrows have two strokes and look heavier */

#endif
