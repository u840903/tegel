#include "platform/fx.h"

#include "core/physics.h"
#include "platform/pd.h"

enum {
	Z_TRAIL = 15,      // between the paddle (10) and the balls (20)
};

// ---- random numbers (effects only; the core never uses these) ---------------

static uint32_t rng_state = 0x9E3779B9u;

static uint32_t rng_next(void)
{
	uint32_t x = rng_state;
	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	rng_state = x;
	return x;
}

// A float in [lo, hi).
static float rng_range(float lo, float hi)
{
	float unit = (float)(rng_next() & 0xFFFFu) / 65536.0f;
	return lo + unit * (hi - lo);
}

// ---- state ------------------------------------------------------------------

typedef struct {
	bool active;
	float x, y, vx, vy;
	int life;            // frames left
	int size;            // 2 or 3 px
} Particle;

static Particle particles[MAX_PARTICLES];
static int next_particle;          // reuse the oldest slot when the pool is full

static uint8_t brick_flash[BRICK_ROWS][BRICK_COLS];
static int squash_timer;
static int shake_timer;
static bool offset_set;
static int invert_timer;
static bool inverted;

// Trail: each ball's recent positions, newest first. Entry 0 is where the
// ball is now, so the trail sprites show entries 1..FX_TRAIL_LEN.
#define TRAIL_HISTORY (FX_TRAIL_LEN + 1)
static float trail_x[MAX_BALLS][TRAIL_HISTORY];
static float trail_y[MAX_BALLS][TRAIL_HISTORY];
static int trail_count[MAX_BALLS];
static LCDSprite* trail_sprites[MAX_BALLS][FX_TRAIL_LEN];
static bool trail_visible[MAX_BALLS][FX_TRAIL_LEN];

// ---- bitmaps ----------------------------------------------------------------

// 50% grey checkerboard.
static LCDPattern GREY = {
	0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55,
	0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
};

static LCDBitmap* make_dot(int size, LCDColor color)
{
	LCDBitmap* bitmap = pd->graphics->newBitmap(size, size, kColorClear);
	pd->graphics->pushContext(bitmap);
	pd->graphics->fillEllipse(0, 0, size, size, 0.0f, 360.0f, color);
	pd->graphics->popContext();
	return bitmap;
}

void fx_init(void)
{
	for (int i = 0; i < MAX_PARTICLES; i++)
		particles[i].size = (i % 2) ? 3 : 2;

	// Older trail positions are smaller.
	static const int SIZES[FX_TRAIL_LEN] = { 5, 4, 3 };
	for (int t = 0; t < FX_TRAIL_LEN; t++) {
		LCDBitmap* dot = make_dot(SIZES[t], (LCDColor)GREY);
		for (int b = 0; b < MAX_BALLS; b++) {
			LCDSprite* s = pd->sprite->newSprite();
			pd->sprite->setImage(s, dot, kBitmapUnflipped);
			pd->sprite->setZIndex(s, Z_TRAIL);
			pd->sprite->setVisible(s, 0);
			pd->sprite->addSprite(s);
			trail_sprites[b][t] = s;
		}
	}
}

// ---- particles --------------------------------------------------------------

static void spawn_particle(float x, float y)
{
	Particle* p = &particles[next_particle];
	next_particle = (next_particle + 1) % MAX_PARTICLES;
	p->active = true;
	p->x = x + rng_range(-BRICK_W / 3.0f, BRICK_W / 3.0f);
	p->y = y + rng_range(-BRICK_H / 3.0f, BRICK_H / 3.0f);
	p->vx = rng_range(-2.0f, 2.0f);
	p->vy = rng_range(-2.5f, 0.5f);
	p->life = FX_PARTICLE_LIFE - (int)(rng_next() % 5u);
}

static void burst(float x, float y)
{
	int n = FX_PARTICLES_MIN + (int)(rng_next() % (uint32_t)(FX_PARTICLES_MAX - FX_PARTICLES_MIN + 1));
	for (int i = 0; i < n; i++)
		spawn_particle(x, y);
}

static void update_particles(bool stress)
{
	for (int i = 0; i < MAX_PARTICLES; i++) {
		Particle* p = &particles[i];
		if (p->active) {
			p->x += p->vx;
			p->y += p->vy;
			p->vy += FX_PARTICLE_GRAVITY;
			if (--p->life <= 0)
				p->active = false;
		}
		// Stress: keep the whole pool busy.
		if (!p->active && stress) {
			int col = (int)(rng_next() % BRICK_COLS);
			int row = (int)(rng_next() % BRICK_ROWS);
			int saved = next_particle;
			next_particle = i;
			spawn_particle(brick_center_x(col), brick_center_y(row));
			next_particle = saved;
		}
	}
}

// Particles are drawn straight onto the frame after the sprites, and their
// area is marked dirty so the sprite system repaints it next frame.
void fx_draw_particles(void)
{
	for (int i = 0; i < MAX_PARTICLES; i++) {
		const Particle* p = &particles[i];
		if (!p->active)
			continue;
		int x = (int)p->x;
		int y = (int)p->y;
		pd->graphics->fillRect(x, y, p->size, p->size, kColorBlack);
		LCDRect dirty = { x, x + p->size, y, y + p->size };
		pd->sprite->addDirtyRect(dirty);
	}
}

int fx_particle_count(void)
{
	int n = 0;
	for (int i = 0; i < MAX_PARTICLES; i++)
		if (particles[i].active)
			n++;
	return n;
}

// ---- trail ------------------------------------------------------------------

static void update_trail(const Game* game)
{
	for (int b = 0; b < MAX_BALLS; b++) {
		if (b >= game->ball_count || game->state != STATE_PLAY) {
			trail_count[b] = 0;
		} else {
			const Ball* ball = &game->balls[b];
			// A jump (new ball, or balls renumbered) starts a fresh trail.
			if (trail_count[b] > 0) {
				float dx = ball->x - trail_x[b][0];
				float dy = ball->y - trail_y[b][0];
				if (dx * dx + dy * dy > 20.0f * 20.0f)
					trail_count[b] = 0;
			}
			for (int t = TRAIL_HISTORY - 1; t > 0; t--) {
				trail_x[b][t] = trail_x[b][t - 1];
				trail_y[b][t] = trail_y[b][t - 1];
			}
			trail_x[b][0] = ball->x;
			trail_y[b][0] = ball->y;
			if (trail_count[b] < TRAIL_HISTORY)
				trail_count[b]++;
		}

		for (int t = 0; t < FX_TRAIL_LEN; t++) {
			bool visible = t + 1 < trail_count[b];
			if (visible != trail_visible[b][t]) {
				pd->sprite->setVisible(trail_sprites[b][t], visible ? 1 : 0);
				trail_visible[b][t] = visible;
			}
			if (visible)
				pd->sprite->moveTo(trail_sprites[b][t], trail_x[b][t + 1], trail_y[b][t + 1]);
		}
	}
}

// ---- frame ------------------------------------------------------------------

static void brick_cell(float x, float y, int* row, int* col)
{
	*col = (int)((x - BRICK_SIDE) / BRICK_W);
	*row = (int)((y - BRICK_TOP) / BRICK_H);
}

static const int SHAKE_DX[FX_SHAKE_FRAMES] = { FX_SHAKE_PX, -FX_SHAKE_PX, FX_SHAKE_PX / 2, -FX_SHAKE_PX / 2 };
static const int SHAKE_DY[FX_SHAKE_FRAMES] = { -FX_SHAKE_PX / 2, FX_SHAKE_PX, -FX_SHAKE_PX, FX_SHAKE_PX / 2 };

void fx_frame(const Game* game, const EventList* events)
{
	bool frozen = game->state == STATE_PAUSED;

	// 1. Advance running effects.
	if (!frozen) {
		for (int r = 0; r < BRICK_ROWS; r++)
			for (int c = 0; c < BRICK_COLS; c++)
				if (brick_flash[r][c] > 0)
					brick_flash[r][c]--;
		if (squash_timer > 0)
			squash_timer--;
		update_particles(game->settings.stress && game->state == STATE_PLAY);
	}

	// 2. Start new effects from this frame's events.
	bool reduce_flashing = pd->system->getReduceFlashing() != 0;
	for (int i = 0; i < events->count; i++) {
		const Event* e = &events->items[i];
		switch (e->type) {
		case EVENT_BRICK_BROKEN: {
			int row, col;
			brick_cell(e->x, e->y, &row, &col);
			if (row >= 0 && row < BRICK_ROWS && col >= 0 && col < BRICK_COLS)
				brick_flash[row][col] = FX_FLASH_FRAMES;
			burst(e->x, e->y);
			if (!reduce_flashing)
				shake_timer = FX_SHAKE_FRAMES;
			break;
		}
		case EVENT_PADDLE_HIT:
			squash_timer = FX_SQUASH_FRAMES;
			break;
		case EVENT_LIFE_LOST:
			if (!reduce_flashing)
				invert_timer = FX_INVERT_FRAMES;
			break;
		case EVENT_CAPSULE_CAUGHT:
			squash_timer = FX_SQUASH_FRAMES;
			break;
		case EVENT_GAME_ENDED:
			break;
		}
	}

	// 3. Whole-screen effects.
	if (shake_timer > 0 && !frozen) {
		int k = FX_SHAKE_FRAMES - shake_timer;
		pd->display->setOffset(SHAKE_DX[k], SHAKE_DY[k]);
		offset_set = true;
		shake_timer--;
	} else if (offset_set) {
		pd->display->setOffset(0, 0);
		offset_set = false;
	}

	if (invert_timer > 0) {
		if (!inverted)
			pd->display->setInverted(1);
		inverted = true;
		invert_timer--;
	} else if (inverted) {
		pd->display->setInverted(0);
		inverted = false;
	}

	// 4. Trail sprites. (Particles are drawn by fx_draw_particles.)
	if (!frozen)
		update_trail(game);
}

bool fx_brick_flashing(int row, int col)
{
	return brick_flash[row][col] > 0;
}

bool fx_paddle_squashed(void)
{
	return squash_timer > 0;
}
