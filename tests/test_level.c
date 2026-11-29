// Mac tests for level data (Goal 8).
#include "test.h"

#include <string.h>

#include "core/level.h"
#include "levels/level_list.h"

static void test_all_levels_pass_check(void)
{
	CHECK(LEVEL_COUNT >= 1);
	for (int i = 0; i < LEVEL_COUNT; i++) {
		LevelError err = { 0, 0, 0 };
		bool ok = level_check(LEVELS[i], &err);
		if (!ok)
			fprintf(stderr, "%s: row %d col %d: %s\n", LEVELS[i]->name, err.row, err.col, err.reason);
		CHECK(ok);
	}
}

static Level good_level(void)
{
	Level l = { "test", {
		"################", "################", "################", "################",
		"################", "################", "################", "################",
	}, 120 };
	return l;
}

static void test_bad_levels_are_reported(void)
{
	LevelError err;

	Level unknown = good_level();
	unknown.rows[3] = "#####x##########";
	CHECK(!level_check(&unknown, &err));
	CHECK(err.row == 3);
	CHECK(err.col == 5);
	CHECK(strcmp(err.reason, "unknown symbol") == 0);

	Level short_row = good_level();
	short_row.rows[6] = "##########";
	CHECK(!level_check(&short_row, &err));
	CHECK(err.row == 6);
	CHECK(err.col == 10);
	CHECK(strcmp(err.reason, "row too short") == 0);

	Level long_row = good_level();
	long_row.rows[0] = "#################";
	CHECK(!level_check(&long_row, &err));
	CHECK(err.row == 0);
	CHECK(err.col == 16);

	Level many = good_level();
	many.rows[0] = "****************";
	many.rows[1] = "*###############";
	CHECK(!level_check(&many, &err));
	CHECK(err.row == 1 && err.col == 0);
	CHECK(strcmp(err.reason, "too many capsule bricks") == 0);

	Level no_clock = good_level();
	no_clock.seconds = 0;
	CHECK(!level_check(&no_clock, &err));
	CHECK(strcmp(err.reason, "clock seconds out of range") == 0);
	no_clock.seconds = LEVEL_SECONDS_MAX + 1;
	CHECK(!level_check(&no_clock, &err));
	no_clock.seconds = LEVEL_SECONDS_MAX;
	CHECK(level_check(&no_clock, &err));

	Level missing = good_level();
	missing.rows[7] = 0;
	CHECK(!level_check(&missing, &err));
	CHECK(err.row == 7);
	CHECK(strcmp(err.reason, "missing row") == 0);
}

static void test_level_load_counts_bricks(void)
{
	Game g;
	memset(&g, 0, sizeof(g));
	level_load(&LEVEL_01, &g);

	int alive = 0;
	int kinds[POWER_KIND_COUNT] = { 0 };
	for (int r = 0; r < BRICK_ROWS; r++)
		for (int c = 0; c < BRICK_COLS; c++)
			if (g.bricks[r][c].alive) {
				alive++;
				kinds[g.bricks[r][c].power]++;
			}
	CHECK(alive == g.bricks_left);
	CHECK(alive == 70);
	// 2 capsule bricks of each kind.
	for (int k = POWER_MULTIBALL; k < POWER_KIND_COUNT; k++)
		CHECK(kinds[k] == 2);
}

static void test_level_letters(void)
{
	Level l = good_level();
	l.rows[0] = "#*FUL.##########";
	LevelError err;
	CHECK(level_check(&l, &err));

	Game g;
	memset(&g, 0, sizeof(g));
	level_load(&l, &g);
	static const uint8_t expect[5] = { POWER_NONE, POWER_MULTIBALL, POWER_FIRE, POWER_UNSTOPPABLE, POWER_LASER };
	for (int c = 0; c < 5; c++) {
		CHECK(g.bricks[0][c].alive);
		CHECK(g.bricks[0][c].power == expect[c]);
	}
	CHECK(!g.bricks[0][5].alive);
	CHECK(g.bricks_left == BRICK_ROWS * BRICK_COLS - 1);

	// Lower case is not a power-up letter.
	l.rows[0] = "#f##############";
	CHECK(!level_check(&l, &err));
	CHECK(strcmp(err.reason, "unknown symbol") == 0);

	// The capsule-brick limit counts every kind.
	Level many = good_level();
	many.rows[0] = "****FFFFUUUULLLL";
	CHECK(level_check(&many, &err));
	many.rows[1] = "L###############";
	CHECK(!level_check(&many, &err));
	CHECK(strcmp(err.reason, "too many capsule bricks") == 0);
}

void test_level(void)
{
	test_all_levels_pass_check();
	test_bad_levels_are_reported();
	test_level_load_counts_bricks();
	test_level_letters();
}
