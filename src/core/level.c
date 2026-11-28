#include "core/level.h"

static bool set_error(LevelError* error, int row, int col, const char* reason)
{
	if (error) {
		error->row = row;
		error->col = col;
		error->reason = reason;
	}
	return false;
}

bool level_check(const Level* level, LevelError* error)
{
	if (level == 0)
		return set_error(error, -1, -1, "missing level");

	int capsules = 0;
	for (int row = 0; row < BRICK_ROWS; row++) {
		const char* text = level->rows[row];
		if (text == 0)
			return set_error(error, row, -1, "missing row");

		int col = 0;
		for (; text[col] != '\0'; col++) {
			if (col >= BRICK_COLS)
				return set_error(error, row, col, "row too long");
			char c = text[col];
			if (c != '.' && c != '#' && c != '*')
				return set_error(error, row, col, "unknown symbol");
			// Every capsule brick must be able to drop its capsule at the same time.
			if (c == '*' && ++capsules > MAX_CAPSULES)
				return set_error(error, row, col, "too many capsule bricks");
		}
		if (col < BRICK_COLS)
			return set_error(error, row, col, "row too short");
	}

	return true;
}

void level_load(const Level* level, Game* game)
{
	game->bricks_left = 0;
	for (int row = 0; row < BRICK_ROWS; row++) {
		for (int col = 0; col < BRICK_COLS; col++) {
			char c = level->rows[row][col];
			Brick* brick = &game->bricks[row][col];
			brick->alive = (c == '#' || c == '*');
			brick->drops_capsule = (c == '*');
			if (brick->alive)
				game->bricks_left++;
		}
	}
}
