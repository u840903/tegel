#include "core/level.h"

// The power-up a level symbol holds, or -1 for a symbol that is not a brick.
static int symbol_power(char c)
{
	switch (c) {
	case '#': return POWER_NONE;
	case '*': return POWER_MULTIBALL;
	case 'F': return POWER_FIRE;
	case 'U': return POWER_UNSTOPPABLE;
	case 'L': return POWER_LASER;
	default: return -1;
	}
}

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
			int power = symbol_power(c);
			if (c != '.' && power < 0)
				return set_error(error, row, col, "unknown symbol");
			// Every capsule brick must be able to drop its capsule at the same time.
			if (power > POWER_NONE && ++capsules > MAX_CAPSULES)
				return set_error(error, row, col, "too many capsule bricks");
		}
		if (col < BRICK_COLS)
			return set_error(error, row, col, "row too short");
	}
	if (level->seconds < 1 || level->seconds > LEVEL_SECONDS_MAX)
		return set_error(error, -1, -1, "clock seconds out of range");

	return true;
}

void level_load(const Level* level, Game* game)
{
	game->time_frames = level->seconds * FRAMES_PER_SECOND;
	game->bricks_left = 0;
	for (int row = 0; row < BRICK_ROWS; row++) {
		for (int col = 0; col < BRICK_COLS; col++) {
			char c = level->rows[row][col];
			Brick* brick = &game->bricks[row][col];
			int power = symbol_power(c);
			brick->alive = power >= 0;
			brick->power = (uint8_t)(power > 0 ? power : POWER_NONE);
			if (brick->alive)
				game->bricks_left++;
		}
	}
}
