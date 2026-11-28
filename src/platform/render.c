#include "platform/render.h"

#include <string.h>

#include "platform/pd.h"

enum {
	Z_BALL = 20,
	Z_PADDLE = 10,
	Z_SCOREBAR = 30,
};

static LCDSprite* paddle_sprite;
static LCDSprite* ball_sprites[MAX_BALLS];
static LCDSprite* scorebar_sprite;

// Last values sent to each sprite, so sprites are only touched when something changed.
static float last_paddle_x = -1.0f;
static float last_ball_x[MAX_BALLS];
static float last_ball_y[MAX_BALLS];
static bool last_ball_visible[MAX_BALLS];

static Settings shown_settings;
static Settings shown_menu;
static GameState shown_state;
static bool scorebar_initialised = false;

static const char* const SENS_NAMES[] = { "Low", "Mid", "High" };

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

static void draw_text(const char* text, int x, int y)
{
	pd->graphics->drawText(text, strlen(text), kASCIIEncoding, x, y);
}

static void draw_scorebar(LCDSprite* sprite, PDRect bounds, PDRect drawrect)
{
	(void)sprite;
	(void)drawrect;

	int x = (int)bounds.x;
	int y = (int)bounds.y;

	// Active setting, plus "> new" when the menu holds a change for the next serve.
	draw_text("Sens", x + 4, y);
	draw_text(SENS_NAMES[shown_settings.sensitivity % 3], x + 44, y);
	if (shown_menu.sensitivity != shown_settings.sensitivity) {
		draw_text(">", x + 80, y);
		draw_text(SENS_NAMES[shown_menu.sensitivity % 3], x + 92, y);
	}
	if (shown_state == STATE_SERVE)
		draw_text("A = launch", x + 200, y);

	pd->graphics->fillRect(x, y + (int)SCOREBAR_H - 1, (int)SCREEN_W, 1, kColorBlack);
}

static LCDSprite* make_sprite(LCDBitmap* image, int z)
{
	LCDSprite* sprite = pd->sprite->newSprite();
	pd->sprite->setImage(sprite, image, kBitmapUnflipped);
	pd->sprite->setZIndex(sprite, (int16_t)z);
	pd->sprite->addSprite(sprite);
	return sprite;
}

void render_init(void)
{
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

	scorebar_sprite = pd->sprite->newSprite();
	pd->sprite->setSize(scorebar_sprite, SCREEN_W, SCOREBAR_H);
	pd->sprite->moveTo(scorebar_sprite, SCREEN_W / 2.0f, SCOREBAR_H / 2.0f);
	pd->sprite->setDrawFunction(scorebar_sprite, draw_scorebar);
	pd->sprite->setZIndex(scorebar_sprite, Z_SCOREBAR);
	pd->sprite->addSprite(scorebar_sprite);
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

	if (!scorebar_initialised ||
	    game->settings.sensitivity != shown_settings.sensitivity ||
	    game->menu_settings.sensitivity != shown_menu.sensitivity ||
	    game->state != shown_state) {
		shown_settings = game->settings;
		shown_menu = game->menu_settings;
		shown_state = game->state;
		scorebar_initialised = true;
		pd->sprite->markDirty(scorebar_sprite);
	}

	pd->sprite->updateAndDrawSprites();
}
