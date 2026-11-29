// Mac tests for recording and replay (Goal 9) and the stress scene (Goal 3).
#include "test.h"

#include <string.h>

#include "core/game.h"
#include "core/physics.h"
#include "core/replay_format.h"

static Recording rec_a;
static Recording rec_b;
static uint8_t buffer[REPLAY_MAX_BYTES];

static Settings default_settings(void)
{
	Settings s = { 0 };
	s.sensitivity = 2;
	return s;
}

static void test_crank_conversion(void)
{
	CHECK(crank_to_hundredths(-0.29f) == -29);
	CHECK(crank_to_hundredths(0.29f) == 29);
	CHECK(crank_to_hundredths(0.0f) == 0);
	CHECK(crank_to_hundredths(-0.004f) == 0);
	CHECK(crank_to_hundredths(1.0f) == 100);
	CHECK(crank_to_hundredths(-12.34f) == -1234);
	CHECK(crank_to_hundredths(327.67f) == 32767);
	CHECK(crank_to_hundredths(1000.0f) == 32767);
	CHECK(crank_to_hundredths(-1000.0f) == -32767);
}

// A scripted input for frame f: start, launch, crank back and forth, dock once,
// and change the menu once.
static GameInput script_input(uint32_t f)
{
	GameInput in = { 0 };
	in.a_pressed = (f == 0 || f == 3 || f % 400 == 399);
	in.crank_hundredths = (int16_t)(((int)(f * 37) % 1201) - 600);
	in.docked = (f >= 700 && f < 720);
	in.b_pressed = (f % 97 == 0);
	return in;
}

static Settings script_menu(uint32_t f)
{
	Settings s = default_settings();
	if (f >= 1000)
		s.sensitivity = 0;
	return s;
}

// Play the script on a game, recording it like the debug build does.
static void record_script(Game* g, Recording* rec, uint32_t frames)
{
	EventList ev = { 0 };
	for (uint32_t f = 0; f < frames; f++) {
		GameInput in = script_input(f);
		Settings menu = script_menu(f);
		game_set_menu_settings(g, &menu);
		if (f == 0) {
			CHECK(g->state == STATE_TITLE);
			recording_start(rec, "test", 0, g->high_score, &menu);
		}
		recording_add_frame(rec, &in, &menu);
		game_step(g, &in, &ev);
		recording_after_step(rec, g);
	}
}

// Replay like tools/replay.c and count matching checksums.
static int replay_matches(const Recording* rec)
{
	Game g;
	EventList ev = { 0 };
	game_init(&g, rec->level, &rec->settings[0].settings, rec->high_score);
	int next = 0;
	uint32_t checked = 0;
	int matches = 0;
	for (uint32_t f = 0; f < rec->frame_count; f++) {
		while (next < rec->settings_count && rec->settings[next].frame == f)
			game_set_menu_settings(&g, &rec->settings[next++].settings);
		game_step(&g, &rec->frames[f], &ev);
		if ((f + 1) % REPLAY_CHECKSUM_EVERY == 0 && checked < rec->checksum_count)
			if (rec->checksums[checked++] == game_checksum(&g))
				matches++;
	}
	return matches;
}

static void test_round_trip(void)
{
	Game g;
	Settings s = default_settings();
	game_init(&g, 0, &s, 120);
	record_script(&g, &rec_a, 1500);
	CHECK(rec_a.frame_count == 1500);
	CHECK(rec_a.checksum_count == 6);
	CHECK(rec_a.settings_count == 2);
	CHECK(rec_a.settings[1].frame == 1000);

	// Edge values survive.
	rec_a.frames[5].crank_hundredths = -29;
	rec_a.frames[6].crank_hundredths = -32767;
	rec_a.frames[7].crank_hundredths = 32767;

	size_t len = recording_encode(&rec_a, buffer, sizeof(buffer));
	CHECK(len > 0);
	const char* err = NULL;
	CHECK(recording_decode(buffer, len, &rec_b, &err));
	CHECK(strcmp(rec_b.commit, "test") == 0);
	CHECK(rec_b.high_score == 120);
	CHECK(rec_b.frame_count == rec_a.frame_count);
	CHECK(rec_b.checksum_count == rec_a.checksum_count);
	CHECK(rec_b.settings_count == rec_a.settings_count);
	CHECK(rec_b.settings[1].settings.sensitivity == 0);
	bool same = true;
	for (uint32_t i = 0; i < rec_a.frame_count; i++) {
		const GameInput* x = &rec_a.frames[i];
		const GameInput* y = &rec_b.frames[i];
		if (x->crank_hundredths != y->crank_hundredths || x->docked != y->docked ||
		    x->a_pressed != y->a_pressed || x->b_pressed != y->b_pressed)
			same = false;
	}
	CHECK(same);
	CHECK(memcmp(rec_a.checksums, rec_b.checksums, rec_a.checksum_count * sizeof(uint32_t)) == 0);

	// Bad data is reported, not trusted.
	CHECK(!recording_decode(buffer, len - 1, &rec_b, &err));
	CHECK(err != NULL);
	buffer[0] = 'X';
	CHECK(!recording_decode(buffer, len, &rec_b, &err));
}

static void test_same_input_same_checksums(void)
{
	Game g;
	Settings s = default_settings();
	game_init(&g, 0, &s, 0);
	record_script(&g, &rec_a, 2000);
	game_init(&g, 0, &s, 0);
	record_script(&g, &rec_b, 2000);
	CHECK(rec_a.checksum_count == 8);
	CHECK(memcmp(rec_a.checksums, rec_b.checksums, rec_a.checksum_count * sizeof(uint32_t)) == 0);
	CHECK(replay_matches(&rec_a) == 8);
}

// A recording made after an earlier game (stale state at the title screen)
// still replays from a fresh game_init.
static void test_replay_after_earlier_game(void)
{
	Game g;
	EventList ev = { 0 };
	Settings s = default_settings();
	game_init(&g, 0, &s, 0);

	// An earlier game: start, launch, wreck some state, lose every life.
	GameInput a = { 0 };
	a.a_pressed = true;
	GameInput none = { 0 };
	game_step(&g, &a, &ev);
	g.score = 70;
	g.bricks[2][2].alive = false;
	g.paddle.x = 50.0f;
	for (int life = 0; life < START_LIVES; life++) {
		if (g.state == STATE_SERVE)
			game_step(&g, &a, &ev);
		g.balls[0].y = SCREEN_H + 10.0f;
		g.balls[0].vy = 1.0f;
		for (int i = 0; i <= LIFE_LOST_FRAMES + 1; i++)
			game_step(&g, &none, &ev);
	}
	CHECK(g.state == STATE_GAME_OVER);
	game_step(&g, &a, &ev);
	CHECK(g.state == STATE_TITLE);
	for (int i = 0; i < 30; i++)
		game_step(&g, &none, &ev);

	record_script(&g, &rec_a, 1000);
	CHECK(rec_a.high_score == 70);
	CHECK(replay_matches(&rec_a) == (int)rec_a.checksum_count);
}

static void test_stress_scene(void)
{
	Game g;
	EventList ev = { 0 };
	Settings s = default_settings();
	s.stress = true;
	game_init(&g, 0, &s, 0);
	GameInput a = { 0 };
	a.a_pressed = true;
	game_step(&g, &a, &ev);   // Title -> Serve
	game_step(&g, &a, &ev);   // launch
	CHECK(g.state == STATE_PLAY);
	CHECK(g.ball_count == MAX_BALLS);
	CHECK(g.speed == BALL_SPEED_MAX);

	int broken_before = g.bricks_broken;
	bool always_full = true, always_three = true;
	int most_shots = 0;
	for (int f = 0; f < 6000; f++) {
		GameInput in = { 0 };
		in.crank_hundredths = (int16_t)((f % 200) < 100 ? 300 : -300);
		game_set_menu_settings(&g, &s);
		game_step(&g, &in, &ev);
		if (g.bricks_left != BRICK_ROWS * BRICK_COLS) always_full = false;
		if (g.ball_count != MAX_BALLS) always_three = false;
		int shots = 0;
		for (int i = 0; i < MAX_SHOTS; i++)
			if (g.powers.shots[i].active)
				shots++;
		if (shots > most_shots) most_shots = shots;
		if (g.state != STATE_PLAY) break;
	}
	CHECK(g.state == STATE_PLAY);
	CHECK(always_full);
	// Every capsule slot is kept falling.
	int falling = 0;
	for (int i = 0; i < MAX_CAPSULES; i++)
		if (g.capsules[i].active)
			falling++;
	CHECK(falling == MAX_CAPSULES);
	CHECK(always_three);
	// Counted from the game, not from events: an explosion (M8) sends one event
	// for up to 9 bricks.
	CHECK(g.bricks_broken - broken_before > 100);
	// Laser fires constantly: topped up each frame (then counted down once),
	// every shot slot used.
	CHECK(g.powers.laser_frames == LASER_FRAMES - 1);
	CHECK(most_shots == MAX_SHOTS);
	// Every ball burns with Unstoppable.
	for (int i = 0; i < g.ball_count; i++)
		CHECK(g.balls[i].fire && g.balls[i].unstoppable);
	// Every kind is falling.
	int kinds[POWER_KIND_COUNT] = { 0 };
	for (int i = 0; i < MAX_CAPSULES; i++)
		kinds[g.capsules[i].power]++;
	CHECK(kinds[POWER_NONE] == 0);
	for (int k = POWER_MULTIBALL; k < POWER_KIND_COUNT; k++)
		CHECK(kinds[k] > 0);
	for (int i = 0; i < g.ball_count; i++) {
		CHECK(g.balls[i].y <= SCREEN_H);
		CHECK(g.balls[i].vx * g.balls[i].vx + g.balls[i].vy * g.balls[i].vy > 24.0f);
	}

	// Choosing Normal in the menu ends the scene.
	Settings normal = default_settings();
	game_set_menu_settings(&g, &normal);
	GameInput none = { 0 };
	game_step(&g, &none, &ev);
	CHECK(g.state == STATE_TITLE);
}

// Every power-up field is in the checksum. Update this list together with the
// fields in core/types.h (Brick, Capsule, and the power-up state from M8).
static void test_checksum_covers_powers(void)
{
	Settings s = default_settings();
	Game g;
	game_init(&g, 0, &s, 0);
	g.capsules[0] = (Capsule){ true, 100.0f, 100.0f, POWER_MULTIBALL };
	uint32_t base = game_checksum(&g);

	Game t = g;
	t.bricks[1][3].power = POWER_FIRE;
	CHECK(game_checksum(&t) != base);

	t = g;
	t.capsules[0].power = POWER_LASER;
	CHECK(game_checksum(&t) != base);

	t = g;
	t.powers.fire_charges = 1;
	CHECK(game_checksum(&t) != base);

	t = g;
	t.powers.unstoppable_charges = 1;
	CHECK(game_checksum(&t) != base);

	t = g;
	t.slow = 0.5f;
	CHECK(game_checksum(&t) != base);
	t = g;
	t.finale_frames = 3;
	CHECK(game_checksum(&t) != base);
	t = g;
	t.finale_row = 2;
	CHECK(game_checksum(&t) != base);
	t = g;
	t.finale_col = 2;
	CHECK(game_checksum(&t) != base);
	t = g;
	t.finale_hit = true;
	CHECK(game_checksum(&t) != base);

	t = g;
	t.time_frames += 1;
	CHECK(game_checksum(&t) != base);

	t = g;
	t.time_bonus = 10;
	CHECK(game_checksum(&t) != base);

	t = g;
	t.powers.laser_frames = 1;
	CHECK(game_checksum(&t) != base);

	t = g;
	t.powers.laser_pairs = 2;
	CHECK(game_checksum(&t) != base);

	t = g;
	t.powers.shots[2].active = true;
	uint32_t one_shot = game_checksum(&t);
	CHECK(one_shot != base);
	t.powers.shots[2].x = 5.0f;
	CHECK(game_checksum(&t) != one_shot);
	t.powers.shots[2].x = 0.0f;
	t.powers.shots[2].y = 5.0f;
	CHECK(game_checksum(&t) != one_shot);

	t = g;
	t.ball_count = 1;
	uint32_t one_ball = game_checksum(&t);
	t.balls[0].fire = true;
	CHECK(game_checksum(&t) != one_ball);
	t.balls[0].fire = false;
	t.balls[0].unstoppable = true;
	CHECK(game_checksum(&t) != one_ball);
}

void test_replay(void)
{
	test_crank_conversion();
	test_round_trip();
	test_same_input_same_checksums();
	test_replay_after_earlier_game();
	test_stress_scene();
	test_checksum_covers_powers();
}
