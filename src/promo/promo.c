#include "promo/promo.h"

#include "core/game.h"
#include "core/level.h"
#include "core/physics.h"
#include "levels/level_list.h"

#define PROMO_LEVEL        2      // Level 3, the Vault
#define PROMO_BROKEN       40     // bricks broken before the scene: sets the ball speed (3.5 px/frame)
#define PROMO_TITLE_FRAMES 75     // the title shows this long before A
#define PROMO_PADDLE_PX    10.0f  // the bot's top paddle speed per frame
#define PROMO_FIRE_EVERY   6      // frames between laser presses
#define PROMO_END_FRAMES   250    // the win screen shows this long, then the take starts over

static unsigned rng;
static unsigned take_seed;
static int frame;          // frames since the title appeared
static int serve_wait;
static float serve_x;
static float aim;
static bool staged;

static float frand(void)
{
	rng = rng * 1103515245u + 12345u;
	return (float)((rng >> 8) & 0xFFFF) / 65535.0f;
}

void promo_reset(unsigned take)
{
	take_seed = take;
	rng = take * 2654435761u + 1u;
	frame = 0;
	staged = false;
	serve_x = SCREEN_W / 2.0f;   // the first serve goes straight up the middle, at the vault's door
	serve_wait = 40;
	aim = 0.0f;
}

static float absf(float v)
{
	return v < 0.0f ? -v : v;
}

// Where a falling object will cross height y, bouncing off the side walls.
static float landing_x(float x, float y, float vx, float vy, float r, float to_y)
{
	if (vy <= 0.0f)
		return x;
	float lo = r, w = SCREEN_W - 2.0f * r;
	float u = x + vx * (to_y - y) / vy - lo;
	float period = 2.0f * w;
	while (u < 0.0f) u += period;
	while (u >= period) u -= period;
	return lo + (u <= w ? u : period - u);
}

// True if a living brick stands anywhere above either laser cannon.
static bool brick_above_a_cannon(const Game* g)
{
	const float dx = PADDLE_W / 2.0f - LASER_INSET;
	for (int side = -1; side <= 1; side += 2) {
		int col = brick_col_at(g->paddle.x + (float)side * dx);
		if (col < 0 || col >= BRICK_COLS)
			continue;
		for (int row = 0; row < BRICK_ROWS; row++)
			if (g->bricks[row][col].alive)
				return true;
	}
	return false;
}

static GameInput bot(const Game* g)
{
	GameInput in = { 0 };
	float target = g->paddle.x;
	const float catch_y = PADDLE_Y - PADDLE_H / 2.0f;

	if (g->state == STATE_TITLE) {
		in.a_pressed = frame == PROMO_TITLE_FRAMES;
	} else if (g->state == STATE_WIN || g->state == STATE_GAME_OVER) {
		in.a_pressed = g->state_timer == PROMO_END_FRAMES;   // then the take plays again
	} else if (g->state == STATE_SERVE) {
		target = serve_x;
		if (--serve_wait <= 0 && absf(g->paddle.x - serve_x) < 1.0f) {
			in.a_pressed = true;
			serve_wait = 30 + (int)(frand() * 30.0f);
			serve_x = 80.0f + frand() * 240.0f;
		}
	} else if (g->state == STATE_PLAY) {
		// Go for whatever reaches the paddle first: a falling ball or a capsule.
		float best_t = 1e9f;
		for (int i = 0; i < g->ball_count; i++) {
			const Ball* b = &g->balls[i];
			if (b->vy <= 0.0f)
				continue;
			float t = (catch_y - BALL_R - b->y) / b->vy;
			if (t < best_t) {
				best_t = t;
				target = landing_x(b->x, b->y, b->vx, b->vy, BALL_R, catch_y - BALL_R) + aim;
			}
		}
		for (int i = 0; i < MAX_CAPSULES; i++) {
			const Capsule* c = &g->capsules[i];
			if (!c->active)
				continue;
			float t = (catch_y - CAPSULE_H / 2.0f - c->y) / CAPSULE_SPEED;
			if (t >= 0.0f && t + 8.0f < best_t) {   // a capsule only when no ball needs the paddle first
				best_t = t;
				target = c->x;
			}
		}
		// Fire the laser like a player would: only with a brick above a cannon.
		if (g->powers.laser_frames > 0 && frame % PROMO_FIRE_EVERY == 0 && brick_above_a_cannon(g))
			in.a_pressed = true;
	}

	float d = target - g->paddle.x;
	if (d > PROMO_PADDLE_PX) d = PROMO_PADDLE_PX;
	if (d < -PROMO_PADDLE_PX) d = -PROMO_PADDLE_PX;
	in.crank_hundredths = (int16_t)(d / SENS_HIGH * 100.0f);
	return in;
}

void promo_frame(Game* game, EventList* events)
{
	GameInput in = bot(game);
	game_step(game, &in, events);
	frame++;

	for (int i = 0; i < events->count; i++)
		if (events->items[i].type == EVENT_PADDLE_HIT)
			aim = (frand() - 0.5f) * 28.0f;   // vary the angles so the ball explores

	if (game->state == STATE_SERVE && !staged) {
		// Stage the scene: straight to the Vault, at a lively speed.
		game->level = PROMO_LEVEL;
		level_load(LEVELS[PROMO_LEVEL], game);
		game->bricks_broken = PROMO_BROKEN;
		staged = true;
	}
	if (game->state == STATE_TITLE && staged)
		promo_reset(take_seed);   // after the win screen: the same take again
}
