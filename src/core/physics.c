#include "core/physics.h"

#include <math.h>

// sin and cos of 0..60 degrees, written out so the core needs no trig.
// Direction = (sin a, -cos a): up is negative y.
const float BOUNCE_DIRS[BOUNCE_DIR_COUNT][2] = {
	{ -0.86602540f, -0.50000000f },  // -60
	{ -0.76604444f, -0.64278761f },  // -50
	{ -0.64278761f, -0.76604444f },  // -40
	{ -0.50000000f, -0.86602540f },  // -30
	{ -0.34202014f, -0.93969262f },  // -20
	{ -0.17364818f, -0.98480775f },  // -10
	{  0.00000000f, -1.00000000f },  //   0
	{  0.17364818f, -0.98480775f },  // +10
	{  0.34202014f, -0.93969262f },  // +20
	{  0.50000000f, -0.86602540f },  // +30
	{  0.64278761f, -0.76604444f },  // +40
	{  0.76604444f, -0.64278761f },  // +50
	{  0.86602540f, -0.50000000f },  // +60
};

static float absf(float v)
{
	return v < 0.0f ? -v : v;
}

static float clampf(float v, float lo, float hi)
{
	return v < lo ? lo : (v > hi ? hi : v);
}

float physics_sensitivity(uint8_t index)
{
	switch (index) {
	case 0: return SENS_LOW;
	case 2: return SENS_HIGH;
	default: return SENS_MID;
	}
}

void paddle_apply_crank(Paddle* paddle, int16_t crank_hundredths, const Settings* settings)
{
	float degrees = (float)crank_hundredths / 100.0f;

	if (CRANK_BOOST && absf(degrees) > BOOST_THRESHOLD_DEG) {
		float extra = (absf(degrees) - BOOST_THRESHOLD_DEG) * BOOST_FACTOR;
		float boosted = BOOST_THRESHOLD_DEG + extra;
		degrees = degrees < 0.0f ? -boosted : boosted;
	}

	paddle->x += degrees * physics_sensitivity(settings->sensitivity);
	paddle->x = clampf(paddle->x, PADDLE_W / 2.0f, SCREEN_W - PADDLE_W / 2.0f);
}

void ball_launch(Ball* ball, float paddle_x, float speed)
{
	ball->x = paddle_x;
	ball->y = PADDLE_Y - PADDLE_H / 2.0f - BALL_R;
	ball->vx = 0.0f;
	ball->vy = -speed;
}

void physics_enforce_min_vy(Ball* ball, float speed)
{
	float min_vy = MIN_VY_RATIO * speed;
	if (absf(ball->vy) >= min_vy)
		return;

	float vy = ball->vy < 0.0f ? -min_vy : min_vy;
	float vx = sqrtf(speed * speed - vy * vy);
	ball->vx = ball->vx < 0.0f ? -vx : vx;
	ball->vy = vy;
}

// cos and sin of 20 degrees, for the multiball split.
#define COS20 0.93969262f
#define SIN20 0.34202014f

static Ball rotated(const Ball* b, float sin_a, float speed)
{
	Ball r = *b;
	r.vx = b->vx * COS20 - b->vy * sin_a;
	r.vy = b->vx * sin_a + b->vy * COS20;
	physics_enforce_min_vy(&r, speed);
	return r;
}

bool game_spawn_multiball(Game* game)
{
	int n = game->ball_count;
	if (n == 0 || n >= MAX_BALLS)
		return false;

	// Split order: highest first. Insertion sort keeps equal heights in index order.
	int order[MAX_BALLS];
	for (int i = 0; i < n; i++) {
		int j = i;
		while (j > 0 && game->balls[i].y < game->balls[order[j - 1]].y) {
			order[j] = order[j - 1];
			j--;
		}
		order[j] = i;
	}

	for (int k = 0; k < n && game->ball_count < MAX_BALLS; k++) {
		Ball original = game->balls[order[k]];
		original.fire = false;   // the copies are plain; only the original keeps its effects
		original.unstoppable = false;
		game->balls[game->ball_count++] = rotated(&original, SIN20, game->speed);
		if (game->ball_count < MAX_BALLS)
			game->balls[game->ball_count++] = rotated(&original, -SIN20, game->speed);
		physics_enforce_min_vy(&game->balls[order[k]], game->speed);
	}
	return true;
}

int capsule_step(Game* game, uint8_t caught[MAX_CAPSULES])
{
	int count = 0;
	for (int i = 0; i < MAX_CAPSULES; i++) {
		Capsule* c = &game->capsules[i];
		if (!c->active)
			continue;
		c->y += CAPSULE_SPEED * (1.0f - game->slow);
		if (rects_overlap(c->x, c->y, CAPSULE_W, CAPSULE_H, game->paddle.x, PADDLE_Y, PADDLE_W, PADDLE_H)) {
			c->active = false;
			if (c->power != POWER_NONE)
				caught[count++] = c->power;
		} else if (c->y - CAPSULE_H / 2.0f > SCREEN_H) {
			c->active = false;
		}
	}
	return count;
}

bool capsule_spawn(Game* game, float x, float y, PowerKind power)
{
	for (int i = 0; i < MAX_CAPSULES; i++) {
		Capsule* c = &game->capsules[i];
		if (!c->active) {
			*c = (Capsule){ true, x, y, (uint8_t)power };
			return true;
		}
	}
	return false;
}

void capsules_clear(Game* game)
{
	for (int i = 0; i < MAX_CAPSULES; i++)
		game->capsules[i].active = false;
}

bool rects_overlap(float ax, float ay, float aw, float ah, float bx, float by, float bw, float bh)
{
	return absf(ax - bx) * 2.0f < aw + bw && absf(ay - by) * 2.0f < ah + bh;
}

bool circle_overlaps_rect(float cx, float cy, float r, float rx, float ry, float rw, float rh)
{
	float nearest_x = clampf(cx, rx - rw / 2.0f, rx + rw / 2.0f);
	float nearest_y = clampf(cy, ry - rh / 2.0f, ry + rh / 2.0f);
	float dx = cx - nearest_x;
	float dy = cy - nearest_y;
	return dx * dx + dy * dy < r * r;
}

static int clampi(int v, int lo, int hi)
{
	return v < lo ? lo : (v > hi ? hi : v);
}

// Break a brick without an event: score, count, and drop its capsule. Explosions
// and laser shots send their own events.
static void break_brick_silent(Game* game, int row, int col)
{
	Brick* brick = &game->bricks[row][col];
	brick->alive = false;
	game->bricks_left--;
	game->bricks_broken++;
	game->score += POINTS_BRICK;

	// A capsule brick always drops a capsule. level_check keeps the number of
	// capsule bricks within MAX_CAPSULES, so a free slot always exists.
	if (brick->power != POWER_NONE)
		capsule_spawn(game, brick_center_x(col), brick_center_y(row), (PowerKind)brick->power);
}

static void break_brick(Game* game, int row, int col, EventList* events)
{
	break_brick_silent(game, row, col);
	events_push(events, EVENT_BRICK_BROKEN, brick_center_x(col), brick_center_y(row));
}

void explode(Game* game, int row, int col, int reach, EventList* events)
{
	if (reach < 1) reach = 1;
	if (reach > EXPLOSION_REACH) reach = EXPLOSION_REACH;
	uint64_t cells = 0;
	for (int dr = -reach; dr <= reach; dr++) {
		for (int dc = -reach; dc <= reach; dc++) {
			int r = row + dr;
			int c = col + dc;
			if (r < 0 || r >= BRICK_ROWS || c < 0 || c >= BRICK_COLS || !game->bricks[r][c].alive)
				continue;
			break_brick_silent(game, r, c);
			cells |= (uint64_t)1 << EXPLOSION_BIT(dr, dc);
		}
	}
	events_push_data(events, EVENT_EXPLOSION, brick_center_x(col), brick_center_y(row), cells);
}

// Check the grid cells the ball overlaps, in row-major order. Every overlapped
// brick breaks (or explodes, for a burning ball). The ball is pushed out of each
// one and reverses at most once per axis per sub-step, unless it has Unstoppable.
static void collide_bricks(Game* game, Ball* ball, bool* flipped_x, bool* flipped_y,
                           EventList* events)
{
	float top = ball->y - BALL_R;
	float bottom = ball->y + BALL_R;
	float grid_bottom = BRICK_TOP + (float)BRICK_ROWS * BRICK_H;
	if (bottom < BRICK_TOP || top > grid_bottom)
		return;

	int row_min = clampi(brick_row_at(top), 0, BRICK_ROWS - 1);
	int row_max = clampi(brick_row_at(bottom), 0, BRICK_ROWS - 1);
	int col_min = clampi(brick_col_at(ball->x - BALL_R), 0, BRICK_COLS - 1);
	int col_max = clampi(brick_col_at(ball->x + BALL_R), 0, BRICK_COLS - 1);

	for (int row = row_min; row <= row_max; row++) {
		for (int col = col_min; col <= col_max; col++) {
			if (!game->bricks[row][col].alive)
				continue;
			float cx = brick_center_x(col);
			float cy = brick_center_y(row);
			if (!circle_overlaps_rect(ball->x, ball->y, BALL_R, cx, cy, BRICK_W, BRICK_H))
				continue;

			if (ball->fire)
				explode(game, row, col, ball->fire, events);
			else
				break_brick(game, row, col, events);
			if (ball->unstoppable)
				continue;   // Unstoppable: no push-out, no change of direction

			// Which side was hit: compare the ball centre with the nearest point on the brick.
			float nearest_x = clampf(ball->x, cx - BRICK_W / 2.0f, cx + BRICK_W / 2.0f);
			float nearest_y = clampf(ball->y, cy - BRICK_H / 2.0f, cy + BRICK_H / 2.0f);
			float dx = ball->x - nearest_x;
			float dy = ball->y - nearest_y;
			if (dx == 0.0f && dy == 0.0f)
				dy = ball->vy > 0.0f ? -1.0f : 1.0f;   // centre inside: treat as a top/bottom hit

			if (absf(dx) > absf(dy)) {
				if (!*flipped_x) {
					ball->vx = dx > 0.0f ? absf(ball->vx) : -absf(ball->vx);
					*flipped_x = true;
				}
				ball->x = dx > 0.0f ? cx + BRICK_W / 2.0f + BALL_R : cx - BRICK_W / 2.0f - BALL_R;
			} else {
				if (!*flipped_y) {
					ball->vy = dy > 0.0f ? absf(ball->vy) : -absf(ball->vy);
					*flipped_y = true;
				}
				ball->y = dy > 0.0f ? cy + BRICK_H / 2.0f + BALL_R : cy - BRICK_H / 2.0f - BALL_R;
			}
		}
	}
}

// Each pair's distance from the paddle's centre, outermost first: the ends,
// then inner pairs spread over the paddle.
static const float CANNON_DX[LASER_MAX_PAIRS][LASER_MAX_PAIRS] = {
	{ PADDLE_W / 2.0f - LASER_INSET },
	{ PADDLE_W / 2.0f - LASER_INSET, 11.0f },
	{ PADDLE_W / 2.0f - LASER_INSET, 13.0f, 5.0f },
};

int laser_cannons(const Game* game, float xs[2 * LASER_MAX_PAIRS])
{
	int pairs = game->powers.laser_pairs;
	if (pairs < 1) pairs = 1;
	if (pairs > LASER_MAX_PAIRS) pairs = LASER_MAX_PAIRS;
	for (int p = 0; p < pairs; p++) {
		xs[2 * p] = game->paddle.x - CANNON_DX[pairs - 1][p];
		xs[2 * p + 1] = game->paddle.x + CANNON_DX[pairs - 1][p];
	}
	return 2 * pairs;
}

bool shots_fire(Game* game)
{
	float xs[2 * LASER_MAX_PAIRS];
	int n = laser_cannons(game, xs);
	int active = 0;
	for (int i = 0; i < MAX_SHOTS; i++)
		active += game->powers.shots[i].active;
	if (active + n > LASER_VOLLEYS * n)
		return false;
	float y = PADDLE_Y - PADDLE_H / 2.0f - (float)CANNON_H - (float)SHOT_H / 2.0f;
	int k = 0;
	for (int i = 0; i < MAX_SHOTS && k < n; i++)
		if (!game->powers.shots[i].active)
			game->powers.shots[i] = (Shot){ true, xs[k++], y };
	return true;
}

void shots_step(Game* game, EventList* events)
{
	for (int i = 0; i < MAX_SHOTS; i++) {
		Shot* shot = &game->powers.shots[i];
		if (!shot->active)
			continue;
		shot->y -= SHOT_SPEED * (1.0f - game->slow);
		float top = shot->y - (float)SHOT_H / 2.0f;
		if (top < WALL_TOP) {
			shot->active = false;
			continue;
		}
		int row, col;
		if (brick_at(shot->x, top, &row, &col) && game->bricks[row][col].alive) {
			break_brick(game, row, col, events);
			shot->active = false;
		}
	}
}

// Take one charge if any is waiting.
static bool take_charge(int* charges)
{
	if (*charges <= 0)
		return false;
	(*charges)--;
	return true;
}

static int substep_count(float speed)
{
	int n = (int)(speed / SUBSTEP_MAX);
	if ((float)n * SUBSTEP_MAX < speed)
		n++;
	return n < 1 ? 1 : n;
}

static void bounce_off_paddle(Ball* ball, const Paddle* paddle, float speed, EventList* events)
{
	// Hit offset across the paddle: -1 at the left end, +1 at the right end.
	float offset = clampf((ball->x - paddle->x) / (PADDLE_W / 2.0f), -1.0f, 1.0f);
	float scaled = offset * 6.0f;
	int index = (int)(scaled + (scaled >= 0.0f ? 0.5f : -0.5f)) + 6;
	if (index < 0) index = 0;
	if (index > BOUNCE_DIR_COUNT - 1) index = BOUNCE_DIR_COUNT - 1;

	ball->vx = BOUNCE_DIRS[index][0] * speed;
	ball->vy = BOUNCE_DIRS[index][1] * speed;
	physics_enforce_min_vy(ball, speed);

	// Push the ball above the paddle so it can't stick inside.
	ball->y = PADDLE_Y - PADDLE_H / 2.0f - BALL_R;

	events_push(events, EVENT_PADDLE_HIT, ball->x, ball->y);
}

bool ball_step(Game* game, int i, EventList* events)
{
	Ball* ball = &game->balls[i];
	int steps = substep_count(game->speed);
	// In slow motion (the finale) the ball covers 1 - slow of its distance.
	const float scale = 1.0f - game->slow;
	float step_x = ball->vx * scale / (float)steps;
	float step_y = ball->vy * scale / (float)steps;

	for (int s = 0; s < steps; s++) {
		ball->x += step_x;
		ball->y += step_y;

		// Walls: left, right, top.
		if (ball->x - BALL_R < 0.0f) {
			ball->x = BALL_R;
			ball->vx = absf(ball->vx);
		} else if (ball->x + BALL_R > SCREEN_W) {
			ball->x = SCREEN_W - BALL_R;
			ball->vx = -absf(ball->vx);
		}
		if (ball->y - BALL_R < WALL_TOP) {
			ball->y = WALL_TOP + BALL_R;
			ball->vy = absf(ball->vy);
		}

		// Bricks.
		bool flipped_x = false;
		bool flipped_y = false;
		collide_bricks(game, ball, &flipped_x, &flipped_y, events);

		// Paddle: only balls moving down bounce. A side hit counts as a top hit.
		if (ball->vy > 0.0f &&
		    circle_overlaps_rect(ball->x, ball->y, BALL_R,
		                         game->paddle.x, PADDLE_Y, PADDLE_W, PADDLE_H)) {
			bounce_off_paddle(ball, &game->paddle, game->speed, events);
			// The trip ends; the ball takes waiting charges for the next one.
			// The ball takes all the fire stacked on the paddle.
			ball->fire = (uint8_t)game->powers.fire_level;
			game->powers.fire_level = 0;
			ball->unstoppable = take_charge(&game->powers.unstoppable_charges);
		}

		// Stress scene: the bottom reflects, so no ball is ever lost.
		if (game->settings.stress && ball->y + BALL_R > SCREEN_H) {
			ball->y = SCREEN_H - BALL_R;
			ball->vy = -absf(ball->vy);
		}

		// Velocity may have changed this sub-step.
		step_x = ball->vx * scale / (float)steps;
		step_y = ball->vy * scale / (float)steps;

		if (ball->y > SCREEN_H)
			return false;
	}
	return true;
}
