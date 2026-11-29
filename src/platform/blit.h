// A tiny blitter for small images (up to 16x16): writes them straight into the
// frame buffer with a few byte operations per row. On the device each
// drawBitmap or fillRect call costs about 50-100 us of overhead whatever its
// size; the overlay draws over a hundred small things per frame (balls,
// trails, particles, capsules, shots), so this saves most of a frame's budget.
// Measured with `make bench` (docs/designs/tegel.md, "As built").
#ifndef TEGEL_PLATFORM_BLIT_H
#define TEGEL_PLATFORM_BLIT_H

#include <stdbool.h>
#include <stdint.h>

#include "platform/pd.h"

// An image as rows of bits, bit 15 = the leftmost pixel. data: 1 = white;
// mask: 1 = drawn (0 = transparent).
typedef struct {
	uint8_t w, h;
	uint16_t data[16];
	uint16_t mask[16];
} Blit;

// Copy a bitmap (at most 16x16) into a Blit. False if it is too big or NULL.
bool blit_from_bitmap(LCDBitmap* bitmap, Blit* out);

// A solid white rectangle (at most 16x16).
Blit blit_rect(int w, int h);

// Start a frame's blitting (after the sprites are drawn) and end it (tells the
// system which rows changed).
void blit_begin(void);
void blit_end(void);

// Dirty areas: every small object marks the area it covers, so the sprite
// system repaints it next frame. On the device each dirty rect has a fixed
// cost, and a frame can have over a hundred, so they are merged into
// horizontal bands of DIRTY_BAND rows (at most 15 rects) before the sprites
// draw. dirty_add collects; dirty_flush hands the bands to the sprite system.
void dirty_add(LCDRect r);
void dirty_flush(void);

// In play the bands are repainted straight from the opaque, screen-sized
// brick layer instead (a byte copy per row: the layer and the screen share
// byte boundaries), before the sprites draw. Rows above `keep_above` (the
// score bar) are left alone; dirty_flushed_above still reports them. A band
// that touches `protect` (the paddle sprite) also marks it dirty, so the
// sprite system redraws the paddle over the repaint.
void dirty_flush_from_layer(LCDBitmap* layer, int keep_above, LCDRect protect);

// Draw at (x, y), clipped to the screen.
void blit_draw(const Blit* b, int x, int y);

// A font glyph (black ink on transparent) as a white Blit: the ink pixels.
bool blit_from_glyph(LCDBitmap* glyph, Blit* out);

// Copy the first `rows` rows of a screen-wide bitmap straight into the frame
// buffer (opaque), or clear them to black when bitmap is NULL.
void blit_rows_from_bitmap(LCDBitmap* bitmap, int rows);

// True if the last dirty_flush repainted any of the screen's first `rows` rows.
bool dirty_flushed_above(int rows);

// Copy rows of whole bytes into a bitmap's data: `rows` rows of `bytes` bytes
// from src (packed) to byte column bx, row y of bitmap. Used for the brick
// layer, whose cells are byte-aligned. No clipping: the caller keeps it inside.
void blit_bytes_to_bitmap(LCDBitmap* bitmap, int bx, int y, const uint8_t* src, int bytes, int rows);

// Read a bitmap's pixels as packed bytes (data AND mask: transparent = black).
// width must be a multiple of 8. False if it doesn't fit in cap bytes.
bool blit_bitmap_bytes(LCDBitmap* bitmap, uint8_t* out, int cap);

#endif
