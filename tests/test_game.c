// Mac tests for the game flow (Goals 1 and 4).
#include "test.h"

#include <string.h>

#include "core/game.h"
#include "core/physics.h"

static Settings default_settings(void)
{
	Settings s = { 0 };
	s.sensitivity = 2;
	return s;
}

static void step(Game* g, GameInput in, EventList* ev)
{
	game_step(g, &in, ev);
}

static int count_events(const EventList* ev, EventType type)
{
	int n = 0;
	for (int i = 0; i < ev->count; i++)
		if (ev->items[i].type == type)
			n++;
	return n;
}

static GameInput press_a(void)
{
	GameInput in = { 0 };
	in.a_pressed = true;
	return in;
}

static GameInput no_input(void)
{
	GameInput in = { 0 };
	return in;
}

static GameInput docked(void)
{
	GameInput in = { 0 };
	in.docked = true;
	return in;
}

// Title -> Serve -> Play.
static void start_and_launch(Game* g, EventList* ev)
{
	Settings s = default_settings();
	game_init(g, 0, &s, 0);
	step(g, press_a(), ev);
	step(g, press_a(), ev);
}

static void lose_ball(Game* g, EventList* ev, int* game_ended)
{
	g->balls[0].y = SCREEN_H + 10.0f;
	g->balls[0].vy = 1.0f;
	step(g, no_input(), ev);
	for (int i = 0; i < LIFE_LOST_FRAMES; i++) {
		step(g, no_input(), ev);
		*game_ended += count_events(ev, EVENT_GAME_ENDED);
	}
}

static void test_title_serve_play(void)
{
	Game g;
	EventList ev = { 0 };
	Settings s = default_settings();

	game_init(&g, 0, &s, 0);
	CHECK(g.state == STATE_TITLE);
	step(&g, no_input(), &ev);
	CHECK(g.state == STATE_TITLE);
	step(&g, press_a(), &ev);
	CHECK(g.state == STATE_SERVE);
	CHECK(g.lives == START_LIVES);
	CHECK(g.bricks_left == 112);
	step(&g, press_a(), &ev);
	CHECK(g.state == STATE_PLAY);
}

static void test_lost_ball_costs_a_life(void)
{
	Game g;
	EventList ev = { 0 };
	int ended = 0;

	start_and_launch(&g, &ev);
	g.balls[0].y = SCREEN_H + 10.0f;
	g.balls[0].vy = 1.0f;
	step(&g, no_input(), &ev);
	CHECK(g.state == STATE_LIFE_LOST);
	CHECK(g.lives == START_LIVES - 1);
	CHECK(count_events(&ev, EVENT_LIFE_LOST) == 1);

	for (int i = 0; i < LIFE_LOST_FRAMES; i++)
		step(&g, no_input(), &ev);
	CHECK(g.state == STATE_SERVE);
	(void)ended;
}

static void test_game_over_after_last_life(void)
{
	Game g;
	EventList ev = { 0 };
	int ended = 0;

	start_and_launch(&g, &ev);
	g.score = 40;
	for (int life = 0; life < START_LIVES; life++) {
		if (g.state == STATE_SERVE)
			step(&g, press_a(), &ev);
		lose_ball(&g, &ev, &ended);
	}
	CHECK(g.state == STATE_GAME_OVER);
	CHECK(g.lives == 0);
	CHECK(ended == 1);
	CHECK(g.new_high_score);
	CHECK(g.high_score == 40);

	// A few more frames emit no further GameEnded; A returns to the title.
	step(&g, no_input(), &ev);
	CHECK(count_events(&ev, EVENT_GAME_ENDED) == 0);
	step(&g, press_a(), &ev);
	CHECK(g.state == STATE_TITLE);

	// A new game keeps the high score.
	step(&g, press_a(), &ev);
	CHECK(g.high_score == 40);
	CHECK(g.score == 0);
	CHECK(!g.new_high_score);
}

static void test_clearing_all_bricks_wins(void)
{
	Game g;
	EventList ev = { 0 };
	int ended = 0;

	start_and_launch(&g, &ev);
	// Leave one brick and aim the ball straight at it.
	for (int r = 0; r < BRICK_ROWS; r++)
		for (int c = 0; c < BRICK_COLS; c++)
			g.bricks[r][c].alive = false;
	g.bricks[7][4].alive = true;
	g.bricks_left = 1;
	g.balls[0].x = brick_center_x(4);
	g.balls[0].y = brick_center_y(7) + 20.0f;
	g.balls[0].vx = 0.0f;
	g.balls[0].vy = -g.speed;

	int score_before = g.score;
	for (int i = 0; i < 20 && g.state == STATE_PLAY; i++)
		step(&g, no_input(), &ev);
	CHECK(g.state == STATE_LEVEL_CLEAR);
	CHECK(g.score == score_before + POINTS_BRICK);

	for (int i = 0; i < LEVEL_CLEAR_FRAMES; i++) {
		step(&g, no_input(), &ev);
		ended += count_events(&ev, EVENT_GAME_ENDED);
	}
	CHECK(g.state == STATE_WIN);
	CHECK(ended == 1);
	CHECK(g.score == score_before + POINTS_BRICK + START_LIVES * LIFE_BONUS);
}

static void test_docking_pauses_serve_and_play_only(void)
{
	Game g;
	EventList ev = { 0 };
	Settings s = default_settings();

	// Title: docking does nothing.
	game_init(&g, 0, &s, 0);
	step(&g, docked(), &ev);
	CHECK(g.state == STATE_TITLE);

	// Serve.
	step(&g, press_a(), &ev);
	step(&g, docked(), &ev);
	CHECK(g.state == STATE_PAUSED);
	step(&g, no_input(), &ev);
	CHECK(g.state == STATE_SERVE);

	// Play: the ball doesn't move while paused, and play resumes unchanged.
	step(&g, press_a(), &ev);
	step(&g, no_input(), &ev);
	Ball before = g.balls[0];
	step(&g, docked(), &ev);
	step(&g, docked(), &ev);
	step(&g, docked(), &ev);
	CHECK(g.state == STATE_PAUSED);
	CHECK(g.balls[0].x == before.x && g.balls[0].y == before.y);
	step(&g, no_input(), &ev);
	CHECK(g.state == STATE_PLAY);
	CHECK(g.balls[0].x == before.x && g.balls[0].y == before.y);
}

static void test_speed_rises_and_survives_life_loss(void)
{
	Game g;
	EventList ev = { 0 };
	int ended = 0;

	start_and_launch(&g, &ev);
	CHECK(g.speed == BALL_SPEED_START);

	// Break 10 bricks by hand, then step once so the game updates the speed.
	int broken = 0;
	for (int c = 0; c < BRICK_COLS && broken < 10; c++) {
		g.bricks[0][c].alive = false;
		g.bricks_left--;
		g.bricks_broken++;
		broken++;
	}
	step(&g, no_input(), &ev);
	CHECK(g.speed == BALL_SPEED_START + BALL_SPEED_STEP);

	lose_ball(&g, &ev, &ended);
	CHECK(g.state == STATE_SERVE);
	CHECK(g.speed == BALL_SPEED_START + BALL_SPEED_STEP);
}

static void test_fast_start(void)
{
	Game g;
	EventList ev = { 0 };
	Settings s = default_settings();
	s.fast_start = true;

	game_init(&g, 0, &s, 0);
	step(&g, press_a(), &ev);
	step(&g, press_a(), &ev);
	CHECK(g.speed == BALL_SPEED_MAX);
	CHECK(g.balls[0].vy == -BALL_SPEED_MAX);
}

// A ball overlaps a live brick only if it is deeper than a tiny tolerance.
static bool ball_inside_live_brick(const Game* g, const Ball* b)
{
	for (int r = 0; r < BRICK_ROWS; r++)
		for (int c = 0; c < BRICK_COLS; c++)
			if (g->bricks[r][c].alive &&
			    circle_overlaps_rect(b->x, b->y, BALL_R - 0.01f,
			                         brick_center_x(c), brick_center_y(r), BRICK_W, BRICK_H))
				return true;
	return false;
}

static bool ball_inside_paddle(const Game* g, const Ball* b)
{
	return b->y > PADDLE_Y - PADDLE_H / 2.0f && b->y < PADDLE_Y + PADDLE_H / 2.0f &&
	       b->x > g->paddle.x - PADDLE_W / 2.0f && b->x < g->paddle.x + PADDLE_W / 2.0f;
}

static void test_top_speed_never_passes_through(void)
{
	Game g;
	EventList ev = { 0 };
	Settings s = default_settings();
	s.fast_start = true;
	int frames = 0, lost = 0, inside_brick = 0, inside_paddle = 0, games = 0;

	// The paddle follows the ball (with an offset that changes, so bounce
	// angles vary). Replay new games until 10000 frames of play have run.
	while (frames < 10000) {
		game_init(&g, 0, &s, 0);
		step(&g, press_a(), &ev);
		step(&g, press_a(), &ev);
		games++;
		while (g.state == STATE_PLAY && frames < 10000) {
			float offset = (float)((frames * 7) % 41) - 20.0f;
			g.paddle.x = g.balls[0].x + offset;
			if (g.paddle.x < PADDLE_W / 2.0f) g.paddle.x = PADDLE_W / 2.0f;
			if (g.paddle.x > SCREEN_W - PADDLE_W / 2.0f) g.paddle.x = SCREEN_W - PADDLE_W / 2.0f;
			step(&g, no_input(), &ev);
			frames++;
			if (g.state == STATE_LIFE_LOST) lost++;
			for (int i = 0; i < g.ball_count; i++) {
				if (ball_inside_live_brick(&g, &g.balls[i])) inside_brick++;
				if (ball_inside_paddle(&g, &g.balls[i])) inside_paddle++;
			}
		}
	}
	CHECK(inside_brick == 0);
	CHECK(inside_paddle == 0);
	CHECK(lost == 0);
	CHECK(games >= 1);
}

void test_game(void)
{
	test_title_serve_play();
	test_lost_ball_costs_a_life();
	test_game_over_after_last_life();
	test_clearing_all_bricks_wins();
	test_docking_pauses_serve_and_play_only();
	test_speed_rises_and_survives_life_loss();
	test_fast_start();
	test_top_speed_never_passes_through();
}
