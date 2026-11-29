// Levels are compiled-in character grids. Pure C, tested on the Mac.
#ifndef TEGEL_LEVEL_H
#define TEGEL_LEVEL_H

#include "core/types.h"

// Symbols: '.' empty, '#' plain brick, and capsule bricks: '*' multiball,
// 'F' Fireball, 'U' Unstoppable, 'L' Laser. Every symbol except '.' is a brick.
typedef struct {
	const char* name;
	const char* rows[BRICK_ROWS];
	int seconds;          // the level clock, 1..LEVEL_SECONDS_MAX
} Level;

typedef struct {
	int row;              // 0-based; -1 if not about a row
	int col;              // 0-based; -1 if not about a column
	const char* reason;
} LevelError;

// Check a level's shape and symbols. Returns false and fills *error on the first problem.
bool level_check(const Level* level, LevelError* error);

// Fill the game's brick grid from a level and set the level clock. The level
// must pass level_check.
void level_load(const Level* level, Game* game);

#endif
