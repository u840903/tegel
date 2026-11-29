#include "platform/blit.h"

#define VISIBLE_BYTES (LCD_COLUMNS / 8)

static uint8_t* frame;
static int row_min, row_max;

#define DIRTY_BAND 16
#define DIRTY_BANDS (LCD_ROWS / DIRTY_BAND)
static int band_left[DIRTY_BANDS], band_right[DIRTY_BANDS], band_top[DIRTY_BANDS], band_bottom[DIRTY_BANDS];
static bool band_used[DIRTY_BANDS];
static int flushed_top = LCD_ROWS;   // the highest row the last flush repainted

void dirty_add(LCDRect r)
{
	if (r.left < 0) r.left = 0;
	if (r.top < 0) r.top = 0;
	if (r.right > LCD_COLUMNS) r.right = LCD_COLUMNS;
	if (r.bottom > LCD_ROWS) r.bottom = LCD_ROWS;
	if (r.right <= r.left || r.bottom <= r.top)
		return;
	for (int b = r.top / DIRTY_BAND; b <= (r.bottom - 1) / DIRTY_BAND; b++) {
		int top = r.top > b * DIRTY_BAND ? r.top : b * DIRTY_BAND;
		int bottom = r.bottom < (b + 1) * DIRTY_BAND ? r.bottom : (b + 1) * DIRTY_BAND;
		if (!band_used[b]) {
			band_used[b] = true;
			band_left[b] = r.left;
			band_right[b] = r.right;
			band_top[b] = top;
			band_bottom[b] = bottom;
			continue;
		}
		if (r.left < band_left[b]) band_left[b] = r.left;
		if (r.right > band_right[b]) band_right[b] = r.right;
		if (top < band_top[b]) band_top[b] = top;
		if (bottom > band_bottom[b]) band_bottom[b] = bottom;
	}
}

void dirty_flush_from_layer(LCDBitmap* layer, int keep_above, LCDRect protect)
{
	uint8_t* fb = pd->graphics->getFrame();
	int w, h, rowbytes;
	uint8_t* mask;
	uint8_t* data;
	pd->graphics->getBitmapData(layer, &w, &h, &rowbytes, &mask, &data);
	int top_row = LCD_ROWS, bottom_row = -1;
	bool touches_protect = false;
	flushed_top = LCD_ROWS;
	for (int b = 0; b < DIRTY_BANDS; b++) {
		if (!band_used[b])
			continue;
		band_used[b] = false;
		if (band_top[b] < flushed_top)
			flushed_top = band_top[b];
		int top = band_top[b] > keep_above ? band_top[b] : keep_above;
		int bottom = band_bottom[b] < h ? band_bottom[b] : h;
		int b0 = band_left[b] / 8;
		int b1 = (band_right[b] + 7) / 8;
		if (b1 > VISIBLE_BYTES) b1 = VISIBLE_BYTES;
		if (b1 > rowbytes) b1 = rowbytes;
		for (int y = top; y < bottom; y++) {
			const uint8_t* src = data + y * rowbytes;
			uint8_t* dst = fb + y * LCD_ROWSIZE;
			for (int k = b0; k < b1; k++)
				dst[k] = src[k];
		}
		if (bottom > top) {
			if (top < top_row) top_row = top;
			if (bottom - 1 > bottom_row) bottom_row = bottom - 1;
		}
		if (band_left[b] < protect.right && band_right[b] > protect.left && band_top[b] < protect.bottom &&
		    band_bottom[b] > protect.top)
			touches_protect = true;
	}
	if (bottom_row >= top_row)
		pd->graphics->markUpdatedRows(top_row, bottom_row);
	if (touches_protect)
		pd->sprite->addDirtyRect(protect);
}

bool dirty_flushed_above(int rows)
{
	return flushed_top < rows;
}

void dirty_flush(void)
{
	flushed_top = LCD_ROWS;
	for (int b = 0; b < DIRTY_BANDS; b++) {
		if (!band_used[b])
			continue;
		if (band_top[b] < flushed_top)
			flushed_top = band_top[b];
		pd->sprite->addDirtyRect((LCDRect){ band_left[b], band_right[b], band_top[b], band_bottom[b] });
		band_used[b] = false;
	}
}

static int floor_div8(int x)
{
	return x >= 0 ? x >> 3 : -((-x + 7) >> 3);
}

bool blit_from_bitmap(LCDBitmap* bitmap, Blit* out)
{
	if (bitmap == NULL)
		return false;
	int w, h, rowbytes;
	uint8_t* mask;
	uint8_t* data;
	pd->graphics->getBitmapData(bitmap, &w, &h, &rowbytes, &mask, &data);
	if (w > 16 || h > 16)
		return false;
	out->w = (uint8_t)w;
	out->h = (uint8_t)h;
	for (int y = 0; y < h; y++) {
		uint16_t d = 0, m = 0;
		for (int x = 0; x < w; x++) {
			int byte = y * rowbytes + x / 8;
			int bit = 7 - x % 8;
			uint16_t px = (uint16_t)(1u << (15 - x));
			if ((data[byte] >> bit) & 1u)
				d |= px;
			if (mask == NULL || ((mask[byte] >> bit) & 1u))
				m |= px;
		}
		out->data[y] = d;
		out->mask[y] = m;
	}
	return true;
}

Blit blit_rect(int w, int h)
{
	Blit b = { 0 };
	if (w > 16) w = 16;
	if (h > 16) h = 16;
	b.w = (uint8_t)w;
	b.h = (uint8_t)h;
	uint16_t bits = (uint16_t)(0xFFFFu << (16 - w));
	for (int y = 0; y < h; y++) {
		b.data[y] = bits;
		b.mask[y] = bits;
	}
	return b;
}

void blit_begin(void)
{
	frame = pd->graphics->getFrame();
	row_min = LCD_ROWS;
	row_max = -1;
}

void blit_end(void)
{
	if (row_max >= row_min)
		pd->graphics->markUpdatedRows(row_min, row_max);
}

void blit_draw(const Blit* b, int x, int y)
{
	if (frame == NULL)
		return;
	int bx = floor_div8(x);
	int sh = x - bx * 8;   // 0..7
	for (int r = 0; r < b->h; r++) {
		int yy = y + r;
		if (yy < 0 || yy >= LCD_ROWS || b->mask[r] == 0)
			continue;
		uint32_t m = (uint32_t)b->mask[r] << (16 - sh);
		uint32_t d = (uint32_t)b->data[r] << (16 - sh);
		uint8_t* row = frame + yy * LCD_ROWSIZE;
		for (int k = 0; k < 3; k++) {
			int bi = bx + k;
			if (bi < 0 || bi >= VISIBLE_BYTES)
				continue;
			uint8_t mb = (uint8_t)(m >> (24 - 8 * k));
			if (mb == 0)
				continue;
			uint8_t db = (uint8_t)(d >> (24 - 8 * k));
			row[bi] = (uint8_t)((row[bi] & ~mb) | (db & mb));
		}
		if (yy < row_min) row_min = yy;
		if (yy > row_max) row_max = yy;
	}
}

void blit_bytes_to_bitmap(LCDBitmap* bitmap, int bx, int y, const uint8_t* src, int bytes, int rows)
{
	int w, h, rowbytes;
	uint8_t* mask;
	uint8_t* data;
	pd->graphics->getBitmapData(bitmap, &w, &h, &rowbytes, &mask, &data);
	for (int r = 0; r < rows; r++) {
		uint8_t* dst = data + (y + r) * rowbytes + bx;
		for (int k = 0; k < bytes; k++)
			dst[k] = src[r * bytes + k];
	}
}

bool blit_bitmap_bytes(LCDBitmap* bitmap, uint8_t* out, int cap)
{
	if (bitmap == NULL)
		return false;
	int w, h, rowbytes;
	uint8_t* mask;
	uint8_t* data;
	pd->graphics->getBitmapData(bitmap, &w, &h, &rowbytes, &mask, &data);
	int bytes = w / 8;
	if (w % 8 != 0 || bytes * h > cap)
		return false;
	for (int y = 0; y < h; y++)
		for (int k = 0; k < bytes; k++) {
			uint8_t d = data[y * rowbytes + k];
			out[y * bytes + k] = mask != NULL ? (uint8_t)(d & mask[y * rowbytes + k]) : d;
		}
	return true;
}

bool blit_from_glyph(LCDBitmap* glyph, Blit* out)
{
	if (!blit_from_bitmap(glyph, out))
		return false;
	for (int y = 0; y < out->h; y++) {
		uint16_t ink = (uint16_t)(out->mask[y] & ~out->data[y]);
		out->data[y] = ink;
		out->mask[y] = ink;
	}
	return true;
}

void blit_rows_from_bitmap(LCDBitmap* bitmap, int rows)
{
	if (frame == NULL)
		return;
	if (rows > LCD_ROWS) rows = LCD_ROWS;
	int w = 0, h = 0, rowbytes = 0;
	uint8_t* mask = NULL;
	uint8_t* data = NULL;
	if (bitmap != NULL)
		pd->graphics->getBitmapData(bitmap, &w, &h, &rowbytes, &mask, &data);
	for (int y = 0; y < rows; y++) {
		uint8_t* row = frame + y * LCD_ROWSIZE;
		for (int k = 0; k < VISIBLE_BYTES; k++)
			row[k] = (data != NULL && y < h && k < rowbytes) ? data[y * rowbytes + k] : 0;
	}
	if (rows > 0) {
		if (0 < row_min) row_min = 0;
		if (rows - 1 > row_max) row_max = rows - 1;
	}
}
