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
	} };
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

	int alive = 0, capsule = 0;
	for (int r = 0; r < BRICK_ROWS; r++)
		for (int c = 0; c < BRICK_COLS; c++) {
			if (g.bricks[r][c].alive) alive++;
			if (g.bricks[r][c].drops_capsule) capsule++;
		}
	CHECK(alive == g.bricks_left);
	CHECK(alive == 70);
	CHECK(capsule == 6);
}

void test_level(void)
{
	test_all_levels_pass_check();
	test_bad_levels_are_reported();
	test_level_load_counts_bricks();
}
