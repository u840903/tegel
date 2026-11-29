#include "platform/fx.h"

#include "platform/blit.h"

#include "core/physics.h"
#include "platform/art.h"
#include "platform/pd.h"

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
	int group;           // the burst it came from: one dirty rect per burst
} Particle;

static Particle particles[MAX_PARTICLES];
static LCDBitmap* particle_chips[3];      // the particle art frames; NULL = plain squares
enum { PARTICLE_FRAMES = 3, PARTICLE_ART_SIZE = 4 };
static int next_particle;          // reuse the oldest slot when the pool is full

// Each burst gets one of 16 group ids, used in turn. If more than 16 bursts
// are in flight, two share an id and their dirty rect covers both: still
// correct, just a larger area.
enum { PARTICLE_GROUPS = 16 };
static int next_group;

static uint8_t brick_flash[BRICK_ROWS][BRICK_COLS];
static int squash_timer;
static int shake_timer;
static bool offset_set;
static int invert_timer;
static bool inverted;
// The finale's explosion: its shockwave ring and its strong, fading shake.
static int ring_timer;
static float ring_x, ring_y;
static int finale_shake_timer;

// Trail: each ball's recent positions, newest first. Entry 0 is where the
// ball is now, so the trail shows entries 1..FX_TRAIL_LEN. The dots are drawn
// straight onto the frame like the particles (36 trail and ball sprites
// dropped most frames on the device with 9 balls).
#define TRAIL_HISTORY (FX_TRAIL_LEN + 1)
static float trail_x[MAX_BALLS][TRAIL_HISTORY];
static float trail_y[MAX_BALLS][TRAIL_HISTORY];
static int trail_count[MAX_BALLS];
static const int TRAIL_SIZES[FX_TRAIL_LEN] = { 5, 4, 3 };   // older positions are smaller
static LCDBitmap* trail_dots[FX_TRAIL_LEN];
// The same images for the blitter (blit.h): far cheaper per draw on the device.
static Blit trail_blits[FX_TRAIL_LEN];
static Blit chip_blits[PARTICLE_FRAMES];
static bool chips_blit;   // the particle art loaded into chip_blits
static Blit square_blits[4];   // fallback particles: 0..3 px squares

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
	pd->graphics->fillEllipse(0, 0, size, size, 0.0f, 360.0f, color);   // round, to match the ball
	pd->graphics->popContext();
	return bitmap;
}

void fx_init(void)
{
	LCDBitmapTable* chips = art_load_table("images/particle", PARTICLE_FRAMES);
	for (int i = 0; i < PARTICLE_FRAMES; i++)
		particle_chips[i] = chips != NULL ? pd->graphics->getTableBitmap(chips, i) : NULL;
	for (int i = 0; i < MAX_PARTICLES; i++)
		particles[i].size = (i % 2) ? 3 : 2;

	for (int t = 0; t < FX_TRAIL_LEN; t++) {
		trail_dots[t] = make_dot(TRAIL_SIZES[t], (LCDColor)GREY);
		blit_from_bitmap(trail_dots[t], &trail_blits[t]);
	}
	chips_blit = chips != NULL;
	for (int i = 0; i < PARTICLE_FRAMES && chips_blit; i++)
		chips_blit = blit_from_bitmap(particle_chips[i], &chip_blits[i]);
	for (int s = 0; s < 4; s++)
		square_blits[s] = blit_rect(s, s);
}

// ---- particles --------------------------------------------------------------

static void spawn_particle(float x, float y, int group)
{
	Particle* p = &particles[next_particle];
	next_particle = (next_particle + 1) % MAX_PARTICLES;
	p->active = true;
	p->group = group;
	p->x = x + rng_range(-BRICK_W / 3.0f, BRICK_W / 3.0f);
	p->y = y + rng_range(-BRICK_H / 3.0f, BRICK_H / 3.0f);
	p->vx = rng_range(-2.0f, 2.0f);
	p->vy = rng_range(-2.5f, 0.5f);
	p->life = FX_PARTICLE_LIFE - (int)(rng_next() % 5u);
}

// A broken brick's particle count: FX_PARTICLES_MIN..FX_PARTICLES_MAX.
static int brick_particles(void)
{
	return FX_PARTICLES_MIN + (int)(rng_next() % (uint32_t)(FX_PARTICLES_MAX - FX_PARTICLES_MIN + 1));
}

static void burst(float x, float y, int n)
{
	int group = next_group;
	next_group = (next_group + 1) % PARTICLE_GROUPS;
	for (int i = 0; i < n; i++)
		spawn_particle(x, y, group);
}

// A firework: particles flying out in every direction from (x, y).
static void firework(float x, float y)
{
	int group = next_group;
	next_group = (next_group + 1) % PARTICLE_GROUPS;
	for (int i = 0; i < FX_FIREWORK_PARTICLES; i++) {
		Particle* p = &particles[next_particle];
		next_particle = (next_particle + 1) % MAX_PARTICLES;
		p->active = true;
		p->group = group;
		p->x = x;
		p->y = y;
		p->vx = rng_range(-3.0f, 3.0f);
		p->vy = rng_range(-3.5f, 1.5f);
		p->size = 2;
		p->life = FX_PARTICLE_LIFE + 5 - (int)(rng_next() % 6u);
	}
}

// Title sparks: a few chips thrown off the impact, up and down.
static void sparks(float x, float y)
{
	int group = next_group;
	next_group = (next_group + 1) % PARTICLE_GROUPS;
	for (int i = 0; i < 3; i++) {
		Particle* p = &particles[next_particle];
		next_particle = (next_particle + 1) % MAX_PARTICLES;
		p->active = true;
		p->group = group;
		// From the top or bottom edge of the comet's head, outward, so the
		// white chips fly over the dark background, not the white head.
		float side = (rng_next() & 1u) ? 1.0f : -1.0f;
		p->x = x + rng_range(-14.0f, 4.0f);
		p->y = y + side * rng_range(18.0f, 26.0f);
		p->vx = rng_range(-2.0f, 1.0f);
		p->vy = side * rng_range(0.8f, 2.5f);
		p->size = 2;
		p->life = FX_PARTICLE_LIFE - (int)(rng_next() % 6u);
	}
}

// Where the YOU WIN fireworks go off, in turn: around the banner and the text.
static const float FIREWORK_SPOTS[][2] = {
	{ 70.0f, 50.0f }, { 330.0f, 60.0f }, { 200.0f, 30.0f }, { 110.0f, 150.0f },
	{ 300.0f, 165.0f }, { 50.0f, 110.0f }, { 350.0f, 120.0f }, { 200.0f, 200.0f },
};
#define FIREWORK_SPOT_COUNT ((int)(sizeof(FIREWORK_SPOTS) / sizeof(FIREWORK_SPOTS[0])))

// The finale's explosion at the last brick: a big, fast, long-lived burst.
static void finale_burst(float x, float y)
{
	int group = next_group;
	next_group = (next_group + 1) % PARTICLE_GROUPS;
	for (int i = 0; i < FX_FINALE_PARTICLES; i++) {
		Particle* p = &particles[next_particle];
		next_particle = (next_particle + 1) % MAX_PARTICLES;
		p->active = true;
		p->group = group;
		p->x = x + rng_range(-BRICK_W / 2.0f, BRICK_W / 2.0f);
		p->y = y + rng_range(-BRICK_H / 2.0f, BRICK_H / 2.0f);
		p->vx = rng_range(-5.0f, 5.0f);
		p->vy = rng_range(-5.0f, 3.0f);
		p->size = 3;
		p->life = FX_PARTICLE_LIFE * 2 - (int)(rng_next() % 10u);
	}
}

// scale: 1 normally, 1 - slow in the finale's slow motion.
static void update_particles(bool stress, float scale)
{
	int active = 0;
	for (int i = 0; i < MAX_PARTICLES; i++) {
		Particle* p = &particles[i];
		if (!p->active)
			continue;
		p->x += p->vx * scale;
		p->y += p->vy * scale;
		p->vy += FX_PARTICLE_GRAVITY * scale;
		if (--p->life <= 0)
			p->active = false;
		else
			active++;
	}
	// Stress: keep the pool nearly full with whole bursts, as real play makes them.
	while (stress && active <= MAX_PARTICLES - FX_PARTICLES_MAX) {
		int col = (int)(rng_next() % BRICK_COLS);
		int row = (int)(rng_next() % BRICK_ROWS);
		burst(brick_center_x(col), brick_center_y(row), brick_particles());
		active += FX_PARTICLES_MIN;   // at least this many were added
	}
}

// Particles are drawn straight onto the frame after the sprites. Each burst's
// area is marked dirty once, so the sprite system repaints about one rect per
// broken brick next frame instead of one per particle.
void fx_draw_particles(void)
{
	LCDRect area[PARTICLE_GROUPS];
	for (int g = 0; g < PARTICLE_GROUPS; g++)
		area[g] = (LCDRect){ 0, 0, 0, 0 };   // empty: right == left

	for (int i = 0; i < MAX_PARTICLES; i++) {
		const Particle* p = &particles[i];
		if (!p->active)
			continue;
		int x = (int)p->x;
		int y = (int)p->y;
		int size = p->size < 0 ? 0 : (p->size > 3 ? 3 : p->size);
		if (chips_blit) {
			size = PARTICLE_ART_SIZE;
			blit_draw(&chip_blits[i % PARTICLE_FRAMES], x, y);
		} else {
			blit_draw(&square_blits[size], x, y);
		}
		LCDRect* a = &area[p->group];
		if (a->right == a->left) {
			*a = (LCDRect){ x, x + size, y, y + size };
		} else {
			if (x < a->left) a->left = x;
			if (x + size > a->right) a->right = x + size;
			if (y < a->top) a->top = y;
			if (y + size > a->bottom) a->bottom = y + size;
		}
	}

	for (int g = 0; g < PARTICLE_GROUPS; g++)
		if (area[g].right != area[g].left)
			dirty_add(area[g]);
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
	}
}

LCDRect fx_draw_trail(int ball, LCDRect area)
{
	for (int t = 0; t + 1 < trail_count[ball] && t < FX_TRAIL_LEN; t++) {
		int size = TRAIL_SIZES[t];
		int x = (int)trail_x[ball][t + 1] - size / 2;
		int y = (int)trail_y[ball][t + 1] - size / 2;
		blit_draw(&trail_blits[t], x, y);
		if (x < area.left) area.left = x;
		if (x + size > area.right) area.right = x + size;
		if (y < area.top) area.top = y;
		if (y + size > area.bottom) area.bottom = y + size;
	}
	return area;
}

// ---- frame ------------------------------------------------------------------

// Capsule banner: the last caught kind, shown for FX_BANNER_FRAMES.
static int banner_kind;
static int banner_timer;

bool fx_banner(int* kind, int* elapsed)
{
	if (banner_timer <= 0)
		return false;
	*kind = banner_kind;
	*elapsed = FX_BANNER_FRAMES - banner_timer;
	return true;
}

static const int SHAKE_DX[FX_SHAKE_FRAMES] = { FX_SHAKE_PX, -FX_SHAKE_PX, FX_SHAKE_PX / 2, -FX_SHAKE_PX / 2 };
static const int SHAKE_DY[FX_SHAKE_FRAMES] = { -FX_SHAKE_PX / 2, FX_SHAKE_PX, -FX_SHAKE_PX, FX_SHAKE_PX / 2 };

void fx_frame(const Game* game, const EventList* events)
{
	bool frozen = game->state == STATE_PAUSED;

	// Title: sparks keep flying off where the comet hits the bricks.
	if (game->state == STATE_TITLE && game->state_timer % TITLE_SPARK_EVERY == 0)
		sparks(TITLE_IMPACT_X, TITLE_IMPACT_Y);

	// YOU WIN: fireworks on a steady beat (sfx.c pops on the same frames).
	if (game->state == STATE_WIN && game->state_timer % WIN_FIREWORK_EVERY == 0) {
		int spot = game->state_timer / WIN_FIREWORK_EVERY % FIREWORK_SPOT_COUNT;
		firework(FIREWORK_SPOTS[spot][0], FIREWORK_SPOTS[spot][1]);
	}

	// 1. Advance running effects.
	if (!frozen) {
		for (int r = 0; r < BRICK_ROWS; r++)
			for (int c = 0; c < BRICK_COLS; c++)
				if (brick_flash[r][c] > 0)
					brick_flash[r][c]--;
		if (squash_timer > 0)
			squash_timer--;
		if (banner_timer > 0)
			banner_timer--;
		update_particles(game->settings.stress && game->state == STATE_PLAY, 1.0f - game->slow);
		if (ring_timer > 0)
			ring_timer--;
	}

	// 2. Start new effects from this frame's events.
	bool reduce_flashing = pd->system->getReduceFlashing() != 0;
	for (int i = 0; i < events->count; i++) {
		const Event* e = &events->items[i];
		switch (e->type) {
		case EVENT_BRICK_BROKEN: {
			int row, col;
			if (brick_at(e->x, e->y, &row, &col))
				brick_flash[row][col] = FX_FLASH_FRAMES;
			burst(e->x, e->y, brick_particles());
			if (!reduce_flashing)
				shake_timer = FX_SHAKE_FRAMES;
			break;
		}
		case EVENT_EXPLOSION: {
			// Flash exactly the cells that broke (bit EXPLOSION_BIT(dr, dc)); a
			// bigger explosion (stacked fire) throws more particles.
			int row, col, reach = 1;
			if (brick_at(e->x, e->y, &row, &col))
				for (int dr = -EXPLOSION_REACH; dr <= EXPLOSION_REACH; dr++)
					for (int dc = -EXPLOSION_REACH; dc <= EXPLOSION_REACH; dc++) {
						int r = row + dr, c = col + dc;
						if (!(e->data & ((uint64_t)1 << EXPLOSION_BIT(dr, dc))))
							continue;
						if (dr * dr > reach * reach) reach = dr < 0 ? -dr : dr;
						if (dc * dc > reach * reach) reach = dc < 0 ? -dc : dc;
						if (r >= 0 && r < BRICK_ROWS && c >= 0 && c < BRICK_COLS)
							brick_flash[r][c] = FX_FLASH_FRAMES;
					}
			burst(e->x, e->y, FX_EXPLOSION_PARTICLES + 8 * (reach - 1));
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
			if (e->data > POWER_NONE && e->data < POWER_KIND_COUNT) {
				banner_kind = e->data;
				banner_timer = FX_BANNER_FRAMES;
			}
			break;
		case EVENT_GAME_ENDED:
			break;
		}
	}

	// The finale: the last brick broke on LEVEL CLEAR's first frame. The camera
	// had the brick in the centre, so the explosion goes off in the centre of
	// the playfield (the author's choice), behind the LEVEL CLEAR banner.
	if (game->state == STATE_LEVEL_CLEAR && game->finale_hit && game->state_timer == 0) {
		ring_x = SCREEN_W / 2.0f;
		ring_y = (WALL_TOP + SCREEN_H) / 2.0f;
		finale_burst(ring_x, ring_y);
		ring_timer = FX_RING_FRAMES;
		if (!reduce_flashing) {
			finale_shake_timer = FX_FINALE_SHAKE_FRAMES;
			invert_timer = FX_INVERT_FRAMES + 1;
		}
	}

	// 3. Whole-screen effects. The finale's shake: strong, fading, left-right-up-down.
	if (finale_shake_timer > 0 && !frozen) {
		int amp = FX_FINALE_SHAKE_PX * finale_shake_timer / FX_FINALE_SHAKE_FRAMES;
		int k = finale_shake_timer % 4;
		pd->display->setOffset(k == 0 ? amp : (k == 2 ? -amp : 0), k == 1 ? amp : (k == 3 ? -amp : 0));
		offset_set = true;
		finale_shake_timer--;
	} else if (shake_timer > 0 && !frozen) {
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

	// 4. Trail positions. (Trails and particles are drawn by fx_draw_*.)
	if (!frozen)
		update_trail(game);
}

bool fx_brick_flashing(int row, int col)
{
	return brick_flash[row][col] > 0;
}

int fx_paddle_squash_frame(void)
{
	return squash_timer > 0 ? FX_SQUASH_FRAMES - squash_timer : -1;
}

bool fx_finale_ring(float* x, float* y, float* radius, int* width)
{
	if (ring_timer <= 0)
		return false;
	float t = 1.0f - (float)ring_timer / (float)FX_RING_FRAMES;   // 0 .. 1
	*x = ring_x;
	*y = ring_y;
	*radius = 6.0f + 70.0f * t;
	*width = 1 + (int)(4.0f * (1.0f - t));
	return true;
}

void fx_draw_particles_camera(float cx, float cy, float zoom, float screen_cx, float screen_cy)
{
	for (int i = 0; i < MAX_PARTICLES; i++) {
		const Particle* p = &particles[i];
		if (!p->active)
			continue;
		int x = (int)((p->x - cx) * zoom + screen_cx);
		int y = (int)((p->y - cy) * zoom + screen_cy);
		LCDBitmap* chip = particle_chips[i % PARTICLE_FRAMES];
		if (chip != NULL)
			pd->graphics->drawScaledBitmap(chip, x, y, zoom, zoom);
		else {
			int size = (int)((float)(p->size > 0 ? p->size : 2) * zoom);
			pd->graphics->fillRect(x, y, size, size, kColorWhite);
		}
	}
}
