// Mac tests for the game flow (Goals 1 and 4).
#include "test.h"

#include <string.h>

#include "core/game.h"
#include "core/physics.h"
#include "core/level.h"
#include "levels/level_list.h"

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
	CHECK(g.bricks_left == 70);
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

// Break the last brick of the current level with a ball aimed straight at it.
static void clear_level(Game* g, EventList* ev)
{
	for (int r = 0; r < BRICK_ROWS; r++)
		for (int c = 0; c < BRICK_COLS; c++)
			g->bricks[r][c].alive = false;
	g->bricks[7][4].alive = true;
	g->bricks_left = 1;
	g->ball_count = 1;
	g->balls[0].x = brick_center_x(4);
	g->balls[0].y = brick_center_y(7) + 20.0f;
	g->balls[0].vx = 0.0f;
	g->balls[0].vy = -g->speed;
	for (int i = 0; i < 200 && g->state == STATE_PLAY; i++)   // slow motion: the finale
		step(g, no_input(), ev);
}

static void test_clearing_all_bricks_wins(void)
{
	Game g;
	EventList ev = { 0 };
	int ended = 0;

	start_and_launch(&g, &ev);
	CHECK(LEVEL_COUNT >= 2);

	// Clearing a level that is not the last leads to the next level's serve,
	// keeping the score, the lives and the bricks broken (which set the speed).
	int score_before = g.score;
	g.bricks_broken = 55;
	g.lives = 2;
	g.time_frames = 80 * FRAMES_PER_SECOND + 40;   // the clear takes fewer than 40 frames
	clear_level(&g, &ev);
	CHECK(g.state == STATE_LEVEL_CLEAR);
	// The time bonus: 80 whole seconds left.
	CHECK(g.time_bonus == 80 * TIME_BONUS_PER_SECOND);
	CHECK(g.score == score_before + POINTS_BRICK + 80 * TIME_BONUS_PER_SECOND);
	// The ball was aimed at the last brick: the finale ran, so LEVEL CLEAR waits for it.
	CHECK(g.finale_hit);
	for (int i = 0; i < LEVEL_CLEAR_FRAMES + FINALE_OUT_FRAMES - 1; i++)
		step(&g, no_input(), &ev);
	CHECK(g.state == STATE_LEVEL_CLEAR);
	step(&g, no_input(), &ev);
	CHECK(g.state == STATE_SERVE);
	CHECK(g.level == 1);
	CHECK(g.time_frames == LEVELS[1]->seconds * FRAMES_PER_SECOND);   // a full clock
	CHECK(g.lives == 2);
	CHECK(g.bricks_broken == 56);
	CHECK(g.speed == BALL_SPEED_START + 5.0f * BALL_SPEED_STEP);
	Game fresh;
	level_load(LEVELS[1], &fresh);
	CHECK(g.bricks_left == fresh.bricks_left);
	CHECK(memcmp(g.bricks, fresh.bricks, sizeof(g.bricks)) == 0);

	// Clearing the last level wins, with the lives bonus.
	step(&g, press_a(), &ev);
	CHECK(g.state == STATE_PLAY);
	g.level = LEVEL_COUNT - 1;
	g.time_frames = 0;   // out of time: no bonus
	score_before = g.score;
	clear_level(&g, &ev);
	CHECK(g.state == STATE_LEVEL_CLEAR);
	for (int i = 0; i < LEVEL_CLEAR_FRAMES + FINALE_OUT_FRAMES; i++) {
		step(&g, no_input(), &ev);
		ended += count_events(&ev, EVENT_GAME_ENDED);
	}
	CHECK(g.state == STATE_WIN);
	CHECK(ended == 1);
	CHECK(g.time_bonus == 0);
	CHECK(g.score == score_before + POINTS_BRICK + 2 * LIFE_BONUS);
}

// The last-brick finale (docs/designs/finale.md).
static void test_finale(void)
{
	Game g;
	EventList ev = { 0 };
	start_and_launch(&g, &ev);
	for (int r = 0; r < BRICK_ROWS; r++)
		for (int c = 0; c < BRICK_COLS; c++)
			g.bricks[r][c].alive = false;
	g.bricks[2][6].alive = true;
	g.bricks_left = 1;
	capsules_clear(&g);

	// A ball moving away from the last brick: no finale.
	g.balls[0] = (Ball){ brick_center_x(6), 180.0f, 0.0f, g.speed, false, false };
	step(&g, no_input(), &ev);
	CHECK(g.finale_frames == 0 && g.slow == 0.0f);

	// Aimed at it from far away (more than FINALE_LOOKAHEAD frames): not yet.
	g.balls[0] = (Ball){ brick_center_x(6), brick_center_y(2) + 5.0f + g.speed * (FINALE_LOOKAHEAD + 10), 0.0f, -g.speed, false, false };
	step(&g, no_input(), &ev);
	CHECK(g.finale_frames == 0);

	// Closer: the finale starts and remembers the brick.
	int clock = g.time_frames;
	int frames = 0;
	while (g.finale_frames == 0 && frames++ < 40)
		step(&g, no_input(), &ev);
	CHECK(g.finale_frames > 0);
	CHECK(g.finale_row == 2 && g.finale_col == 6);
	// Slow motion eases in: after FINALE_EASE_FRAMES it is at its deepest.
	for (int i = 0; i < FINALE_EASE_FRAMES && g.state == STATE_PLAY; i++)
		step(&g, no_input(), &ev);
	CHECK(g.state == STATE_PLAY);
	CHECK(g.slow == FINALE_SLOW);
	// The ball moves a quarter of its distance; the clock holds.
	float y = g.balls[0].y;
	step(&g, no_input(), &ev);
	CHECK(g.balls[0].y < y && y - g.balls[0].y < g.speed * (1.0f - FINALE_SLOW) + 0.01f);
	CHECK(g.time_frames < clock + 1 && g.time_frames >= clock - frames - 1);
	int held = g.time_frames;
	step(&g, no_input(), &ev);
	CHECK(g.time_frames == held);

	// The hit: LEVEL CLEAR with the finale's delay; the presentation time starts late.
	for (int i = 0; i < 300 && g.state == STATE_PLAY; i++)
		step(&g, no_input(), &ev);
	CHECK(g.state == STATE_LEVEL_CLEAR);
	CHECK(g.finale_hit && g.slow == 0.0f && g.finale_frames == 0);
	CHECK(game_clear_time(&g) == -FINALE_OUT_FRAMES);

	// A miss: the finale starts, then the ball is moved away; after
	// FINALE_MAX_FRAMES it ends and the slow motion eases back out.
	start_and_launch(&g, &ev);
	for (int r = 0; r < BRICK_ROWS; r++)
		for (int c = 0; c < BRICK_COLS; c++)
			g.bricks[r][c].alive = false;
	g.bricks[2][6].alive = true;
	g.bricks_left = 1;
	capsules_clear(&g);
	g.balls[0] = (Ball){ brick_center_x(6), brick_center_y(2) + 30.0f, 0.0f, -g.speed, false, false };
	step(&g, no_input(), &ev);
	CHECK(g.finale_frames > 0);
	for (int i = 0; i < FINALE_MAX_FRAMES + FINALE_EASE_FRAMES + 2; i++) {
		g.balls[0] = (Ball){ 30.0f, 150.0f, 0.0f, -0.01f, false, false };   // parked away from the brick
		step(&g, no_input(), &ev);
	}
	CHECK(g.state == STATE_PLAY);
	CHECK(g.finale_frames == 0 && g.slow == 0.0f);

	// A laser shot can be the hit too.
	g.balls[0] = (Ball){ 30.0f, 150.0f, 0.0f, -0.01f, false, false };
	g.powers.shots[0] = (Shot){ true, brick_center_x(6), brick_center_y(2) + 40.0f };
	step(&g, no_input(), &ev);
	CHECK(g.finale_frames > 0);

	// A new serve clears it all.
	g.balls[0].y = SCREEN_H + 10.0f;
	g.balls[0].vy = 1.0f;
	g.powers.shots[0].active = false;
	for (int i = 0; i < 300 && g.state != STATE_SERVE; i++)
		step(&g, no_input(), &ev);
	CHECK(g.state == STATE_SERVE);
	CHECK(g.finale_frames == 0 && g.slow == 0.0f && !g.finale_hit);
}

static void test_level_clock(void)
{
	Game g;
	EventList ev = { 0 };
	Settings s = default_settings();
	game_init(&g, 0, &s, 0);
	step(&g, press_a(), &ev);   // Serve
	int full = LEVELS[0]->seconds * FRAMES_PER_SECOND;
	CHECK(g.time_frames == full);

	// It doesn't run in Serve.
	for (int i = 0; i < 30; i++)
		step(&g, no_input(), &ev);
	CHECK(g.time_frames == full);

	// It runs one per Play frame.
	step(&g, press_a(), &ev);   // launch: the first Play frame comes next
	for (int i = 0; i < 10; i++) {
		g.balls[0] = (Ball){ 200.0f, 150.0f, 0.0f, -g.speed, false, false };
		step(&g, no_input(), &ev);
	}
	CHECK(g.time_frames == full - 10);

	// Paused: it stops.
	step(&g, docked(), &ev);
	for (int i = 0; i < 20; i++)
		step(&g, docked(), &ev);
	CHECK(g.time_frames == full - 10);
	step(&g, no_input(), &ev);

	// A lost ball neither resets nor runs it while the box is up, and the
	// next serve keeps it.
	g.balls[0].y = SCREEN_H + 10.0f;
	g.balls[0].vy = 1.0f;
	step(&g, no_input(), &ev);
	CHECK(g.state == STATE_LIFE_LOST);
	int left = g.time_frames;
	for (int i = 0; i < 200 && g.state != STATE_SERVE; i++)
		step(&g, no_input(), &ev);
	CHECK(g.state == STATE_SERVE);
	CHECK(g.time_frames == left);

	// At 0 it stops, and play goes on.
	step(&g, press_a(), &ev);
	g.time_frames = 1;
	for (int i = 0; i < 5; i++) {
		g.balls[0] = (Ball){ 200.0f, 150.0f, 0.0f, -g.speed, false, false };
		step(&g, no_input(), &ev);
	}
	CHECK(g.time_frames == 0);
	CHECK(g.state == STATE_PLAY);
	CHECK(g.lives == START_LIVES - 1);

	// A new game starts with a full clock and no bonus.
	g.time_bonus = 123;
	game_new(&g, &s);
	CHECK(g.time_frames == full);
	CHECK(g.time_bonus == 0);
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

// ---- multiball ---------------------------------------------------------------

static float ball_speed(const Ball* b)
{
	return b->vx * b->vx + b->vy * b->vy;
}

static void test_split_gives_three_balls(void)
{
	Game g;
	EventList ev = { 0 };
	start_and_launch(&g, &ev);
	g.balls[0].x = 200.0f;
	g.balls[0].y = 150.0f;
	g.balls[0].vx = 0.0f;
	g.balls[0].vy = -g.speed;

	CHECK(game_spawn_multiball(&g));
	CHECK(g.ball_count == 3);
	float s2 = g.speed * g.speed;
	for (int i = 0; i < 3; i++) {
		CHECK(g.balls[i].x == 200.0f && g.balls[i].y == 150.0f);
		float d = ball_speed(&g.balls[i]) - s2;
		CHECK(d < 0.001f && d > -0.001f);
	}
	// The copies are turned 20 degrees each way.
	CHECK(g.balls[1].vx > 0.8f && g.balls[2].vx < -0.8f);
	CHECK(g.balls[1].vy < 0.0f && g.balls[2].vy < 0.0f);
	// Every ball splits again: 3 -> 9, then the cap is reached.
	CHECK(game_spawn_multiball(&g));
	CHECK(g.ball_count == 9);
	CHECK(!game_spawn_multiball(&g));   // already at the cap
}

static void test_split_keeps_vertical_minimum(void)
{
	Game g;
	EventList ev = { 0 };
	start_and_launch(&g, &ev);
	// Nearly flat: a 20 degree turn would go flatter than the minimum.
	g.balls[0].vy = -MIN_VY_RATIO * g.speed;
	g.balls[0].vx = 0.0f;
	{
		float vy = g.balls[0].vy;
		float vx2 = g.speed * g.speed - vy * vy;
		float vx = 1.0f;
		for (int i = 0; i < 20; i++) vx = 0.5f * (vx + vx2 / vx);   // square root
		g.balls[0].vx = vx;
	}
	CHECK(game_spawn_multiball(&g));
	for (int i = 0; i < g.ball_count; i++) {
		float vy = g.balls[i].vy < 0.0f ? -g.balls[i].vy : g.balls[i].vy;
		CHECK(vy >= MIN_VY_RATIO * g.speed - 0.0001f);
	}
}

static void test_every_ball_splits_highest_first(void)
{
	Game g;
	EventList ev = { 0 };
	start_and_launch(&g, &ev);
	g.ball_count = 2;
	g.balls[0] = (Ball){ 100.0f, 150.0f, 0.0f, -g.speed, false, false };
	g.balls[1] = (Ball){ 300.0f, 90.0f, 0.0f, g.speed, false, false };
	CHECK(game_spawn_multiball(&g));
	CHECK(g.ball_count == 6);
	// The highest ball's copies come first, then the other ball's.
	CHECK(g.balls[2].x == 300.0f && g.balls[3].x == 300.0f);
	CHECK(g.balls[4].x == 100.0f && g.balls[5].x == 100.0f);

	// Tie: the lowest index splits first.
	g.ball_count = 2;
	g.balls[0] = (Ball){ 100.0f, 90.0f, 0.0f, -g.speed, false, false };
	g.balls[1] = (Ball){ 300.0f, 90.0f, 0.0f, -g.speed, false, false };
	CHECK(game_spawn_multiball(&g));
	CHECK(g.balls[2].x == 100.0f);
	CHECK(g.balls[4].x == 300.0f);

	// Near the cap: 4 balls have room for 5 more. The two highest split
	// fully, the third gets one copy, the lowest does not split.
	g.ball_count = 4;
	g.balls[0] = (Ball){ 50.0f, 200.0f, 0.0f, -g.speed, false, false };
	g.balls[1] = (Ball){ 150.0f, 60.0f, 0.0f, -g.speed, false, false };
	g.balls[2] = (Ball){ 250.0f, 100.0f, 0.0f, -g.speed, false, false };
	g.balls[3] = (Ball){ 350.0f, 150.0f, 0.0f, -g.speed, false, false };
	CHECK(game_spawn_multiball(&g));
	CHECK(g.ball_count == MAX_BALLS);
	CHECK(g.balls[4].x == 150.0f && g.balls[5].x == 150.0f);
	CHECK(g.balls[6].x == 250.0f && g.balls[7].x == 250.0f);
	CHECK(g.balls[8].x == 350.0f);
}

// Put the capsule just above the paddle so it is caught next frame.
static void drop_capsule_on_paddle(Game* g)
{
	g->capsules[0].active = true;
	g->capsules[0].x = g->paddle.x;
	g->capsules[0].y = PADDLE_Y - PADDLE_H / 2.0f - CAPSULE_H / 2.0f;
	g->capsules[0].power = POWER_MULTIBALL;
}

static void test_capsule_catch(void)
{
	Game g;
	EventList ev = { 0 };
	start_and_launch(&g, &ev);
	g.balls[0].y = 100.0f;
	g.balls[0].vx = 0.0f;
	g.balls[0].vy = -g.speed;
	g.bricks[0][0].alive = false;   // keep the ball's path clear of nothing in particular

	drop_capsule_on_paddle(&g);
	step(&g, no_input(), &ev);
	CHECK(!g.capsules[0].active);
	CHECK(g.ball_count == 3);
	CHECK(count_events(&ev, EVENT_CAPSULE_CAUGHT) == 1);

	// The next catch splits all three.
	for (int i = 0; i < 3; i++) { g.balls[i].y = 150.0f; g.balls[i].vy = -1.0f; g.balls[i].vx = 0.0f; }
	drop_capsule_on_paddle(&g);
	step(&g, no_input(), &ev);
	CHECK(g.ball_count == 9);

	// At the cap: 100 points instead.
	int score = g.score;
	for (int i = 0; i < MAX_BALLS; i++) { g.balls[i].y = 150.0f; g.balls[i].vy = -1.0f; g.balls[i].vx = 0.0f; }
	drop_capsule_on_paddle(&g);
	step(&g, no_input(), &ev);
	CHECK(g.ball_count == MAX_BALLS);
	CHECK(g.score == score + POWER_CAP_POINTS);
}

static void test_capsule_drops_from_star_brick(void)
{
	Game g;
	EventList ev = { 0 };
	start_and_launch(&g, &ev);
	// Level 1 row 1, col 3 is a '*' brick. Aim straight up at it from below.
	CHECK(g.bricks[1][3].power == POWER_MULTIBALL);
	for (int r = 2; r < BRICK_ROWS; r++) g.bricks[r][3].alive = false;
	g.balls[0].x = brick_center_x(3);
	g.balls[0].y = brick_center_y(4);
	g.balls[0].vx = 0.0f;
	g.balls[0].vy = -g.speed;
	for (int i = 0; i < 30 && !g.capsules[0].active; i++)
		step(&g, no_input(), &ev);
	CHECK(!g.bricks[1][3].alive);
	CHECK(g.capsules[0].active);
	CHECK(g.capsules[0].x == brick_center_x(3));

	// It falls and is lost below the screen without effect.
	g.paddle.x = 380.0f;
	g.capsules[0].x = 20.0f;
	for (int i = 0; i < 400 && g.capsules[0].active; i++) {
		g.balls[0].y = 100.0f;   // keep the ball in play
		step(&g, no_input(), &ev);
	}
	CHECK(!g.capsules[0].active);
	CHECK(g.ball_count == 1);
}

static void test_capsules_fall_together(void)
{
	Game g;
	EventList ev = { 0 };
	start_and_launch(&g, &ev);
	g.balls[0].x = 200.0f; g.balls[0].y = 150.0f; g.balls[0].vx = 0.0f; g.balls[0].vy = -1.0f;

	// A capsule brick drops its capsule even while another one is falling.
	g.capsules[0] = (Capsule){ true, 30.0f, 100.0f, POWER_MULTIBALL };
	for (int r = 2; r < BRICK_ROWS; r++) g.bricks[r][3].alive = false;
	g.balls[0].x = brick_center_x(3);
	g.balls[0].y = brick_center_y(4);
	g.balls[0].vy = -g.speed;
	for (int i = 0; i < 30 && g.bricks[1][3].alive; i++)
		step(&g, no_input(), &ev);
	CHECK(!g.bricks[1][3].alive);
	CHECK(g.capsules[0].active);
	CHECK(g.capsules[1].active);
	CHECK(g.capsules[1].x == brick_center_x(3));
	CHECK(g.capsules[1].power == POWER_MULTIBALL);

	// Two capsules caught on the same frame: both count, every ball splits twice.
	capsules_clear(&g);
	g.ball_count = 1;
	g.balls[0] = (Ball){ 200.0f, 150.0f, 0.0f, -g.speed, false, false };
	for (int i = 0; i < 2; i++)
		g.capsules[i] = (Capsule){ true, g.paddle.x, PADDLE_Y - PADDLE_H / 2.0f - CAPSULE_H / 2.0f, POWER_MULTIBALL };
	step(&g, no_input(), &ev);
	CHECK(count_events(&ev, EVENT_CAPSULE_CAUGHT) == 2);
	CHECK(g.ball_count == 9);
	CHECK(!g.capsules[0].active && !g.capsules[1].active);
}

// A capsule of the given kind in slot `slot`, caught on the next frame.
static void put_capsule_on_paddle(Game* g, int slot, PowerKind power)
{
	g->capsules[slot] = (Capsule){ true, g->paddle.x, PADDLE_Y - PADDLE_H / 2.0f - CAPSULE_H / 2.0f, (uint8_t)power };
}

// A Laser catch sends the catch event and starts Laser, nothing else. A capsule with POWER_NONE is ignored.
static void test_capsule_kinds(void)
{
	static const PowerKind KINDS[1] = { POWER_LASER };
	for (int k = 0; k < 1; k++) {
		Game g;
		EventList ev = { 0 };
		start_and_launch(&g, &ev);
		g.balls[0] = (Ball){ 200.0f, 150.0f, 0.0f, -g.speed, false, false };
		put_capsule_on_paddle(&g, 0, KINDS[k]);
		int score = g.score;
		step(&g, no_input(), &ev);
		CHECK(!g.capsules[0].active);
		CHECK(count_events(&ev, EVENT_CAPSULE_CAUGHT) == 1);
		CHECK(g.ball_count == 1);
		CHECK(g.score == score);
		CHECK(g.powers.laser_frames == LASER_FRAMES);
	}

	// Ignored: no event, no split.
	Game g;
	EventList ev = { 0 };
	start_and_launch(&g, &ev);
	g.balls[0] = (Ball){ 200.0f, 150.0f, 0.0f, -g.speed, false, false };
	put_capsule_on_paddle(&g, 0, POWER_NONE);
	step(&g, no_input(), &ev);
	CHECK(!g.capsules[0].active);
	CHECK(count_events(&ev, EVENT_CAPSULE_CAUGHT) == 0);
	CHECK(g.ball_count == 1);

	// Two kinds on the same frame: each is applied, in slot order.
	put_capsule_on_paddle(&g, 0, POWER_LASER);
	put_capsule_on_paddle(&g, 1, POWER_MULTIBALL);
	step(&g, no_input(), &ev);
	CHECK(count_events(&ev, EVENT_CAPSULE_CAUGHT) == 2);
	// The catch events carry the kinds, in slot order.
	CHECK(ev.items[0].type == EVENT_CAPSULE_CAUGHT && ev.items[0].data == POWER_LASER);
	CHECK(ev.items[1].type == EVENT_CAPSULE_CAUGHT && ev.items[1].data == POWER_MULTIBALL);
	CHECK(g.ball_count == 3);
}

// Send ball 0 straight down onto the paddle centre; it bounces this frame.
static void ball_onto_paddle(Game* g, int i)
{
	g->balls[i] = (Ball){ g->paddle.x, PADDLE_Y - PADDLE_H / 2.0f - BALL_R - 1.0f, 0.0f, g->speed, g->balls[i].fire, g->balls[i].unstoppable };
}

static void test_fire_charges(void)
{
	Game g;
	EventList ev = { 0 };
	start_and_launch(&g, &ev);
	g.balls[0] = (Ball){ 200.0f, 150.0f, 0.0f, -g.speed, false, false };

	// A catch puts fire on the paddle (level 1); the ball in the air does not burn.
	put_capsule_on_paddle(&g, 0, POWER_FIRE);
	step(&g, no_input(), &ev);
	CHECK(g.powers.fire_level == 1);
	CHECK(!g.balls[0].fire);

	// The next ball to bounce off the paddle takes it.
	ball_onto_paddle(&g, 0);
	step(&g, no_input(), &ev);
	CHECK(count_events(&ev, EVENT_PADDLE_HIT) == 1);
	CHECK(g.balls[0].fire == 1);
	CHECK(g.powers.fire_level == 0);

	// Its trip ends at its next paddle bounce.
	ball_onto_paddle(&g, 0);
	step(&g, no_input(), &ev);
	CHECK(!g.balls[0].fire);

	// Fire stacks: each F raises the level, up to FIRE_MAX_LEVEL; a catch at
	// the top gives points. The next ball takes the whole stack.
	g.balls[0] = (Ball){ 200.0f, 150.0f, 0.0f, -g.speed, false, false };
	for (int k = 0; k < 2; k++) {
		put_capsule_on_paddle(&g, 0, POWER_FIRE);
		step(&g, no_input(), &ev);
	}
	CHECK(g.powers.fire_level == 2);
	ball_onto_paddle(&g, 0);
	step(&g, no_input(), &ev);
	CHECK(g.balls[0].fire == 2 && g.powers.fire_level == 0);
	g.balls[0] = (Ball){ 200.0f, 150.0f, 0.0f, -g.speed, false, false };
	for (int k = 0; k < FIRE_MAX_LEVEL; k++) {
		put_capsule_on_paddle(&g, 0, POWER_FIRE);
		step(&g, no_input(), &ev);
	}
	CHECK(g.powers.fire_level == FIRE_MAX_LEVEL);
	int score = g.score;
	put_capsule_on_paddle(&g, 0, POWER_FIRE);
	step(&g, no_input(), &ev);
	CHECK(g.powers.fire_level == FIRE_MAX_LEVEL);
	CHECK(g.score == score + POWER_CAP_POINTS);

	// A split: the original keeps burning, the copies are plain.
	g.balls[0].fire = 1;
	put_capsule_on_paddle(&g, 0, POWER_MULTIBALL);
	step(&g, no_input(), &ev);
	CHECK(g.ball_count == 3);
	CHECK(g.balls[0].fire && !g.balls[1].fire && !g.balls[2].fire);

	// A new serve clears the charges and every ball's fire.
	for (int i = 1; i < g.ball_count; i++)
		g.balls[i].y = SCREEN_H + 10.0f;
	g.balls[0].y = SCREEN_H + 10.0f;
	g.balls[0].vy = 1.0f;
	for (int i = 0; i < 200 && g.state != STATE_SERVE; i++)
		step(&g, no_input(), &ev);
	CHECK(g.state == STATE_SERVE);
	CHECK(g.powers.fire_level == 0);
	for (int i = 0; i < MAX_BALLS; i++)
		CHECK(!g.balls[i].fire);
}

static void test_unstoppable_charges(void)
{
	Game g;
	EventList ev = { 0 };
	start_and_launch(&g, &ev);
	g.balls[0] = (Ball){ 200.0f, 150.0f, 0.0f, -g.speed, false, false };

	// The paddle holds one kind: a U catch replaces fire charges, and an F
	// catch replaces Unstoppable charges.
	put_capsule_on_paddle(&g, 0, POWER_FIRE);
	step(&g, no_input(), &ev);
	put_capsule_on_paddle(&g, 0, POWER_FIRE);
	step(&g, no_input(), &ev);
	CHECK(g.powers.fire_level == 2);
	put_capsule_on_paddle(&g, 0, POWER_UNSTOPPABLE);
	step(&g, no_input(), &ev);
	CHECK(g.powers.unstoppable_charges == 1 && g.powers.fire_level == 0);
	put_capsule_on_paddle(&g, 0, POWER_FIRE);
	step(&g, no_input(), &ev);
	CHECK(g.powers.fire_level == 1 && g.powers.unstoppable_charges == 0);
	put_capsule_on_paddle(&g, 0, POWER_UNSTOPPABLE);
	step(&g, no_input(), &ev);

	// The next ball takes the Unstoppable charge only.
	ball_onto_paddle(&g, 0);
	step(&g, no_input(), &ev);
	CHECK(g.balls[0].unstoppable && !g.balls[0].fire);
	CHECK(g.powers.unstoppable_charges == 0 && g.powers.fire_level == 0);

	// Split copies don't get Unstoppable.
	g.balls[0].y = 150.0f;
	g.balls[0].vy = -g.speed;
	put_capsule_on_paddle(&g, 0, POWER_MULTIBALL);
	step(&g, no_input(), &ev);
	CHECK(g.ball_count == 3);
	CHECK(g.balls[0].unstoppable && !g.balls[1].unstoppable && !g.balls[2].unstoppable);

	// The trip ends at the paddle.
	ball_onto_paddle(&g, 0);
	step(&g, no_input(), &ev);
	CHECK(!g.balls[0].unstoppable && !g.balls[0].fire);

	// Charges stop at 3; a new serve clears them and every ball's Unstoppable.
	for (int k = 0; k < 4; k++) {
		put_capsule_on_paddle(&g, 0, POWER_UNSTOPPABLE);
		step(&g, no_input(), &ev);
	}
	CHECK(g.powers.unstoppable_charges == MAX_CHARGES);
	g.balls[1].unstoppable = true;
	for (int i = 0; i < g.ball_count; i++) { g.balls[i].y = SCREEN_H + 10.0f; g.balls[i].vy = 1.0f; }
	for (int i = 0; i < 200 && g.state != STATE_SERVE; i++)
		step(&g, no_input(), &ev);
	CHECK(g.state == STATE_SERVE);
	CHECK(g.powers.unstoppable_charges == 0);
	for (int i = 0; i < MAX_BALLS; i++)
		CHECK(!g.balls[i].unstoppable);
}

static int active_shots_n(const Game* g);

// Stacking: each L during Laser adds a pair of cannons, up to 3 pairs.
static void test_laser_stacking(void)
{
	Game g;
	EventList ev = { 0 };
	start_and_launch(&g, &ev);
	for (int pairs = 1; pairs <= LASER_MAX_PAIRS + 1; pairs++) {
		g.balls[0] = (Ball){ 200.0f, 150.0f, 0.0f, -g.speed, false, false };
		g.capsules[0] = (Capsule){ true, g.paddle.x, PADDLE_Y - PADDLE_H / 2.0f - CAPSULE_H / 2.0f, POWER_LASER };
		g.powers.laser_frames = pairs == 1 ? 0 : 100;   // first catch from no Laser
		step(&g, no_input(), &ev);
		int want = pairs <= LASER_MAX_PAIRS ? pairs : LASER_MAX_PAIRS;
		CHECK(g.powers.laser_pairs == want);
		CHECK(g.powers.laser_frames == LASER_FRAMES);
		// One press fires a shot from every cannon, from distinct spots over the paddle.
		memset(g.powers.shots, 0, sizeof(g.powers.shots));
		g.balls[0].y = 150.0f;
		step(&g, press_a(), &ev);
		CHECK(active_shots_n(&g) == 2 * want);
		float xs[2 * LASER_MAX_PAIRS];
		CHECK(laser_cannons(&g, xs) == 2 * want);
		for (int i = 0; i < 2 * want; i++) {
			CHECK(xs[i] > g.paddle.x - PADDLE_W / 2.0f && xs[i] < g.paddle.x + PADDLE_W / 2.0f);
			for (int j = 0; j < i; j++)
				CHECK(xs[i] != xs[j]);
		}
	}
	// At most LASER_VOLLEYS volleys in flight, with 6 cannons too.
	memset(g.powers.shots, 0, sizeof(g.powers.shots));
	for (int k = 0; k < LASER_VOLLEYS + 1; k++) {
		g.balls[0].y = 150.0f;
		step(&g, press_a(), &ev);
		for (int i = 0; i < MAX_SHOTS; i++)
			g.powers.shots[i].y = 200.0f;   // hold the shots low so none is gone
	}
	CHECK(active_shots_n(&g) == LASER_VOLLEYS * 2 * LASER_MAX_PAIRS);
	// When Laser runs out, the cannons go.
	g.powers.laser_frames = 1;
	g.balls[0].y = 150.0f;
	step(&g, no_input(), &ev);
	CHECK(g.powers.laser_frames == 0 && g.powers.laser_pairs == 0);
}

static int active_shots(const Game* g)
{
	int n = 0;
	for (int i = 0; i < MAX_SHOTS; i++)
		if (g->powers.shots[i].active)
			n++;
	return n;
}

static void test_laser(void)
{
	Game g;
	EventList ev = { 0 };
	start_and_launch(&g, &ev);
	g.balls[0] = (Ball){ 200.0f, 150.0f, 0.0f, -g.speed, false, false };

	// Without Laser, A does nothing in Play.
	step(&g, press_a(), &ev);
	CHECK(active_shots(&g) == 0);

	// A catch starts Laser; the catch frame does not count down.
	put_capsule_on_paddle(&g, 0, POWER_LASER);
	step(&g, no_input(), &ev);
	CHECK(g.powers.laser_frames == LASER_FRAMES);

	// An A press fires two shots from the paddle's ends.
	g.balls[0].y = 150.0f;
	step(&g, press_a(), &ev);
	CHECK(active_shots(&g) == 2);
	CHECK(g.powers.laser_frames == LASER_FRAMES - 1);
	float dx = PADDLE_W / 2.0f - LASER_INSET;
	CHECK(g.powers.shots[0].x == g.paddle.x - dx);
	CHECK(g.powers.shots[1].x == g.paddle.x + dx);
	CHECK(g.powers.shots[0].y < PADDLE_Y);

	// At most 3 pairs; with fewer than 2 free slots a press does nothing.
	g.balls[0].y = 150.0f;
	step(&g, press_a(), &ev);
	g.balls[0].y = 150.0f;
	step(&g, press_a(), &ev);
	CHECK(active_shots(&g) == LASER_VOLLEYS * 2);
	g.powers.shots[5].active = false;   // room for one shot, not a pair
	g.balls[0].y = 150.0f;
	step(&g, press_a(), &ev);
	CHECK(active_shots(&g) == LASER_VOLLEYS * 2 - 1);
	CHECK(!g.powers.shots[5].active);

	// A catch during Laser sets it back to the full time.
	g.powers.laser_frames = 100;
	put_capsule_on_paddle(&g, 0, POWER_LASER);
	g.balls[0].y = 150.0f;
	step(&g, no_input(), &ev);
	CHECK(g.powers.laser_frames == LASER_FRAMES);

	// It counts only in Play: pausing freezes it.
	step(&g, docked(), &ev);
	CHECK(g.state == STATE_PAUSED);
	for (int i = 0; i < 20; i++)
		step(&g, docked(), &ev);
	CHECK(g.powers.laser_frames == LASER_FRAMES);
	step(&g, no_input(), &ev);
	CHECK(g.state == STATE_PLAY);

	// It ends on the exact frame: LASER_FRAMES Play frames after the catch.
	// (Capsules dropped by the shots above are removed, so none is caught.)
	for (int i = 0; i < LASER_FRAMES - 1; i++) {
		g.balls[0] = (Ball){ 200.0f, 150.0f, 0.0f, -g.speed, false, false };
		capsules_clear(&g);
		step(&g, no_input(), &ev);
	}
	CHECK(g.powers.laser_frames == 1);
	g.balls[0].y = 150.0f;
	capsules_clear(&g);
	step(&g, no_input(), &ev);
	CHECK(g.powers.laser_frames == 0);

	// After Laser, A fires nothing; shots in flight keep flying.
	memset(g.powers.shots, 0, sizeof(g.powers.shots));
	g.powers.shots[0] = (Shot){ true, 2.0f, 200.0f };   // left of the grid: hits nothing
	g.balls[0].y = 150.0f;
	step(&g, press_a(), &ev);
	CHECK(active_shots(&g) == 1);
	CHECK(g.powers.shots[0].y == 200.0f - SHOT_SPEED);

	// A new serve clears Laser and every shot.
	g.powers.laser_frames = 300;
	g.balls[0].y = SCREEN_H + 10.0f;
	g.balls[0].vy = 1.0f;
	for (int i = 0; i < 200 && g.state != STATE_SERVE; i++)
		step(&g, no_input(), &ev);
	CHECK(g.state == STATE_SERVE);
	CHECK(g.powers.laser_frames == 0);
	CHECK(active_shots(&g) == 0);

	// A in Serve launches and never fires, even with Laser.
	g.powers.laser_frames = 300;
	step(&g, press_a(), &ev);
	CHECK(g.state == STATE_PLAY);
	CHECK(active_shots(&g) == 0);
}

static int active_shots_n(const Game* g)
{
	return active_shots(g);
}

static void test_lives_with_multiball(void)
{
	Game g;
	EventList ev = { 0 };
	start_and_launch(&g, &ev);
	g.balls[0].y = 150.0f;
	CHECK(game_spawn_multiball(&g));
	CHECK(g.ball_count == 3);

	// Lose two balls: no life lost.
	g.balls[0].y = SCREEN_H + 10.0f; g.balls[0].vy = 1.0f;
	g.balls[1].y = SCREEN_H + 10.0f; g.balls[1].vy = 1.0f;
	g.balls[2].y = 120.0f; g.balls[2].vy = -1.0f;
	step(&g, no_input(), &ev);
	CHECK(g.ball_count == 1);
	CHECK(g.lives == START_LIVES);
	CHECK(g.state == STATE_PLAY);
	CHECK(count_events(&ev, EVENT_LIFE_LOST) == 0);

	// The last ball costs a life and removes a falling capsule.
	g.capsules[0].active = true;
	g.capsules[0].x = 50.0f;
	g.capsules[0].y = 100.0f;
	g.balls[0].y = SCREEN_H + 10.0f; g.balls[0].vy = 1.0f;
	step(&g, no_input(), &ev);
	CHECK(g.ball_count == 0);
	CHECK(g.lives == START_LIVES - 1);
	CHECK(g.state == STATE_LIFE_LOST);
	CHECK(!g.capsules[0].active);
}

void test_game(void)
{
	test_title_serve_play();
	test_lost_ball_costs_a_life();
	test_game_over_after_last_life();
	test_clearing_all_bricks_wins();
	test_level_clock();
	test_finale();
	test_docking_pauses_serve_and_play_only();
	test_speed_rises_and_survives_life_loss();
	test_fast_start();
	test_top_speed_never_passes_through();
	test_split_gives_three_balls();
	test_split_keeps_vertical_minimum();
	test_every_ball_splits_highest_first();
	test_capsule_catch();
	test_capsule_drops_from_star_brick();
	test_capsules_fall_together();
	test_capsule_kinds();
	test_fire_charges();
	test_unstoppable_charges();
	test_laser();
	test_laser_stacking();
	test_lives_with_multiball();
}
