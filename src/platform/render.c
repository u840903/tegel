#include "platform/render.h"

#include <string.h>

#include "core/game.h"
#include "core/physics.h"
#include "levels/level_list.h"
#include "platform/art.h"
#include "platform/bench.h"
#include "platform/blit.h"
#include "platform/fx.h"
#include "platform/pd.h"
#include "platform/text.h"

enum {
	Z_BRICK = 5,
	Z_PADDLE = 10,
	Z_SCOREBAR = 30,
	Z_SCREEN = 40,
};

static LCDFont* font;

static LCDSprite* paddle_sprite;
// Balls are drawn straight onto the frame after the sprites (see draw_balls).
// Ball looks, indexed by fire | unstoppable << 1. Without art all four are the plain ball.
static LCDBitmap* ball_bitmaps[4];
// The small moving things as blitter images (blit.h): balls, capsules, shots,
// cannons. drawBitmap costs 50-100 us a call on the device; these cost a few.
static Blit ball_blits[4];
static Blit capsule_blits[POWER_KIND_COUNT];
static Blit shot_blit;
static Blit cannon_blit;
// Brick cells as packed bytes for the brick layer (24x10: 3 bytes x 10 rows;
// the cells are byte-aligned). bricks_blit: all loaded, else the old path.
enum { CELL_BYTES = (int)BRICK_W / 8, CELL_ROWS = (int)BRICK_H };
static uint8_t cell_brick[CELL_BYTES * CELL_ROWS], cell_capsule[CELL_BYTES * CELL_ROWS];
static uint8_t cell_flash[CELL_BYTES * CELL_ROWS], cell_empty[CELL_BYTES * CELL_ROWS];
static bool bricks_blit;
// Flames on the paddle while fire charges wait: (charges - 1) * 3 + animation
// frame. NULL = no flames (the art is missing).
static LCDBitmapTable* paddle_fire_table;
// Chevrons at the paddle's ends while Unstoppable charges wait: (charges - 1) * 4 + frame.
static LCDBitmapTable* paddle_unstoppable_table;
static int fire_tick;
// BANNER_ANIM_FRAMES must match BANNER_FRAMES in tools/make_art.py.
enum { BANNER_W = 400, BANNER_H = 32, BANNER_Y = ((int)WALL_TOP + (int)SCREEN_H) / 2 - 16,   // centred on the playfield (below the score bar)
	    BANNER_ANIM_FRAMES = 28 };
// Capsule banners: BANNER_ANIM_FRAMES sweep frames per kind. NULL = none.
static LCDBitmapTable* banner_table;
// LEVEL CLEAR: CLEAR_SWEEP_FRAMES reveal frames, as many shine frames, then the
// held frame (tools/make_art.py make_level_clear). NULL = text only.
enum { CLEAR_SWEEP_FRAMES = 16, CLEAR_TABLE_FRAMES = 2 * CLEAR_SWEEP_FRAMES + 1 };
static LCDBitmapTable* level_clear_table;
static LCDBitmapTable* you_win_table;   // the same layout, for YOU WIN
static LCDBitmapTable* game_over_table; // and for GAME OVER
static LCDBitmapTable* tegel_table;     // the same layout, 280 wide, for the title
// All bricks live in one screen-sized bitmap shown by one opaque sprite.
// A cell is redrawn only when it changes. (Design §14 fallback: 128 brick
// sprites made every moving sprite's dirty area check all of them.)
static LCDSprite* brick_layer_sprite;
static LCDBitmap* brick_layer;
// Falling capsules are drawn like the balls, one image per kind, indexed by
// PowerKind (POWER_NONE is never drawn).
static LCDBitmap* capsule_bitmaps[POWER_KIND_COUNT];
static LCDSprite* scorebar_sprite;
// The score bar drawn straight into the frame (blit.h) instead of by its sprite:
// it changes almost every frame (the score), and the sprite's text drawing
// cost about 1.4 ms a frame on the device. It only shows digits and shapes.
static bool bar_direct;      // the digits loaded: the sprite stays hidden
static bool bar_dirty = true;
static Blit digit_blits[10];
static int digit_w, digit_step;
static Blit life_blit, dot_blit, slash_blit, colon_blit;
static LCDSprite* screen_sprite;

static LCDBitmap* brick_bitmap;
static LCDBitmap* capsule_brick_bitmap;
static LCDBitmap* flash_brick_bitmap;
static LCDBitmap* paddle_bitmap;
static LCDBitmap* squashed_paddle_bitmap;     // placeholder squash, used without art
static LCDBitmapTable* paddle_squash_table;    // the author's squash frames, NULL = placeholder
// The author's full-screen art and pieces. NULL = placeholder.
static LCDBitmap* title_bitmap;
static LCDBitmap* scorebar_bitmap;
static LCDBitmapTable* brick_table;          // frame 0 normal, 1 capsule brick
static LCDBitmapTable* crank_prompt_table;   // 4 frames, shown while paused

// Crank prompt animation while paused.
enum { CRANK_FRAMES = 4, CRANK_FRAME_TICKS = 10, CRANK_SIZE = 64 };
static int crank_frame;
static int crank_ticks;


// Last values sent to each sprite, so sprites are only touched when something changed.
static float last_paddle_x = -1.0f;
static LCDBitmap* last_paddle_image = NULL;
static LCDBitmap* last_brick_image[BRICK_ROWS][BRICK_COLS];   // NULL = empty cell

// What the score bar and the state screen currently show.
static int shown_score = -1;
static int shown_lives = -1;
static int shown_high = -1;
static int shown_seconds = -1;     // level clock, whole seconds left
static int shown_level = -1;       // level index (LEVEL 1/3 in the score bar)
static int shown_time_bonus = 0;
static GameState shown_state = STATE_TITLE;
static bool shown_new_high = false;
static bool screen_initialised = false;

// ---- text helpers -----------------------------------------------------------

// The playfield is black, so all game text is white.
static void draw_text(const char* text, int x, int y)
{
	pd->graphics->setDrawMode(kDrawModeFillWhite);
	pd->graphics->drawText(text, strlen(text), kASCIIEncoding, x, y);
	pd->graphics->setDrawMode(kDrawModeCopy);
}

static int text_width(const char* text)
{
	return pd->graphics->getTextWidth(font, text, strlen(text), kASCIIEncoding, 0);
}

static void draw_text_centered(const char* text, int center_x, int y)
{
	draw_text(text, center_x - text_width(text) / 2, y);
}

// "PRESS (A) ...": the A drawn as a round Playdate A button, a white disc with
// a black A. after is the text after the button (may be "").
// The font's A is 4x7 px at columns 2-5, rows 0-6 of its 8x8 cell. A 12x13
// disc centres it exactly: 4 px each side, 3 above and below.
enum { BUTTON_D = 12, BUTTON_H = 13, BUTTON_GAP = 6, BUTTON_A_X = 2, BUTTON_A_Y = 3 };

static int press_a_width(const char* after)
{
	int w = text_width("PRESS") + BUTTON_GAP + BUTTON_D;
	if (after[0] != '\0')
		w += BUTTON_GAP + text_width(after);
	return w;
}

static void draw_press_a(int center_x, int y, const char* after)
{
	int x = center_x - press_a_width(after) / 2;
	draw_text("PRESS", x, y);
	x += text_width("PRESS") + BUTTON_GAP;
	int font_h = pd->graphics->getFontHeight(font);
	int by = y + (font_h - 1) / 2 - BUTTON_H / 2;   // the disc's middle on the text's middle
	pd->graphics->fillEllipse(x, by, BUTTON_D, BUTTON_H, 0.0f, 360.0f, kColorWhite);
	pd->graphics->setDrawMode(kDrawModeFillBlack);
	pd->graphics->drawText("A", 1, kASCIIEncoding, x + BUTTON_A_X, by + BUTTON_A_Y);
	pd->graphics->setDrawMode(kDrawModeCopy);
	x += BUTTON_D + BUTTON_GAP;
	if (after[0] != '\0')
		draw_text(after, x, y);
}

// ---- placeholder bitmaps ----------------------------------------------------

static LCDBitmap* make_rect_bitmap(int w, int h)
{
	return pd->graphics->newBitmap(w, h, kColorWhite);
}

static LCDBitmap* make_ball_bitmap(void)
{
	int size = (int)(BALL_R * 2.0f) + 1;
	LCDBitmap* bitmap = pd->graphics->newBitmap(size, size, kColorClear);
	pd->graphics->pushContext(bitmap);
	pd->graphics->fillEllipse(0, 0, size, size, 0.0f, 360.0f, kColorWhite);
	pd->graphics->popContext();
	return bitmap;
}

// Placeholder brick: white, with BRICK_GAP px left empty on the right and bottom.
static LCDBitmap* make_brick_bitmap(bool capsule)
{
	int w = (int)BRICK_W - BRICK_GAP + 1;   // drawRect/fillRect sizes below subtract 1
	int h = (int)BRICK_H - BRICK_GAP + 1;
	LCDBitmap* bitmap = pd->graphics->newBitmap((int)BRICK_W, (int)BRICK_H, kColorClear);
	pd->graphics->pushContext(bitmap);
	if (capsule) {
		pd->graphics->drawRect(0, 0, w - 1, h - 1, kColorWhite);
		pd->graphics->fillRect(w / 2 - 3, h / 2 - 2, 5, 3, kColorWhite);
	} else {
		pd->graphics->fillRect(0, 0, w - 1, h - 1, kColorWhite);
	}
	pd->graphics->popContext();
	return bitmap;
}

// A broken brick's flash: an empty white frame the size of the brick.
static LCDBitmap* make_flash_bitmap(void)
{
	int w = (int)BRICK_W;
	int h = (int)BRICK_H;
	LCDBitmap* bitmap = pd->graphics->newBitmap(w, h, kColorClear);
	pd->graphics->pushContext(bitmap);
	pd->graphics->drawRect(0, 0, w - BRICK_GAP, h - BRICK_GAP, kColorWhite);
	pd->graphics->popContext();
	return bitmap;
}

// Placeholder capsule: a rounded white pill with a black dot.
static LCDBitmap* make_capsule_bitmap(void)
{
	int w = (int)CAPSULE_W;
	int h = (int)CAPSULE_H;
	LCDBitmap* bitmap = pd->graphics->newBitmap(w, h, kColorClear);
	pd->graphics->pushContext(bitmap);
	pd->graphics->fillRoundRect(0, 0, w, h, h / 2, kColorWhite);
	pd->graphics->fillRect(w / 2 - 1, h / 2 - 1, 2, 2, kColorBlack);
	pd->graphics->popContext();
	return bitmap;
}

// ---- score bar --------------------------------------------------------------

enum { LIFE_SIZE = 5, LIFE_STEP = 8, MAX_LIFE_SQUARES = 10 };
// The score bar (the author's choices): the score at the left edge, the lives
// in the middle, and "n/m · M:SS" (level, a dot, the clock) at the right edge.
// The best score is shown on the title, not here.
enum { SLASH_W = 7, BAR_MARGIN = 8, DOT_GAP = 6, DOT_SIZE = 2 };

// "n/m": the level of the levels. The font has no '/', so the slash is a drawn line.
static int level_count_width(int level, int count)
{
	char buf[13];
	int w = text_width(text_int(level, buf)) + 1 + SLASH_W;
	return w + text_width(text_int(count, buf));
}

static void draw_level_count(int level, int count, int x, int y, int font_h)
{
	char buf[13];
	const char* n = text_int(level, buf);
	draw_text(n, x, y);
	x += text_width(n) + 1;
	pd->graphics->drawLine(x, y + font_h - 2, x + SLASH_W - 3, y, 1, kColorWhite);
	draw_text(text_int(count, buf), x + SLASH_W, y);
}

// The clock as M:SS. The game font has no ':', so the colon is two small squares.
enum { COLON_W = 6, COLON_DOT = 2 };

static int clock_width(int seconds)
{
	char buf[13];
	return text_width(text_int(seconds / 60, buf)) + COLON_W + text_width("00");
}

static void draw_clock(int seconds, int x, int y, int font_h)
{
	char buf[13];
	char sec[4] = { (char)('0' + seconds % 60 / 10), (char)('0' + seconds % 10), '\0', '\0' };
	text_int(seconds / 60, buf);
	draw_text(buf, x, y);
	x += text_width(buf);
	int dx = x + (COLON_W - COLON_DOT) / 2;
	pd->graphics->fillRect(dx, y + font_h / 2 - COLON_DOT - 1, COLON_DOT, COLON_DOT, kColorWhite);
	pd->graphics->fillRect(dx, y + font_h - COLON_DOT - 1, COLON_DOT, COLON_DOT, kColorWhite);
	draw_text(sec, x + COLON_W, y);
}

static void draw_scorebar(LCDSprite* sprite, PDRect bounds, PDRect drawrect)
{
	(void)sprite;
	(void)drawrect;

	int x = (int)bounds.x;
	int y = (int)bounds.y;
	char buf[13];
	bench_timer_start(BENCH_T_SCOREBAR);

	if (scorebar_bitmap != NULL)
		pd->graphics->drawBitmap(scorebar_bitmap, x, y, kBitmapUnflipped);
	// Score at the left edge, lives in the middle, "n/m · M:SS" at the right edge.
	int font_h = pd->graphics->getFontHeight(font);
	int ty = y + ((int)SCOREBAR_H - 1 - font_h) / 2;
	draw_text(text_int(shown_score, buf), x + BAR_MARGIN, ty);


	int lives = shown_lives;
	if (lives < 0) lives = 0;
	if (lives > MAX_LIFE_SQUARES) lives = MAX_LIFE_SQUARES;
	int lx = x + (int)SCREEN_W / 2 - (lives * LIFE_STEP - (LIFE_STEP - LIFE_SIZE)) / 2;
	int ly = ty + (font_h - LIFE_SIZE) / 2;
	for (int i = 0; i < lives; i++)
		pd->graphics->fillRect(lx + i * LIFE_STEP, ly, LIFE_SIZE, LIFE_SIZE, kColorWhite);

	if (shown_seconds >= 0 && shown_level >= 0) {
		int level = shown_level + 1;
		int cw = clock_width(shown_seconds);
		int lw = level_count_width(level, LEVEL_COUNT);
		int rx = x + (int)SCREEN_W - BAR_MARGIN - cw - DOT_GAP - DOT_SIZE - DOT_GAP - lw;
		draw_level_count(level, LEVEL_COUNT, rx, ty, font_h);
		rx += lw + DOT_GAP;
		pd->graphics->fillRect(rx, ty + (font_h - 1) / 2 - DOT_SIZE / 2, DOT_SIZE, DOT_SIZE, kColorWhite);
		draw_clock(shown_seconds, rx + DOT_SIZE + DOT_GAP, ty, font_h);
	}

	if (scorebar_bitmap == NULL)
		pd->graphics->fillRect(x, y + (int)SCOREBAR_H - 1, (int)SCREEN_W, 1, kColorWhite);
	bench_timer_stop(BENCH_T_SCOREBAR);
}

// ---- state screens ----------------------------------------------------------

static bool state_has_screen(GameState state)
{
	return state != STATE_SERVE && state != STATE_PLAY && state != STATE_LEVEL_CLEAR && state != STATE_WIN &&
	       state != STATE_GAME_OVER;
}

// YOU WIN: the lives bonus (already in the score) counted into the score.
static int win_bonus(const Game* game)
{
	return game->lives * LIFE_BONUS;
}

static int win_tally_shown(const Game* game)
{
	int t = game->state_timer - WIN_TALLY_START;
	int bonus = win_bonus(game);
	if (t <= 0)
		return 0;
	if (t >= WIN_TALLY_FRAMES)
		return bonus;
	return bonus / TIME_BONUS_PER_SECOND * t / WIN_TALLY_FRAMES * TIME_BONUS_PER_SECOND;
}



// The time bonus shown during LEVEL CLEAR: it counts up from 0 in steps of
// TIME_BONUS_PER_SECOND. The score bar rolls up with it.
static int tally_shown(const Game* game)
{
	if (game->state != STATE_LEVEL_CLEAR)
		return game->time_bonus;
	int t = game_clear_time(game) - CLEAR_TALLY_START;
	if (t <= 0)
		return 0;
	if (t >= CLEAR_TALLY_FRAMES)
		return game->time_bonus;
	int steps = game->time_bonus / TIME_BONUS_PER_SECOND;
	return steps * t / CLEAR_TALLY_FRAMES * TIME_BONUS_PER_SECOND;
}

// The score as shown: during LEVEL CLEAR and YOU WIN it rolls up with the tally.
static int score_shown(const Game* game)
{
	if (game->state == STATE_LEVEL_CLEAR)
		return game->score - game->time_bonus + tally_shown(game);
	if (game->state == STATE_WIN)
		return game->score - win_bonus(game) + win_tally_shown(game);
	return game->score;
}

// Every message box (Paused, Ball lost, Level clear, and GameOver/Win without
// art) uses this one rectangle. Balls and capsules are hidden where it is.
enum { BOX_W = 260, BOX_H = 84 };
#define BOX_X (((int)SCREEN_W - BOX_W) / 2)
#define BOX_Y (((int)SCREEN_H - BOX_H) / 2 + 8)

// A black box with a thin white border, empty inside.
static void draw_box_frame(void)
{
	pd->graphics->fillRect(BOX_X, BOX_Y, BOX_W, BOX_H, kColorBlack);
	pd->graphics->drawRect(BOX_X, BOX_Y, BOX_W, BOX_H, kColorWhite);
}

// The message box with up to three centred lines.
static void draw_box(const char* line1, const char* line2, const char* line3)
{
	int cx = (int)SCREEN_W / 2;
	draw_box_frame();
	if (line1) draw_text_centered(line1, cx, BOX_Y + 16);
	if (line2) draw_text_centered(line2, cx, BOX_Y + 38);
	if (line3) draw_text_centered(line3, cx, BOX_Y + 60);
}

// The screen area the crank animation covers, for redrawing just that part.
static LCDRect crank_rect(void)
{
	int x = BOX_X + 10;
	int y = BOX_Y + (BOX_H - CRANK_SIZE) / 2;
	LCDRect r = { x, x + CRANK_SIZE, y, y + CRANK_SIZE };
	return r;
}

// Paused: the crank animation on the left of the box, the text on the right.
static void draw_pause(void)
{
	if (crank_prompt_table == NULL) {
		draw_box("PAUSED", "UNDOCK THE CRANK", "TO CONTINUE");
		return;
	}
	LCDRect crank = crank_rect();
	int text_cx = crank.right + (BOX_X + BOX_W - crank.right) / 2;

	draw_box_frame();
	pd->graphics->drawBitmap(pd->graphics->getTableBitmap(crank_prompt_table, crank_frame),
	                         crank.left, crank.top, kBitmapUnflipped);
	draw_text_centered("PAUSED", text_cx, BOX_Y + 22);
	draw_text_centered("UNDOCK THE CRANK", text_cx, BOX_Y + 40);
	draw_text_centered("TO CONTINUE", text_cx, BOX_Y + 54);
}


static void draw_screen(LCDSprite* sprite, PDRect bounds, PDRect drawrect)
{
	(void)sprite;
	(void)bounds;
	(void)drawrect;

	char buf[13];

	switch (shown_state) {
	case STATE_TITLE: {
		int cx = (int)SCREEN_W / 2;
		char best_line[24];
		strcpy(best_line, "BEST ");
		strcat(best_line, text_int(shown_high, buf));
		if (title_bitmap != NULL) {
			// The art is black on the left: white text there, above and below the comet.
			int left_cx = 140;
			// TEGEL and PRESS A are animated in the overlay (draw_title).
			pd->graphics->drawBitmap(title_bitmap, 0, 0, kBitmapUnflipped);
			if (tegel_table == NULL)
				draw_text_centered("T E G E L", left_cx, 36);
			draw_text_centered(best_line, left_cx, 202);
			break;
		}
		pd->graphics->fillRect(0, 0, (int)SCREEN_W, (int)SCREEN_H, kColorBlack);
		draw_text_centered("T E G E L", cx, 70);
		draw_press_a(cx, 130, "TO START");
		draw_text_centered(best_line, cx, 170);
		break;
	}
	case STATE_PAUSED:
		draw_pause();
		break;
	case STATE_LIFE_LOST:
		draw_box("BALL LOST", NULL, NULL);
		break;
	default:
		break;
	}
}

// ---- setup and sync ---------------------------------------------------------

static LCDSprite* make_sprite(LCDBitmap* image, int z)
{
	LCDSprite* sprite = pd->sprite->newSprite();
	pd->sprite->setImage(sprite, image, kBitmapUnflipped);
	pd->sprite->setZIndex(sprite, (int16_t)z);
	pd->sprite->addSprite(sprite);
	return sprite;
}

static LCDSprite* make_draw_sprite(float w, float h, LCDSpriteDrawFunction* draw, int z)
{
	LCDSprite* sprite = pd->sprite->newSprite();
	pd->sprite->setSize(sprite, w, h);
	pd->sprite->moveTo(sprite, w / 2.0f, h / 2.0f);
	pd->sprite->setDrawFunction(sprite, draw);
	pd->sprite->setZIndex(sprite, (int16_t)z);
	pd->sprite->addSprite(sprite);
	return sprite;
}

void render_init(LCDFont* game_font)
{
	font = game_font;

	// The playfield is black: dirty areas in the sprite system are cleared to black.
	pd->graphics->setBackgroundColor(kColorBlack);

	paddle_bitmap = art_load("images/paddle");
	if (paddle_bitmap == NULL)
		paddle_bitmap = make_rect_bitmap((int)PADDLE_W, (int)PADDLE_H);
	squashed_paddle_bitmap = make_rect_bitmap(FX_SQUASH_W, FX_SQUASH_H);
	paddle_squash_table = art_load_table("images/paddle-squash", FX_SQUASH_FRAMES);
	paddle_sprite = make_sprite(paddle_bitmap, Z_PADDLE);
	last_paddle_image = paddle_bitmap;

	LCDBitmapTable* ball_table = art_load_table("images/ball", 4);
	LCDBitmap* plain_ball = ball_table == NULL ? make_ball_bitmap() : NULL;
	for (int k = 0; k < 4; k++)
		ball_bitmaps[k] = ball_table != NULL ? pd->graphics->getTableBitmap(ball_table, k) : plain_ball;
	paddle_fire_table = art_load_table("images/paddle-fire", MAX_CHARGES * 3);
	paddle_unstoppable_table = art_load_table("images/paddle-unstoppable", MAX_CHARGES * 4);
	banner_table = art_load_table("images/banner", (POWER_KIND_COUNT - 1) * BANNER_ANIM_FRAMES);
	level_clear_table = art_load_table("images/level-clear", CLEAR_TABLE_FRAMES);
	you_win_table = art_load_table("images/you-win", CLEAR_TABLE_FRAMES);
	game_over_table = art_load_table("images/game-over", CLEAR_TABLE_FRAMES);
	tegel_table = art_load_table("images/tegel", CLEAR_TABLE_FRAMES);

	brick_table = art_load_table("images/brick", 2);
	if (brick_table != NULL) {
		brick_bitmap = pd->graphics->getTableBitmap(brick_table, 0);
		capsule_brick_bitmap = pd->graphics->getTableBitmap(brick_table, 1);
	} else {
		brick_bitmap = make_brick_bitmap(false);
		capsule_brick_bitmap = make_brick_bitmap(true);
	}
	flash_brick_bitmap = make_flash_bitmap();
	brick_layer = pd->graphics->newBitmap((int)SCREEN_W, (int)SCREEN_H, kColorBlack);
	brick_layer_sprite = make_sprite(brick_layer, Z_BRICK);
	pd->sprite->moveTo(brick_layer_sprite, SCREEN_W / 2.0f, SCREEN_H / 2.0f);
	pd->sprite->setOpaque(brick_layer_sprite, 1);
	for (int row = 0; row < BRICK_ROWS; row++)
		for (int col = 0; col < BRICK_COLS; col++)
			last_brick_image[row][col] = NULL;

	// Table frames 0-3 are multiball, Fireball, Unstoppable, Laser.
	LCDBitmapTable* capsule_table = art_load_table("images/capsule", POWER_KIND_COUNT - 1);
	LCDBitmap* placeholder = capsule_table == NULL ? make_capsule_bitmap() : NULL;
	for (int k = POWER_MULTIBALL; k < POWER_KIND_COUNT; k++)
		capsule_bitmaps[k] = capsule_table != NULL ? pd->graphics->getTableBitmap(capsule_table, k - 1)
		                                           : placeholder;

	// The blitter's copies of the small images.
	for (int k = 0; k < 4; k++)
		blit_from_bitmap(ball_bitmaps[k], &ball_blits[k]);
	for (int k = POWER_MULTIBALL; k < POWER_KIND_COUNT; k++)
		blit_from_bitmap(capsule_bitmaps[k], &capsule_blits[k]);
	shot_blit = blit_rect(SHOT_W, SHOT_H);
	cannon_blit = blit_rect(5, CANNON_H);   // a two-row base and a one-pixel barrel
	for (int r = 0; r < CANNON_H - 2; r++)
		cannon_blit.data[r] = cannon_blit.mask[r] = (uint16_t)(1u << (15 - 2));
	bricks_blit = blit_bitmap_bytes(brick_bitmap, cell_brick, (int)sizeof(cell_brick)) &&
	              blit_bitmap_bytes(capsule_brick_bitmap, cell_capsule, (int)sizeof(cell_capsule)) &&
	              blit_bitmap_bytes(flash_brick_bitmap, cell_flash, (int)sizeof(cell_flash));

	title_bitmap = art_load("images/title");
	scorebar_bitmap = art_load("images/scorebar");
	crank_prompt_table = art_load_table("images/crank-prompt", CRANK_FRAMES);

	scorebar_sprite = make_draw_sprite(SCREEN_W, SCOREBAR_H, draw_scorebar, Z_SCOREBAR);
	bar_direct = true;
	for (int d = 0; d < 10 && bar_direct; d++) {
		LCDBitmap* glyph = NULL;
		int advance = 0;
		pd->graphics->getFontGlyph(font, (uint32_t)('0' + d), &glyph, &advance);
		bar_direct = blit_from_glyph(glyph, &digit_blits[d]);
	}
	digit_w = text_width("0");
	digit_step = text_width("00") - digit_w;
	if (bar_direct && digit_w > 0) {
		life_blit = blit_rect(LIFE_SIZE, LIFE_SIZE);
		dot_blit = blit_rect(DOT_SIZE, DOT_SIZE);
		colon_blit = blit_rect(COLON_DOT, COLON_DOT);
		// The slash: a line from the bottom left to the top right, like drawLine's.
		int font_h = pd->graphics->getFontHeight(font);
		int sh = font_h - 1, sw = SLASH_W - 3;
		slash_blit = (Blit){ 0 };
		slash_blit.w = (uint8_t)(sw + 1);
		slash_blit.h = (uint8_t)sh;
		for (int r = 0; r < sh; r++) {
			int x = ((sh - 1 - r) * sw * 2 + (sh - 1)) / (2 * (sh - 1));
			slash_blit.data[r] = slash_blit.mask[r] = (uint16_t)(1u << (15 - x));
		}
		pd->sprite->setVisible(scorebar_sprite, 0);
	} else {
		bar_direct = false;
	}
	screen_sprite = make_draw_sprite(SCREEN_W, SCREEN_H, draw_screen, Z_SCREEN);
}

static void sync_bricks(const Game* game)
{
	bool drawing = false;
	for (int row = 0; row < BRICK_ROWS; row++) {
		for (int col = 0; col < BRICK_COLS; col++) {
			const Brick* brick = &game->bricks[row][col];
			LCDBitmap* image = NULL;
			if (fx_brick_flashing(row, col))
				image = flash_brick_bitmap;
			else if (brick->alive)
				image = brick->power != POWER_NONE ? capsule_brick_bitmap : brick_bitmap;
			if (image == last_brick_image[row][col])
				continue;

			int x = (int)BRICK_SIDE + col * (int)BRICK_W;
			int y = (int)BRICK_TOP + row * (int)BRICK_H;
			if (bricks_blit) {
				// Byte-aligned cells: copy the cell's bytes straight into the layer.
				const uint8_t* src = image == NULL ? cell_empty
				                   : image == flash_brick_bitmap ? cell_flash
				                   : image == capsule_brick_bitmap ? cell_capsule : cell_brick;
				blit_bytes_to_bitmap(brick_layer, x / 8, y, src, CELL_BYTES, CELL_ROWS);
				dirty_add((LCDRect){ x, x + (int)BRICK_W, y, y + (int)BRICK_H });
				last_brick_image[row][col] = image;
				continue;
			}
			if (!drawing) {
				pd->graphics->pushContext(brick_layer);
				drawing = true;
			}
			pd->graphics->fillRect(x, y, (int)BRICK_W, (int)BRICK_H, kColorBlack);
			if (image != NULL)
				pd->graphics->drawBitmap(image, x, y, kBitmapUnflipped);
			LCDRect dirty = { x, x + (int)BRICK_W, y, y + (int)BRICK_H };
			dirty_add(dirty);
			last_brick_image[row][col] = image;
		}
	}
	if (drawing)
		pd->graphics->popContext();
}

static void sync_paddle(const Game* game)
{
	int frame = fx_paddle_squash_frame();
	LCDBitmap* image = paddle_bitmap;
	if (frame >= 0)
		image = paddle_squash_table != NULL ? pd->graphics->getTableBitmap(paddle_squash_table, frame)
		                                    : squashed_paddle_bitmap;
	if (image != last_paddle_image) {
		pd->sprite->setImage(paddle_sprite, image, kBitmapUnflipped);
		last_paddle_image = image;
		last_paddle_x = -1.0f;   // force a move so the new size is placed
	}
	if (game->paddle.x != last_paddle_x) {
		// The placeholder squash is thinner and keeps its bottom edge in place.
		// (The art's squash frames are full-size and draw the press themselves.)
		float y = image == squashed_paddle_bitmap ? PADDLE_Y + PADDLE_H / 2.0f - FX_SQUASH_H / 2.0f
		                                          : PADDLE_Y;
		pd->sprite->moveTo(paddle_sprite, game->paddle.x, y);
		last_paddle_x = game->paddle.x;
	}
}

// The overlay: everything that moves is drawn straight onto the frame after
// the sprites, and its area is marked dirty so the sprite system repaints it
// next frame. One rect covers a ball and its trail. Sprites cost far more on
// the device (see the design, §10). The overlay shows only while no message
// box or full-screen art is up.
// Flames rise from the paddle while fire charges wait; more charges, taller flames.
enum { FIRE_W = 48, FIRE_H = 12 };

// Charges waiting on the paddle: flames for fire, rising chevrons at the ends
// for Unstoppable (drawn XOR so they show over the flames). More charges, more of each.
static void draw_paddle_charges(const Game* game)
{
	int fire = game->powers.fire_level;
	int unstoppable = game->powers.unstoppable_charges;
	if (fire <= 0 && unstoppable <= 0)
		return;
	if (game->state == STATE_PLAY || game->state == STATE_SERVE)
		fire_tick++;
	int x = (int)(game->paddle.x - FIRE_W / 2.0f);
	int y = (int)(PADDLE_Y - PADDLE_H / 2.0f) + 1 - FIRE_H;   // the bottom row sits on the paddle top
	int anim = fire_tick / FX_FIRE_ANIM_TICKS;
	if (fire > 0 && paddle_fire_table != NULL) {
		int frame = ((fire < MAX_CHARGES ? fire : MAX_CHARGES) - 1) * 3 + anim % 3;
		pd->graphics->drawBitmap(pd->graphics->getTableBitmap(paddle_fire_table, frame), x, y, kBitmapUnflipped);
	}
	if (unstoppable > 0 && paddle_unstoppable_table != NULL) {
		int frame = ((unstoppable < MAX_CHARGES ? unstoppable : MAX_CHARGES) - 1) * 4 + anim % 4;
		pd->graphics->setDrawMode(kDrawModeXOR);
		pd->graphics->drawBitmap(pd->graphics->getTableBitmap(paddle_unstoppable_table, frame), x, y, kBitmapUnflipped);
		pd->graphics->setDrawMode(kDrawModeCopy);
	}
	dirty_add((LCDRect){ x, x + FIRE_W, y, y + FIRE_H });
}

// Laser: a small cannon at each of the paddle's cannon spots (2, 4 or 6) while
// Laser lasts, blinking during the last LASER_WARN_FRAMES. The shots leave from the barrels.
enum { CANNON_W = 5, BARREL_W = 1, CANNON_BLINK_TICKS = 4 };

static void draw_cannons(const Game* game)
{
	int left = game->powers.laser_frames;
	if (left <= 0)
		return;
	if (left <= LASER_WARN_FRAMES && (left / CANNON_BLINK_TICKS) % 2 == 0)
		return;
	int top = (int)(PADDLE_Y - PADDLE_H / 2.0f) - CANNON_H;
	float xs[2 * LASER_MAX_PAIRS];
	int n = laser_cannons(game, xs);
	for (int i = 0; i < n; i++) {
		int barrel_x = (int)xs[i];
		int x = barrel_x - CANNON_W / 2;
		blit_draw(&cannon_blit, x, top);   // a two-row base and a one-pixel barrel
		dirty_add((LCDRect){ x, x + CANNON_W, top, top + CANNON_H });
	}
}

// Laser shots: thin white lines, each with its own dirty rect.
static void draw_shots(const Game* game)
{
	for (int i = 0; i < MAX_SHOTS; i++) {
		const Shot* shot = &game->powers.shots[i];
		if (!shot->active)
			continue;
		int x = (int)shot->x;
		int y = (int)(shot->y - (float)SHOT_H / 2.0f);
		blit_draw(&shot_blit, x, y);
		dirty_add((LCDRect){ x, x + SHOT_W, y, y + SHOT_H });
	}
}

// The capsule banner, drawn under the moving objects so balls stay visible.
static void draw_banner(void)
{
	int kind, elapsed;
	if (banner_table == NULL || !fx_banner(&kind, &elapsed))
		return;
	int frame = elapsed * BANNER_ANIM_FRAMES / FX_BANNER_FRAMES;
	LCDBitmap* image = pd->graphics->getTableBitmap(banner_table, (kind - 1) * BANNER_ANIM_FRAMES + frame);
	pd->graphics->drawBitmap(image, 0, BANNER_Y, kBitmapUnflipped);
	dirty_add((LCDRect){ 0, BANNER_W, BANNER_Y, BANNER_Y + BANNER_H });
}

// LEVEL CLEAR: the banner (reveal, held while the tally counts, a shine when
// it lands) and the counting time bonus below it.
enum { CLEAR_TEXT_Y = BANNER_Y + BANNER_H + 14, CLEAR_TEXT_H = 16 };

// A lasting banner at y: the reveal, held, then a shine at shine_at.
static void draw_lasting_banner(LCDBitmapTable* table, const char* fallback, int t, int shine_at, int y)
{
	int shine = t - shine_at;
	if (table != NULL) {
		int frame = CLEAR_TABLE_FRAMES - 1;   // held
		if (t < CLEAR_SWEEP_FRAMES)
			frame = t;
		else if (shine >= 0 && shine < CLEAR_SWEEP_FRAMES)
			frame = CLEAR_SWEEP_FRAMES + shine;
		pd->graphics->drawBitmap(pd->graphics->getTableBitmap(table, frame), 0, y, kBitmapUnflipped);
	} else {
		draw_text_centered(fallback, (int)SCREEN_W / 2, y + 8);
	}
	dirty_add((LCDRect){ 0, BANNER_W, y, y + BANNER_H });
}

// A centred line of text in the overlay, with its own dirty rect.
static void overlay_line(const char* text, int y)
{
	draw_text_centered(text, (int)SCREEN_W / 2, y);
	dirty_add((LCDRect){ 0, (int)SCREEN_W, y, y + CLEAR_TEXT_H });
}

// YOU WIN (the author's choices): the banner in the middle of the playfield,
// where LEVEL CLEAR's is, with the lives bonus and the score counting up above
// it, and NEW HIGH SCORE (blinking) and PRESS A below it, evenly around it.
// The fireworks are particles (fx.c).
enum { WIN_BANNER_Y = BANNER_Y, WIN_LINE2_Y = BANNER_Y - 26, WIN_LINE1_Y = WIN_LINE2_Y - 20,
       WIN_LINE3_Y = BANNER_Y + BANNER_H + 12, WIN_PRESS_Y = WIN_LINE3_Y + 30 };

static void draw_you_win(const Game* game)
{
	int t = game->state_timer;
	int landed = WIN_TALLY_START + WIN_TALLY_FRAMES;
	draw_lasting_banner(you_win_table, "YOU WIN", t, landed, WIN_BANNER_Y);
	if (t >= WIN_TALLY_START) {
		char line[32] = "LIVES BONUS ";
		text_append_int(line, (int)sizeof(line), game->lives);
		text_append(line, (int)sizeof(line), " X ");
		text_append_int(line, (int)sizeof(line), LIFE_BONUS);
		overlay_line(line, WIN_LINE1_Y);
		char score[32] = "SCORE ";
		text_append_int(score, (int)sizeof(score), score_shown(game));
		overlay_line(score, WIN_LINE2_Y);
	}
	if (t >= landed && game->new_high_score && (t / 10) % 2 == 0)
		overlay_line("NEW HIGH SCORE", WIN_LINE3_Y);
	else if (t >= landed && game->new_high_score)
		dirty_add((LCDRect){ 0, (int)SCREEN_W, WIN_LINE3_Y, WIN_LINE3_Y + CLEAR_TEXT_H });
	if (t >= WIN_PRESS_A_FRAMES && (t / 25) % 2 == 0) {
		draw_press_a((int)SCREEN_W / 2, WIN_PRESS_Y, "");
		dirty_add((LCDRect){ 0, (int)SCREEN_W, WIN_PRESS_Y - 2, WIN_PRESS_Y + CLEAR_TEXT_H });
	}
	else if (t >= WIN_PRESS_A_FRAMES)
		dirty_add((LCDRect){ 0, (int)SCREEN_W, WIN_PRESS_Y, WIN_PRESS_Y + CLEAR_TEXT_H });
}

// GAME OVER (the author's request: the old picture wasn't pretty): the same
// kind of banner in the middle, under what is left of the bricks (which end
// just above it), and below it the score, NEW HIGH SCORE (blinking) or the
// best score, then PRESS A. Calm: no tally, no fireworks.
enum { OVER_SHINE_AT = 40, OVER_PRESS_FRAMES = 60, OVER_SCORE_Y = BANNER_Y + BANNER_H + 12,
       OVER_BEST_Y = OVER_SCORE_Y + 20, OVER_PRESS_Y = OVER_BEST_Y + 30 };

static void draw_game_over(const Game* game)
{
	int t = game->state_timer;
	char buf[13];
	draw_lasting_banner(game_over_table, "GAME OVER", t, OVER_SHINE_AT, WIN_BANNER_Y);
	if (t >= CLEAR_SWEEP_FRAMES) {
		char score[32] = "SCORE ";
		text_append(score, (int)sizeof(score), text_int(game->score, buf));
		overlay_line(score, OVER_SCORE_Y);
		if (game->new_high_score) {
			if ((t / 10) % 2 == 0)
				overlay_line("NEW HIGH SCORE", OVER_BEST_Y);
			else
				dirty_add((LCDRect){ 0, (int)SCREEN_W, OVER_BEST_Y, OVER_BEST_Y + CLEAR_TEXT_H });
		} else {
			char best[32] = "BEST ";
			text_append(best, (int)sizeof(best), text_int(game->high_score, buf));
			overlay_line(best, OVER_BEST_Y);
		}
	}
	if (t >= OVER_PRESS_FRAMES && (t / 25) % 2 == 0) {
		draw_press_a((int)SCREEN_W / 2, OVER_PRESS_Y, "");
		dirty_add((LCDRect){ 0, (int)SCREEN_W, OVER_PRESS_Y - 2, OVER_PRESS_Y + CLEAR_TEXT_H });
	} else if (t >= OVER_PRESS_FRAMES) {
		dirty_add((LCDRect){ 0, (int)SCREEN_W, OVER_PRESS_Y - 2, OVER_PRESS_Y + CLEAR_TEXT_H });
	}
}

static void draw_level_clear(const Game* game)
{
	// The finale's shockwave ring, at normal size (the camera has cut away).
	float rx, ry, rr;
	int width;
	if (fx_finale_ring(&rx, &ry, &rr, &width)) {
		int r = (int)rr;
		pd->graphics->drawEllipse((int)rx - r, (int)ry - r, 2 * r, 2 * r, width, 0.0f, 360.0f, kColorWhite);
		dirty_add((LCDRect){ (int)rx - r - 1, (int)rx + r + 1, (int)ry - r - 1, (int)ry + r + 1 });
	}
	int t = game_clear_time(game);
	draw_lasting_banner(level_clear_table, "LEVEL CLEAR", t, CLEAR_TALLY_START + CLEAR_TALLY_FRAMES, BANNER_Y);

	if (t >= CLEAR_TALLY_START) {
		char line[32] = "TIME BONUS ";
		text_append_int(line, (int)sizeof(line), tally_shown(game));
		draw_text_centered(line, (int)SCREEN_W / 2, CLEAR_TEXT_Y);
		dirty_add((LCDRect){ 0, (int)SCREEN_W, CLEAR_TEXT_Y, CLEAR_TEXT_Y + CLEAR_TEXT_H });
	}
}

// ---- the finale's camera (docs/designs/finale.md) -----------------------------

// While the last brick's finale runs, the playfield is drawn here through a
// camera instead of by the sprites: only a handful of objects are left, so
// drawing them scaled is cheap. World (cam_x, cam_y) lands on the playfield's
// centre, everything scaled by cam_zoom.
#define PLAY_CX (SCREEN_W / 2.0f)
#define PLAY_CY ((WALL_TOP + SCREEN_H) / 2.0f)
#define PLAY_HALF_H ((SCREEN_H - WALL_TOP) / 2.0f)
static bool cam_on;
static bool paddle_visible = true;
static float cam_x, cam_y, cam_zoom = 1.0f;

// Camera mode lasts while the slow motion does; the hit cuts straight to
// LEVEL CLEAR at normal size (the author's choice: no zoom out).
static bool camera_wanted(const Game* game)
{
	return game->state == STATE_PLAY && game->slow > 0.0f;
}

// Aim the camera: the last brick in the centre (the author's choice; the view
// may go past the playfield's edges), zoomed with the slow motion but kept wide
// enough to show the nearest ball or shot. Smoothed every frame.
static void camera_update(const Game* game)
{
	float bx = brick_center_x(game->finale_col);
	float by = brick_center_y(game->finale_row);
	float tx = bx, ty = by, tz = 1.0f;
	float ox = bx, oy = by + 60.0f, best = 1e9f;
	for (int i = 0; i < game->ball_count; i++) {
		float dx = game->balls[i].x - bx, dy = game->balls[i].y - by;
		if (dx * dx + dy * dy < best) {
			best = dx * dx + dy * dy;
			ox = game->balls[i].x;
			oy = game->balls[i].y;
		}
	}
	for (int i = 0; i < MAX_SHOTS; i++) {
		const Shot* s = &game->powers.shots[i];
		float dx = s->x - bx, dy = s->y - by;
		if (s->active && dx * dx + dy * dy < best) {
			best = dx * dx + dy * dy;
			ox = s->x;
			oy = s->y;
		}
	}
	float hx = (bx > ox ? bx - ox : ox - bx) + 30.0f;
	float hy = (by > oy ? by - oy : oy - by) + 20.0f;
	float fit = PLAY_CX / hx < PLAY_HALF_H / hy ? PLAY_CX / hx : PLAY_HALF_H / hy;
	tz = 1.0f + (FINALE_ZOOM_MAX - 1.0f) * (game->slow / FINALE_SLOW);
	if (tz > fit)
		tz = fit > 1.0f ? fit : 1.0f;
	if (!cam_on) {
		cam_x = PLAY_CX;
		cam_y = PLAY_CY;
		cam_zoom = 1.0f;
	}
	cam_zoom += (tz - cam_zoom) * 0.2f;
	cam_x += (tx - cam_x) * 0.2f;
	cam_y += (ty - cam_y) * 0.2f;
}

static int cam_sx(float x)
{
	return (int)((x - cam_x) * cam_zoom + PLAY_CX);
}

static int cam_sy(float y)
{
	return (int)((y - cam_y) * cam_zoom + PLAY_CY);
}

// A bitmap whose top-left is at world (x, y), through the camera.
static void cam_bitmap(LCDBitmap* image, float x, float y)
{
	pd->graphics->drawScaledBitmap(image, cam_sx(x), cam_sy(y), cam_zoom, cam_zoom);
}

static void draw_camera(const Game* game)
{
	pd->graphics->setClipRect(0, (int)WALL_TOP, (int)SCREEN_W, (int)(SCREEN_H - WALL_TOP));
	for (int row = 0; row < BRICK_ROWS; row++)
		for (int col = 0; col < BRICK_COLS; col++) {
			const Brick* b = &game->bricks[row][col];
			LCDBitmap* image = NULL;
			if (fx_brick_flashing(row, col))
				image = flash_brick_bitmap;
			else if (b->alive)
				image = b->power != POWER_NONE ? capsule_brick_bitmap : brick_bitmap;
			if (image != NULL)
				cam_bitmap(image, BRICK_SIDE + (float)col * BRICK_W, BRICK_TOP + (float)row * BRICK_H);
		}
	for (int i = 0; i < MAX_CAPSULES; i++) {
		const Capsule* c = &game->capsules[i];
		if (c->active && c->power > POWER_NONE && c->power < POWER_KIND_COUNT)
			cam_bitmap(capsule_bitmaps[c->power], c->x - CAPSULE_W / 2.0f, c->y - CAPSULE_H / 2.0f);
	}
	for (int i = 0; i < game->ball_count; i++) {
		const Ball* b = &game->balls[i];
		cam_bitmap(ball_bitmaps[(b->fire ? 1 : 0) | (b->unstoppable ? 2 : 0)], b->x - BALL_R, b->y - BALL_R);
	}
	for (int i = 0; i < MAX_SHOTS; i++) {
		const Shot* s = &game->powers.shots[i];
		if (s->active) {
			int w = (int)((float)SHOT_W * cam_zoom + 0.5f), h = (int)((float)SHOT_H * cam_zoom);
			pd->graphics->fillRect(cam_sx(s->x), cam_sy(s->y - (float)SHOT_H / 2.0f), w > 0 ? w : 1, h, kColorWhite);
		}
	}
	fx_draw_particles_camera(cam_x, cam_y, cam_zoom, PLAY_CX, PLAY_CY);
	float rx, ry, rr;
	int width;
	if (fx_finale_ring(&rx, &ry, &rr, &width)) {
		int r = (int)(rr * cam_zoom);
		pd->graphics->drawEllipse(cam_sx(rx) - r, cam_sy(ry) - r, 2 * r, 2 * r, width, 0.0f, 360.0f, kColorWhite);
	}
	pd->graphics->clearClipRect();
	// The sprites are hidden: repaint the whole playfield (black) next frame.
	dirty_add((LCDRect){ 0, (int)SCREEN_W, (int)WALL_TOP, (int)SCREEN_H });
}

// Switch camera mode on or off: the brick layer and paddle sprites are hidden
// while the camera draws.
static void camera_sync(const Game* game)
{
	bool want = camera_wanted(game);
	if (want) {
		camera_update(game);
		if (!cam_on) {
			pd->sprite->setVisible(brick_layer_sprite, 0);
			cam_on = true;
			bar_dirty = true;   // hiding the layer repaints the whole screen, the score bar's rows too
		}
	} else if (cam_on) {
		pd->sprite->setVisible(brick_layer_sprite, 1);
		dirty_add((LCDRect){ 0, (int)SCREEN_W, 0, (int)SCREEN_H });
		cam_on = false;
		bar_dirty = true;
	}

	// The paddle is hidden in the zoom, in LEVEL CLEAR, on YOU WIN and GAME OVER (the author's choice).
	bool paddle_shown = !cam_on && game->state != STATE_LEVEL_CLEAR && game->state != STATE_WIN &&
	                    game->state != STATE_GAME_OVER;
	if (paddle_shown != paddle_visible) {
		pd->sprite->setVisible(paddle_sprite, paddle_shown ? 1 : 0);
		paddle_visible = paddle_shown;
	}
}

// The title, over the author's picture: the TEGEL banner (revealed, then a
// shine every TITLE_SHINE_EVERY frames), PRESS (A) TO START blinking, and the
// sparks at the comet's impact (fx.c).
enum { TITLE_CX = 140, TITLE_BANNER_Y = 36, TITLE_PRESS_Y = 176, TITLE_W = 280 };

static void draw_title(const Game* game)
{
	if (title_bitmap == NULL)
		return;   // the plain title has no animation
	int t = game->state_timer;
	if (tegel_table != NULL) {
		int frame = CLEAR_TABLE_FRAMES - 1;
		if (t < CLEAR_SWEEP_FRAMES)
			frame = t;
		else {
			int phase = (t - CLEAR_SWEEP_FRAMES) % TITLE_SHINE_EVERY;
			int shine = phase - (TITLE_SHINE_EVERY - CLEAR_SWEEP_FRAMES);
			if (shine >= 0)
				frame = CLEAR_SWEEP_FRAMES + shine;
		}
		pd->graphics->drawBitmap(pd->graphics->getTableBitmap(tegel_table, frame), TITLE_CX - TITLE_W / 2,
		                         TITLE_BANNER_Y, kBitmapUnflipped);
		dirty_add((LCDRect){ TITLE_CX - TITLE_W / 2, TITLE_CX + TITLE_W / 2, TITLE_BANNER_Y,
		                                    TITLE_BANNER_Y + BANNER_H });
	}
	if (t % TITLE_BLINK_FRAMES < TITLE_BLINK_FRAMES * 2 / 3)
		draw_press_a(TITLE_CX, TITLE_PRESS_Y, "TO START");
	dirty_add((LCDRect){ 0, TITLE_W, TITLE_PRESS_Y - 2, TITLE_PRESS_Y + CLEAR_TEXT_H });
	fx_draw_particles();
}

static void render_overlay(const Game* game)
{
	if (game->state == STATE_TITLE) {
		draw_title(game);
		return;
	}
	if (cam_on) {
		draw_camera(game);
		return;
	}
	if (state_has_screen(game->state))
		return;
	if (game->state == STATE_LEVEL_CLEAR || game->state == STATE_WIN || game->state == STATE_GAME_OVER) {
		if (game->state == STATE_LEVEL_CLEAR)
			draw_level_clear(game);
		else if (game->state == STATE_WIN)
			draw_you_win(game);
		else
			draw_game_over(game);
		fx_draw_particles();
		return;
	}

	draw_banner();
	bench_mark(BENCH_OV_BANNER);
	draw_cannons(game);
	draw_paddle_charges(game);
	bench_mark(BENCH_OV_PADDLE);
	draw_shots(game);
	bench_mark(BENCH_OV_SHOTS);

	for (int i = 0; i < MAX_CAPSULES; i++) {
		const Capsule* c = &game->capsules[i];
		if (!c->active || c->power == POWER_NONE || c->power >= POWER_KIND_COUNT)
			continue;
		int x = (int)(c->x - CAPSULE_W / 2.0f);
		int y = (int)(c->y - CAPSULE_H / 2.0f);
		blit_draw(&capsule_blits[c->power], x, y);
		LCDRect dirty = { x, x + (int)CAPSULE_W, y, y + (int)CAPSULE_H };
		dirty_add(dirty);
	}
	bench_mark(BENCH_OV_CAPSULES);

	int size = (int)(BALL_R * 2.0f) + 1;
	for (int i = 0; i < game->ball_count; i++) {
		int x = (int)game->balls[i].x - (int)BALL_R;
		int y = (int)game->balls[i].y - (int)BALL_R;
		LCDRect area = fx_draw_trail(i, (LCDRect){ x, x + size, y, y + size });
		const Ball* b = &game->balls[i];
		blit_draw(&ball_blits[(b->fire ? 1 : 0) | (b->unstoppable ? 2 : 0)], x, y);
		dirty_add(area);
	}
	bench_mark(BENCH_OV_BALLS);

	fx_draw_particles();
}

// ---- the score bar, drawn directly ---------------------------------------

static int bar_width(const char* digits)
{
	int n = (int)strlen(digits);
	return n > 0 ? digit_w + (n - 1) * digit_step : 0;
}

static void bar_text(const char* digits, int x, int y)
{
	for (const char* c = digits; *c != '\0'; c++, x += digit_step)
		if (*c >= '0' && *c <= '9')
			blit_draw(&digit_blits[*c - '0'], x, y);
}

// The same layout as draw_scorebar: score at the left edge, lives in the
// middle, "n/m · M:SS" at the right edge.
static void draw_scorebar_direct(void)
{
	char buf[13], buf2[13];
	blit_rows_from_bitmap(scorebar_bitmap, (int)SCOREBAR_H);
	int font_h = pd->graphics->getFontHeight(font);
	int ty = ((int)SCOREBAR_H - 1 - font_h) / 2;
	bar_text(text_int(shown_score, buf), BAR_MARGIN, ty);

	int lives = shown_lives;
	if (lives < 0) lives = 0;
	if (lives > MAX_LIFE_SQUARES) lives = MAX_LIFE_SQUARES;
	int lx = (int)SCREEN_W / 2 - (lives * LIFE_STEP - (LIFE_STEP - LIFE_SIZE)) / 2;
	int ly = ty + (font_h - LIFE_SIZE) / 2;
	for (int i = 0; i < lives; i++)
		blit_draw(&life_blit, lx + i * LIFE_STEP, ly);

	if (shown_seconds >= 0 && shown_level >= 0) {
		const char* level = text_int(shown_level + 1, buf);
		char count[13];
		strcpy(count, text_int(LEVEL_COUNT, buf2));
		char minutes[13];
		strcpy(minutes, text_int(shown_seconds / 60, buf2));
		char seconds[3] = { (char)('0' + shown_seconds % 60 / 10), (char)('0' + shown_seconds % 10), '\0' };
		int lw = bar_width(level) + 1 + SLASH_W + bar_width(count);
		int cw = bar_width(minutes) + COLON_W + bar_width(seconds);
		int rx = (int)SCREEN_W - BAR_MARGIN - cw - DOT_GAP - DOT_SIZE - DOT_GAP - lw;
		bar_text(level, rx, ty);
		rx += bar_width(level) + 1;
		blit_draw(&slash_blit, rx, ty);
		bar_text(count, rx + SLASH_W, ty);
		rx += SLASH_W + bar_width(count) + DOT_GAP;
		blit_draw(&dot_blit, rx, ty + (font_h - 1) / 2 - DOT_SIZE / 2);
		rx += DOT_SIZE + DOT_GAP;
		bar_text(minutes, rx, ty);
		rx += bar_width(minutes);
		int dx = rx + (COLON_W - COLON_DOT) / 2;
		blit_draw(&colon_blit, dx, ty + font_h / 2 - COLON_DOT - 1);
		blit_draw(&colon_blit, dx, ty + font_h - COLON_DOT - 1);
		bar_text(seconds, rx + COLON_W, ty);
	}
	if (scorebar_bitmap == NULL) {
		Blit line = blit_rect(16, 1);
		for (int x = 0; x < (int)SCREEN_W; x += 16)
			blit_draw(&line, x, (int)SCOREBAR_H - 1);
	}
}

// Full-screen art (the title) covers the score bar.
static bool bar_covered(const Game* game)
{
	return game->state == STATE_TITLE;
}

void render_sync(const Game* game)
{
	sync_paddle(game);

	sync_bricks(game);
	bench_mark(BENCH_SYNC_BRICKS);

	// Whole seconds, rounded down like the time bonus: 0:00 means no bonus.
	int seconds = game->time_frames / FRAMES_PER_SECOND;
	// During LEVEL CLEAR and YOU WIN the score bar rolls up with the tally.
	int score = score_shown(game);
	if (score != shown_score || game->lives != shown_lives || game->high_score != shown_high ||
	    seconds != shown_seconds || game->time_bonus != shown_time_bonus || game->level != shown_level) {
		shown_level = game->level;
		shown_score = score;
		shown_lives = game->lives;
		shown_high = game->high_score;
		shown_seconds = seconds;
		shown_time_bonus = game->time_bonus;
		if (!bar_direct)
			pd->sprite->markDirty(scorebar_sprite);
		bar_dirty = true;
		if (state_has_screen(game->state))
			pd->sprite->markDirty(screen_sprite);
	}

	if (!screen_initialised || game->state != shown_state || game->new_high_score != shown_new_high) {
		shown_state = game->state;
		shown_new_high = game->new_high_score;
		screen_initialised = true;
		pd->sprite->setVisible(screen_sprite, state_has_screen(game->state) ? 1 : 0);
		pd->sprite->markDirty(screen_sprite);
		bar_dirty = true;
	}

	// Turn the crank prompt while paused; redraw only the crank's square.
	if (game->state == STATE_PAUSED && crank_prompt_table != NULL) {
		if (++crank_ticks >= CRANK_FRAME_TICKS) {
			crank_ticks = 0;
			crank_frame = (crank_frame + 1) % CRANK_FRAMES;
			dirty_add(crank_rect());
		}
	} else {
		crank_ticks = 0;
		crank_frame = 0;
	}

	camera_sync(game);
	bench_mark(BENCH_SYNC);
	// Last frame's overlay areas and this frame's brick cells, as bands. In
	// Serve and Play they are repainted straight from the brick layer; with a
	// screen, the camera or no byte-copy art, the sprite system repaints them.
	if (bricks_blit && !cam_on && (game->state == STATE_PLAY || game->state == STATE_SERVE)) {
		int half = (FX_SQUASH_W > (int)PADDLE_W ? FX_SQUASH_W : (int)PADDLE_W) / 2 + 1;
		LCDRect paddle = { (int)game->paddle.x - half, (int)game->paddle.x + half,
		                   (int)(PADDLE_Y - PADDLE_H / 2.0f) - 2, (int)(PADDLE_Y + PADDLE_H / 2.0f) + 2 };
		dirty_flush_from_layer(brick_layer, (int)SCOREBAR_H, paddle);
	} else {
		dirty_flush();
	}
	pd->sprite->updateAndDrawSprites();
	bench_mark(BENCH_SPRITES);
	blit_begin();
	// The score bar: redrawn when it changed or the sprites repainted its rows.
	if (bar_direct && !bar_covered(game) && (bar_dirty || dirty_flushed_above((int)SCOREBAR_H))) {
		bench_timer_start(BENCH_T_SCOREBAR);
		draw_scorebar_direct();
		bench_timer_stop(BENCH_T_SCOREBAR);
		bar_dirty = false;
	}
	render_overlay(game);
	blit_end();
	bench_mark(BENCH_OVERLAY);
}
