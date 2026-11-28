// Mac tests for paddle and ball physics (Goals 2 and 4).
#include "test.h"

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
	Ball b = { 0.0f, 0.0f, 2.49f, 0.05f };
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

void test_physics(void)
{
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
