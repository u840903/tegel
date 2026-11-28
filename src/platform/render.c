#include "platform/render.h"

#include <string.h>

#include "core/physics.h"
#include "platform/pd.h"

enum {
	Z_BRICK = 5,
	Z_PADDLE = 10,
	Z_BALL = 20,
	Z_SCOREBAR = 30,
	Z_SCREEN = 40,
};

static LCDFont* font;

static LCDSprite* paddle_sprite;
static LCDSprite* ball_sprites[MAX_BALLS];
static LCDSprite* brick_sprites[BRICK_ROWS][BRICK_COLS];
static LCDSprite* scorebar_sprite;
static LCDSprite* screen_sprite;

static LCDBitmap* brick_bitmap;
static LCDBitmap* capsule_brick_bitmap;

// Last values sent to each sprite, so sprites are only touched when something changed.
static float last_paddle_x = -1.0f;
static float last_ball_x[MAX_BALLS];
static float last_ball_y[MAX_BALLS];
static bool last_ball_visible[MAX_BALLS];
static bool last_brick_visible[BRICK_ROWS][BRICK_COLS];
static bool last_brick_capsule[BRICK_ROWS][BRICK_COLS];

// What the score bar and the state screen currently show.
static int shown_score = -1;
static int shown_lives = -1;
static int shown_high = -1;
static GameState shown_state = STATE_TITLE;
static bool shown_new_high = false;
static bool screen_initialised = false;

// ---- text helpers -----------------------------------------------------------

// Write a non-negative integer into buf (at least 12 bytes). No allocation.
static const char* int_to_text(int value, char* buf)
{
	char tmp[12];
	int n = 0;
	if (value < 0)
		value = 0;
	do {
		tmp[n++] = (char)('0' + value % 10);
		value /= 10;
	} while (value > 0 && n < 11);
	for (int i = 0; i < n; i++)
		buf[i] = tmp[n - 1 - i];
	buf[n] = '\0';
	return buf;
}

static void draw_text(const char* text, int x, int y)
{
	pd->graphics->drawText(text, strlen(text), kASCIIEncoding, x, y);
}

static int text_width(const char* text)
{
	return pd->graphics->getTextWidth(font, text, strlen(text), kASCIIEncoding, 0);
}

static void draw_text_centered(const char* text, int center_x, int y)
{
	draw_text(text, center_x - text_width(text) / 2, y);
}

// ---- placeholder bitmaps ----------------------------------------------------

static LCDBitmap* make_rect_bitmap(int w, int h)
{
	return pd->graphics->newBitmap(w, h, kColorBlack);
}

static LCDBitmap* make_ball_bitmap(void)
{
	int size = (int)(BALL_R * 2.0f) + 1;
	LCDBitmap* bitmap = pd->graphics->newBitmap(size, size, kColorClear);
	pd->graphics->pushContext(bitmap);
	pd->graphics->fillEllipse(0, 0, size, size, 0.0f, 360.0f, kColorBlack);
	pd->graphics->popContext();
	return bitmap;
}

// A brick with a 1 px white gap on the right and bottom so neighbours stay apart.
static LCDBitmap* make_brick_bitmap(bool capsule)
{
	int w = (int)BRICK_W;
	int h = (int)BRICK_H;
	LCDBitmap* bitmap = pd->graphics->newBitmap(w, h, kColorClear);
	pd->graphics->pushContext(bitmap);
	if (capsule) {
		pd->graphics->drawRect(0, 0, w - 1, h - 1, kColorBlack);
		pd->graphics->fillRect(w / 2 - 3, h / 2 - 2, 5, 3, kColorBlack);
	} else {
		pd->graphics->fillRect(0, 0, w - 1, h - 1, kColorBlack);
	}
	pd->graphics->popContext();
	return bitmap;
}

// ---- score bar --------------------------------------------------------------

static void draw_scorebar(LCDSprite* sprite, PDRect bounds, PDRect drawrect)
{
	(void)sprite;
	(void)drawrect;

	int x = (int)bounds.x;
	int y = (int)bounds.y;
	char buf[12];

	draw_text("Score", x + 4, y);
	draw_text(int_to_text(shown_score, buf), x + 56, y);
	draw_text("Lives", x + 140, y);
	draw_text(int_to_text(shown_lives, buf), x + 188, y);
	draw_text("Best", x + 230, y);
	draw_text(int_to_text(shown_high, buf), x + 272, y);

	pd->graphics->fillRect(x, y + (int)SCOREBAR_H - 1, (int)SCREEN_W, 1, kColorBlack);
}

// ---- state screens ----------------------------------------------------------

static bool state_has_screen(GameState state)
{
	return state != STATE_SERVE && state != STATE_PLAY;
}

// A white box with a border and up to three centred lines.
static void draw_box(const char* line1, const char* line2, const char* line3)
{
	int w = 240;
	int h = 76;
	int x = ((int)SCREEN_W - w) / 2;
	int y = ((int)SCREEN_H - h) / 2 + 8;
	int cx = (int)SCREEN_W / 2;

	pd->graphics->fillRect(x, y, w, h, kColorWhite);
	pd->graphics->drawRect(x, y, w, h, kColorBlack);
	pd->graphics->drawRect(x + 2, y + 2, w - 4, h - 4, kColorBlack);
	if (line1) draw_text_centered(line1, cx, y + 8);
	if (line2) draw_text_centered(line2, cx, y + 30);
	if (line3) draw_text_centered(line3, cx, y + 52);
}

static void draw_screen(LCDSprite* sprite, PDRect bounds, PDRect drawrect)
{
	(void)sprite;
	(void)bounds;
	(void)drawrect;

	char buf[12];
	char score_line[24];
	strcpy(score_line, "Score ");
	strcat(score_line, int_to_text(shown_score, buf));

	switch (shown_state) {
	case STATE_TITLE: {
		int cx = (int)SCREEN_W / 2;
		char best_line[24];
		strcpy(best_line, "Best ");
		strcat(best_line, int_to_text(shown_high, buf));
		pd->graphics->fillRect(0, 0, (int)SCREEN_W, (int)SCREEN_H, kColorWhite);
		draw_text_centered("T E G E L", cx, 70);
		draw_text_centered("Press A to start", cx, 130);
		draw_text_centered(best_line, cx, 170);
		break;
	}
	case STATE_PAUSED:
		draw_box("Paused", "Undock the crank", "to continue");
		break;
	case STATE_LIFE_LOST:
		draw_box("Ball lost", NULL, NULL);
		break;
	case STATE_LEVEL_CLEAR:
		draw_box("Level clear!", NULL, NULL);
		break;
	case STATE_GAME_OVER:
		draw_box("Game over", shown_new_high ? "New high score!" : score_line, "Press A");
		break;
	case STATE_WIN:
		draw_box("You win!", shown_new_high ? "New high score!" : score_line, "Press A");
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

	// Dirty areas in the sprite system are cleared to white.
	pd->graphics->setBackgroundColor(kColorWhite);

	paddle_sprite = make_sprite(make_rect_bitmap((int)PADDLE_W, (int)PADDLE_H), Z_PADDLE);

	LCDBitmap* ball_bitmap = make_ball_bitmap();
	for (int i = 0; i < MAX_BALLS; i++) {
		ball_sprites[i] = make_sprite(ball_bitmap, Z_BALL);
		pd->sprite->setVisible(ball_sprites[i], 0);
		last_ball_visible[i] = false;
		last_ball_x[i] = -1.0f;
		last_ball_y[i] = -1.0f;
	}

	brick_bitmap = make_brick_bitmap(false);
	capsule_brick_bitmap = make_brick_bitmap(true);
	for (int row = 0; row < BRICK_ROWS; row++) {
		for (int col = 0; col < BRICK_COLS; col++) {
			LCDSprite* s = make_sprite(brick_bitmap, Z_BRICK);
			pd->sprite->moveTo(s, brick_center_x(col), brick_center_y(row));
			pd->sprite->setVisible(s, 0);
			brick_sprites[row][col] = s;
			last_brick_visible[row][col] = false;
			last_brick_capsule[row][col] = false;
		}
	}

	scorebar_sprite = make_draw_sprite(SCREEN_W, SCOREBAR_H, draw_scorebar, Z_SCOREBAR);
	screen_sprite = make_draw_sprite(SCREEN_W, SCREEN_H, draw_screen, Z_SCREEN);
}

static void sync_bricks(const Game* game)
{
	for (int row = 0; row < BRICK_ROWS; row++) {
		for (int col = 0; col < BRICK_COLS; col++) {
			const Brick* brick = &game->bricks[row][col];
			if (brick->alive && brick->drops_capsule != last_brick_capsule[row][col]) {
				pd->sprite->setImage(brick_sprites[row][col],
				                     brick->drops_capsule ? capsule_brick_bitmap : brick_bitmap,
				                     kBitmapUnflipped);
				last_brick_capsule[row][col] = brick->drops_capsule;
			}
			if (brick->alive != last_brick_visible[row][col]) {
				pd->sprite->setVisible(brick_sprites[row][col], brick->alive ? 1 : 0);
				last_brick_visible[row][col] = brick->alive;
			}
		}
	}
}

void render_sync(const Game* game)
{
	if (game->paddle.x != last_paddle_x) {
		pd->sprite->moveTo(paddle_sprite, game->paddle.x, PADDLE_Y);
		last_paddle_x = game->paddle.x;
	}

	for (int i = 0; i < MAX_BALLS; i++) {
		bool visible = i < game->ball_count;
		if (visible != last_ball_visible[i]) {
			pd->sprite->setVisible(ball_sprites[i], visible ? 1 : 0);
			last_ball_visible[i] = visible;
		}
		if (visible && (game->balls[i].x != last_ball_x[i] || game->balls[i].y != last_ball_y[i])) {
			pd->sprite->moveTo(ball_sprites[i], game->balls[i].x, game->balls[i].y);
			last_ball_x[i] = game->balls[i].x;
			last_ball_y[i] = game->balls[i].y;
		}
	}

	sync_bricks(game);

	if (game->score != shown_score || game->lives != shown_lives || game->high_score != shown_high) {
		shown_score = game->score;
		shown_lives = game->lives;
		shown_high = game->high_score;
		pd->sprite->markDirty(scorebar_sprite);
		if (state_has_screen(game->state))
			pd->sprite->markDirty(screen_sprite);
	}

	if (!screen_initialised || game->state != shown_state || game->new_high_score != shown_new_high) {
		shown_state = game->state;
		shown_new_high = game->new_high_score;
		screen_initialised = true;
		pd->sprite->setVisible(screen_sprite, state_has_screen(game->state) ? 1 : 0);
		pd->sprite->markDirty(screen_sprite);
	}

	pd->sprite->updateAndDrawSprites();
}
