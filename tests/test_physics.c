// Mac tests for paddle and ball physics (Goals 2 and 4).
#include "test.h"

#include <string.h>

#include "core/game.h"
#include "core/physics.h"

static bool near(float a, float b, float tolerance)
{
	float d = a - b;
	return d < tolerance && d > -tolerance;
}

static Settings settings_with(uint8_t sensitivity)
{
	Settings s = { 0 };
	s.sensitivity = sensitivity;
	return s;
}

static void test_crank_sensitivity(void)
{
	Paddle p;
	Settings low = settings_with(0);
	Settings mid = settings_with(1);
	Settings high = settings_with(2);

	p.x = 200.0f; paddle_apply_crank(&p, 1000, &low);  CHECK(near(p.x, 210.0f, 0.001f));
	p.x = 200.0f; paddle_apply_crank(&p, 1000, &mid);  CHECK(near(p.x, 215.0f, 0.001f));
	p.x = 200.0f; paddle_apply_crank(&p, 1000, &high); CHECK(near(p.x, 220.0f, 0.001f));
	p.x = 200.0f; paddle_apply_crank(&p, -1000, &mid); CHECK(near(p.x, 185.0f, 0.001f));
}

static void test_crank_boost(void)
{
	Paddle p;
	Settings boost = settings_with(1);

	// Boost is always on (CRANK_BOOST). Below the threshold it changes nothing.
	p.x = 200.0f; paddle_apply_crank(&p, 800, &boost); CHECK(near(p.x, 212.0f, 0.001f));
	// 20 degrees: 10 + 10 * 1.5 = 25 degrees, times 1.5 px = 37.5 px.
	p.x = 200.0f; paddle_apply_crank(&p, 2000, &boost);  CHECK(near(p.x, 237.5f, 0.001f));
	p.x = 200.0f; paddle_apply_crank(&p, -2000, &boost); CHECK(near(p.x, 162.5f, 0.001f));
}

static void test_crank_clamps_at_walls(void)
{
	Paddle p;
	Settings high = settings_with(2);

	p.x = 200.0f; paddle_apply_crank(&p, 32767, &high);
	CHECK(near(p.x, SCREEN_W - PADDLE_W / 2.0f, 0.001f));
	p.x = 200.0f; paddle_apply_crank(&p, -32767, &high);
	CHECK(near(p.x, PADDLE_W / 2.0f, 0.001f));
}

static void test_bounce_dirs_are_unit_vectors(void)
{
	for (int i = 0; i < BOUNCE_DIR_COUNT; i++) {
		float x = BOUNCE_DIRS[i][0];
		float y = BOUNCE_DIRS[i][1];
		CHECK(near(x * x + y * y, 1.0f, 0.0001f));
		CHECK(y < 0.0f);   // always upward
	}
	CHECK(near(BOUNCE_DIRS[6][0], 0.0f, 0.0001f));
}

// A game with one ball in play at the given position and velocity.
static Game game_with_ball(float x, float y, float vx, float vy, float speed)
{
	Game g;
	Settings s = settings_with(1);
	game_init(&g, 0, &s, 0);
	// No bricks, so only walls and the paddle matter here.
	for (int r = 0; r < BRICK_ROWS; r++)
		for (int c = 0; c < BRICK_COLS; c++)
			g.bricks[r][c].alive = false;
	g.bricks_left = 0;
	g.state = STATE_PLAY;
	g.speed = speed;
	g.ball_count = 1;
	g.balls[0].x = x;
	g.balls[0].y = y;
	g.balls[0].vx = vx;
	g.balls[0].vy = vy;
	return g;
}

static void test_walls_reflect(void)
{
	EventList ev = { 0 };

	Game g = game_with_ball(BALL_R + 1.0f, 120.0f, -2.0f, -1.5f, 2.5f);
	ball_step(&g, 0, &ev);
	CHECK(g.balls[0].vx > 0.0f);

	g = game_with_ball(SCREEN_W - BALL_R - 1.0f, 120.0f, 2.0f, -1.5f, 2.5f);
	ball_step(&g, 0, &ev);
	CHECK(g.balls[0].vx < 0.0f);

	g = game_with_ball(200.0f, WALL_TOP + BALL_R + 1.0f, 1.5f, -2.0f, 2.5f);
	ball_step(&g, 0, &ev);
	CHECK(g.balls[0].vy > 0.0f);
	CHECK(g.balls[0].y - BALL_R >= WALL_TOP);
}

// Drop a ball straight down onto the paddle at the given horizontal offset and
// return its velocity after the bounce.
static Ball drop_on_paddle(float offset, float speed, bool* bounced)
{
	EventList ev = { 0 };
	Game g = game_with_ball(200.0f + offset, 200.0f, 0.0f, speed, speed);
	g.paddle.x = 200.0f;
	*bounced = false;
	for (int frame = 0; frame < 40; frame++) {
		if (!ball_step(&g, 0, &ev))
			break;
		if (g.balls[0].vy < 0.0f) {
			*bounced = true;
			break;
		}
	}
	return g.balls[0];
}

static void test_paddle_bounce_angles(void)
{
	bool bounced;

	Ball centre = drop_on_paddle(0.0f, 2.5f, &bounced);
	CHECK(bounced);
	CHECK(near(centre.vx, 0.0f, 0.0001f));
	CHECK(near(centre.vy, -2.5f, 0.0001f));

	Ball right = drop_on_paddle(PADDLE_W / 2.0f, 2.5f, &bounced);
	CHECK(bounced);
	CHECK(near(right.vx, 0.8660254f * 2.5f, 0.0001f));   // +60 degrees

	Ball left = drop_on_paddle(-PADDLE_W / 2.0f, 2.5f, &bounced);
	CHECK(bounced);
	CHECK(near(left.vx, -0.8660254f * 2.5f, 0.0001f));   // -60 degrees
}

static void test_ball_moving_up_passes_paddle(void)
{
	EventList ev = { 0 };
	Game g = game_with_ball(200.0f, PADDLE_Y + 2.0f, 0.0f, -2.5f, 2.5f);
	g.paddle.x = 200.0f;
	ball_step(&g, 0, &ev);
	CHECK(g.balls[0].vy < 0.0f);
	CHECK(ev.count == 0);
}

static void test_min_vertical_speed(void)
{
	Ball b = { 0.0f, 0.0f, 2.49f, 0.05f, false, false };
	physics_enforce_min_vy(&b, 2.5f);
	CHECK(b.vy >= MIN_VY_RATIO * 2.5f - 0.0001f);
	CHECK(b.vx > 0.0f);
	CHECK(near(b.vx * b.vx + b.vy * b.vy, 2.5f * 2.5f, 0.001f));
}

static void test_top_speed_always_bounces(void)
{
	// A ball moving straight down at top speed onto the paddle always bounces,
	// wherever on the paddle it lands.
	for (float offset = -PADDLE_W / 2.0f; offset <= PADDLE_W / 2.0f; offset += 0.5f) {
		bool bounced;
		drop_on_paddle(offset, BALL_SPEED_MAX, &bounced);
		CHECK(bounced);
	}
}

static void test_serve_and_launch(void)
{
	Game g;
	Settings s = settings_with(1);
	EventList ev = { 0 };
	GameInput in = { 0 };

	game_init(&g, 0, &s, 0);
	CHECK(g.state == STATE_TITLE);
	in.a_pressed = true;
	game_step(&g, &in, &ev);
	CHECK(g.state == STATE_SERVE);

	in.a_pressed = false;
	in.crank_hundredths = 1000;   // move right 15 px; the ball follows the paddle
	game_step(&g, &in, &ev);
	CHECK(near(g.balls[0].x, g.paddle.x, 0.0001f));

	in.crank_hundredths = 0;
	in.a_pressed = true;
	game_step(&g, &in, &ev);
	CHECK(g.state == STATE_PLAY);
	CHECK(g.balls[0].vy < 0.0f);
}

static void test_settings_apply_at_next_serve(void)
{
	Game g;
	Settings low = settings_with(0);
	Settings high = settings_with(2);
	EventList ev = { 0 };
	GameInput in = { 0 };

	game_init(&g, 0, &low, 0);
	in.a_pressed = true;
	game_step(&g, &in, &ev);     // Title -> Serve
	game_step(&g, &in, &ev);     // launch
	CHECK(g.state == STATE_PLAY);
	game_set_menu_settings(&g, &high);
	in.a_pressed = false;
	game_step(&g, &in, &ev);
	CHECK(g.settings.sensitivity == 0);     // not during play

	// Lose the ball: LifeLost, then back to Serve, which takes the new snapshot.
	g.balls[0].y = SCREEN_H + 10.0f;
	g.balls[0].vy = 1.0f;
	game_step(&g, &in, &ev);
	CHECK(g.state == STATE_LIFE_LOST);
	for (int i = 0; i < LIFE_LOST_FRAMES; i++)
		game_step(&g, &in, &ev);
	CHECK(g.state == STATE_SERVE);
	CHECK(g.settings.sensitivity == 2);
}

static void test_settings_apply_immediately_in_serve(void)
{
	Game g;
	Settings low = settings_with(0);
	Settings high = settings_with(2);
	EventList ev = { 0 };
	GameInput in = { 0 };

	game_init(&g, 0, &low, 0);
	in.a_pressed = true;
	game_step(&g, &in, &ev);
	in.a_pressed = false;
	CHECK(g.state == STATE_SERVE);
	game_set_menu_settings(&g, &high);
	game_step(&g, &in, &ev);
	CHECK(g.settings.sensitivity == 2);
}

// A grid with every brick alive and plain, for explosion tests.
static void full_grid(Game* g)
{
	memset(g, 0, sizeof(*g));
	for (int r = 0; r < BRICK_ROWS; r++)
		for (int c = 0; c < BRICK_COLS; c++)
			g->bricks[r][c] = (Brick){ true, POWER_NONE };
	g->bricks_left = BRICK_ROWS * BRICK_COLS;
}

static int count_type(const EventList* ev, EventType type)
{
	int n = 0;
	for (int i = 0; i < ev->count; i++)
		if (ev->items[i].type == type)
			n++;
	return n;
}

static void test_explode(void)
{
	Game g;
	EventList ev = { 0 };

	// The 3x3 block breaks, scored and counted, with one explosion event.
	full_grid(&g);
	g.bricks[3][5].alive = false;   // already empty: not in the mask
	g.bricks_left--;
	g.bricks[2][4].power = POWER_MULTIBALL;
	explode(&g, 3, 4, 1, &ev);
	for (int r = 2; r <= 4; r++)
		for (int c = 3; c <= 5; c++)
			CHECK(!g.bricks[r][c].alive);
	CHECK(g.bricks[1][4].alive && g.bricks[5][4].alive && g.bricks[3][2].alive && g.bricks[3][6].alive);
	CHECK(g.bricks_broken == 8);
	CHECK(g.score == 8 * POINTS_BRICK);
	CHECK(g.bricks_left == BRICK_ROWS * BRICK_COLS - 9);
	CHECK(ev.count == 1);
	CHECK(count_type(&ev, EVENT_EXPLOSION) == 1);
	CHECK(count_type(&ev, EVENT_BRICK_BROKEN) == 0);
	CHECK(ev.items[0].x == brick_center_x(4) && ev.items[0].y == brick_center_y(3));
	uint64_t block = 0;
	for (int dr = -1; dr <= 1; dr++)
		for (int dc = -1; dc <= 1; dc++)
			block |= (uint64_t)1 << EXPLOSION_BIT(dr, dc);
	CHECK(ev.items[0].data == (block & ~((uint64_t)1 << EXPLOSION_BIT(0, 1))));
	// The capsule brick in the blast dropped its capsule.
	CHECK(g.capsules[0].active && g.capsules[0].power == POWER_MULTIBALL);
	CHECK(g.capsules[0].x == brick_center_x(4) && g.capsules[0].y == brick_center_y(2));

	// No chain: a second explosion next to it breaks only its own block.
	ev.count = 0;
	explode(&g, 3, 6, 1, &ev);
	CHECK(g.bricks_broken == 8 + 6);
	CHECK(g.bricks[3][7].alive == false && g.bricks[3][8].alive);

	// Corner: only the cells inside the grid.
	full_grid(&g);
	ev.count = 0;
	explode(&g, 0, 0, 1, &ev);
	CHECK(g.bricks_broken == 4);
	CHECK(ev.items[0].data == (((uint64_t)1 << EXPLOSION_BIT(0, 0)) | ((uint64_t)1 << EXPLOSION_BIT(0, 1)) |
	                           ((uint64_t)1 << EXPLOSION_BIT(1, 0)) | ((uint64_t)1 << EXPLOSION_BIT(1, 1))));
	full_grid(&g);
	ev.count = 0;
	explode(&g, BRICK_ROWS - 1, BRICK_COLS - 1, 1, &ev);
	CHECK(g.bricks_broken == 4);
	CHECK(ev.items[0].data == (((uint64_t)1 << EXPLOSION_BIT(-1, -1)) | ((uint64_t)1 << EXPLOSION_BIT(-1, 0)) |
	                           ((uint64_t)1 << EXPLOSION_BIT(0, -1)) | ((uint64_t)1 << EXPLOSION_BIT(0, 0))));

	// Stacked fire reaches further: level 2 breaks 5x5, level 3 breaks 7x7,
	// and the map lists every cell.
	for (int reach = 2; reach <= FIRE_MAX_LEVEL; reach++) {
		full_grid(&g);
		ev.count = 0;
		explode(&g, 3, 7, reach, &ev);
		int side = 2 * reach + 1;
		CHECK(g.bricks_broken == side * side);
		CHECK(__builtin_popcountll(ev.items[0].data) == side * side);
		CHECK(!g.bricks[3 - reach][7 - reach].alive && !g.bricks[3 + reach][7 + reach].alive);
		CHECK(g.bricks[3][7 + reach + 1].alive);
	}

	// A burning ball's level sets its explosion: a level-2 ball breaks 5x5.
	full_grid(&g);
	ev.count = 0;
	g.ball_count = 1;
	g.speed = 2.5f;
	g.balls[0] = (Ball){ brick_center_x(7), brick_center_y(BRICK_ROWS - 1) + 12.0f, 0.0f, -2.5f, 2, false };
	for (int i = 0; i < 10 && g.bricks_broken == 0; i++)
		ball_step(&g, 0, &ev);
	CHECK(g.bricks_broken == 3 * 5);   // the bottom row: 3 rows of the 5x5 block are inside the grid
}

// A burning ball explodes the brick it hits and still bounces off it.
static void test_fire_ball_hits_brick(void)
{
	Game g;
	EventList ev = { 0 };
	full_grid(&g);
	g.speed = BALL_SPEED_START;
	g.paddle.x = SCREEN_W / 2.0f;
	g.ball_count = 1;
	g.balls[0] = (Ball){ brick_center_x(5), brick_center_y(BRICK_ROWS - 1) + BRICK_H, 0.0f, -g.speed, true, false };
	for (int i = 0; i < 10 && g.bricks_broken == 0; i++)
		ball_step(&g, 0, &ev);
	CHECK(g.bricks_broken == 6);   // bottom row: the hit brick, its 2 neighbours and the 3 above
	CHECK(count_type(&ev, EVENT_EXPLOSION) == 1);
	CHECK(g.balls[0].vy > 0.0f);
	CHECK(g.balls[0].fire);   // still burning until the paddle
}

// A Unstoppable ball goes straight up a column of bricks without turning, bounces off
// the top wall, and comes back down the same column.
static void test_unstoppable_ball(void)
{
	Game g;
	EventList ev = { 0 };
	full_grid(&g);
	g.speed = BALL_SPEED_START;
	g.paddle.x = 50.0f;   // away from the ball's path
	g.ball_count = 1;
	float x = brick_center_x(7);
	g.balls[0] = (Ball){ x, brick_center_y(BRICK_ROWS - 1) + BRICK_H, 0.0f, -g.speed, false, true };
	bool turned = false, bounced_top = false;
	for (int i = 0; i < 200; i++) {
		float vy = g.balls[0].vy;
		ball_step(&g, 0, &ev);
		if (vy < 0.0f && g.balls[0].vy > 0.0f) {
			if (g.balls[0].y - BALL_R <= WALL_TOP + 3.0f) bounced_top = true;
			else turned = true;
		}
		if (bounced_top && g.balls[0].y > brick_center_y(BRICK_ROWS - 1) + BRICK_H)
			break;
	}
	CHECK(!turned);            // never bounced off a brick
	CHECK(bounced_top);        // still bounces off the top wall
	CHECK(g.balls[0].x == x);  // straight up and down
	for (int r = 0; r < BRICK_ROWS; r++)
		CHECK(!g.bricks[r][7].alive);   // the whole column is gone
	CHECK(g.bricks[3][5].alive);        // two columns over is untouched
	CHECK(g.bricks_broken >= BRICK_ROWS);

	// It still bounces off the paddle.
	g.paddle.x = x;
	g.balls[0] = (Ball){ x, PADDLE_Y - 10.0f, 0.0f, g.speed, false, true };
	for (int i = 0; i < 10 && g.balls[0].vy > 0.0f; i++)
		ball_step(&g, 0, &ev);
	CHECK(g.balls[0].vy < 0.0f);

	// Burning with Unstoppable: every brick on its path explodes, so the tunnel is
	// 3 columns wide.
	full_grid(&g);
	g.speed = BALL_SPEED_START;
	g.ball_count = 1;
	g.paddle.x = 50.0f;
	ev.count = 0;
	g.balls[0] = (Ball){ x, brick_center_y(BRICK_ROWS - 1) + BRICK_H, 0.0f, -g.speed, true, true };
	for (int i = 0; i < 40; i++)
		ball_step(&g, 0, &ev);
	for (int r = 0; r < BRICK_ROWS; r++)
		for (int c = 6; c <= 8; c++)
			CHECK(!g.bricks[r][c].alive);
	CHECK(g.bricks[3][4].alive && g.bricks[3][10].alive);
	CHECK(count_type(&ev, EVENT_EXPLOSION) >= 3);
	CHECK(count_type(&ev, EVENT_BRICK_BROKEN) == 0);
}

static void test_shots(void)
{
	Game g;
	EventList ev = { 0 };

	// A shot breaks the first living brick in its column and is gone.
	full_grid(&g);
	for (int r = 4; r < BRICK_ROWS; r++) {
		g.bricks[r][5].alive = false;
		g.bricks_left--;
	}
	g.bricks[3][5].power = POWER_FIRE;
	float x = brick_center_x(5);
	g.powers.shots[0] = (Shot){ true, x, PADDLE_Y - 10.0f };
	int frames = 0;
	while (g.powers.shots[0].active && frames < 100) {
		shots_step(&g, &ev);
		frames++;
	}
	CHECK(!g.bricks[3][5].alive);
	CHECK(g.bricks[2][5].alive);
	CHECK(g.bricks_broken == 1);
	CHECK(g.score == POINTS_BRICK);
	CHECK(count_type(&ev, EVENT_BRICK_BROKEN) == 1);
	CHECK(count_type(&ev, EVENT_EXPLOSION) == 0);
	CHECK(g.capsules[0].active && g.capsules[0].power == POWER_FIRE);

	// The shot never skips a brick: one at every height below a brick's bottom
	// edge breaks that brick, not the one above.
	for (int start = 0; start < 12; start++) {
		full_grid(&g);
		ev.count = 0;
		g.bricks[BRICK_ROWS - 1][0].alive = false;
		g.powers.shots[0] = (Shot){ true, brick_center_x(0),
		                            BRICK_TOP + (float)BRICK_ROWS * BRICK_H + (float)SHOT_H / 2.0f + (float)start };
		while (g.powers.shots[0].active)
			shots_step(&g, &ev);
		CHECK(!g.bricks[BRICK_ROWS - 2][0].alive);
		CHECK(g.bricks[BRICK_ROWS - 3][0].alive);
	}

	// A shot at the top wall is gone, and a shot outside the grid hits nothing.
	memset(&g, 0, sizeof(g));
	full_grid(&g);
	g.powers.shots[1] = (Shot){ true, 3.0f, 150.0f };                  // left of the grid
	g.powers.shots[2] = (Shot){ true, SCREEN_W - 3.0f, 150.0f };       // right of the grid
	ev.count = 0;
	for (int i = 0; i < 100; i++)
		shots_step(&g, &ev);
	CHECK(!g.powers.shots[1].active && !g.powers.shots[2].active);
	CHECK(g.bricks_broken == 0 && ev.count == 0);

	// Shots pass through balls and capsules.
	memset(&g, 0, sizeof(g));
	g.ball_count = 1;
	g.balls[0] = (Ball){ 100.0f, 150.0f, 0.0f, 0.0f, false, false };
	g.capsules[0] = (Capsule){ true, 100.0f, 130.0f, POWER_MULTIBALL };
	g.powers.shots[0] = (Shot){ true, 100.0f, 170.0f };
	for (int i = 0; i < 10; i++)
		shots_step(&g, &ev);
	CHECK(g.powers.shots[0].active && g.powers.shots[0].y == 170.0f - 10.0f * SHOT_SPEED);
	CHECK(g.capsules[0].active && g.ball_count == 1);

	// shots_fire fills the first two free slots, and needs two.
	memset(&g, 0, sizeof(g));
	g.paddle.x = 200.0f;
	g.powers.shots[0].active = true;
	CHECK(shots_fire(&g));
	CHECK(g.powers.shots[1].active && g.powers.shots[2].active && !g.powers.shots[3].active);
	CHECK(g.powers.shots[1].x < 200.0f && g.powers.shots[2].x > 200.0f);
	for (int i = 0; i < MAX_SHOTS - 1; i++)
		g.powers.shots[i].active = true;
	CHECK(!shots_fire(&g));
	CHECK(!g.powers.shots[MAX_SHOTS - 1].active);
}

void test_physics(void)
{
	test_shots();
	test_unstoppable_ball();
	test_explode();
	test_fire_ball_hits_brick();
	test_crank_sensitivity();
	test_crank_boost();
	test_crank_clamps_at_walls();
	test_bounce_dirs_are_unit_vectors();
	test_walls_reflect();
	test_paddle_bounce_angles();
	test_ball_moving_up_passes_paddle();
	test_min_vertical_speed();
	test_top_speed_always_bounces();
	test_serve_and_launch();
	test_settings_apply_at_next_serve();
	test_settings_apply_immediately_in_serve();
}
