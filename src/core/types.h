// Game data model. Plain C, no Playdate types, so it compiles in Mac tests.
#ifndef TEGEL_TYPES_H
#define TEGEL_TYPES_H

#include <stdbool.h>
#include <stdint.h>

#include "config.h"

// One frame of input. The crank change is kept in whole hundredths of a
// degree so live play and replay use identical numbers.
typedef struct {
	int16_t crank_hundredths;
	bool docked;
	bool a_pressed;
	bool b_pressed;
} GameInput;

// Menu settings. The game copies them on each entry to Serve.
typedef struct {
	uint8_t sensitivity;   // 0 = Low, 1 = Mid, 2 = High
	bool fast_start;       // debug: start at top speed (M2)
	bool stress;           // debug: stress scene (M2.5)
} Settings;

typedef struct {
	float x, y;    // centre
	float vx, vy;  // px/frame; length equals the game speed
} Ball;

typedef struct {
	float x;       // centre; y is PADDLE_Y
} Paddle;

// What a capsule brick drops. A plain brick holds POWER_NONE. A capsule is
// never created with POWER_NONE; one that exists anyway is ignored.
// See docs/designs/powerups.md.
typedef enum {
	POWER_NONE,
	POWER_MULTIBALL,
	POWER_FIRE,
	POWER_THRU,
	POWER_LASER,
	POWER_KIND_COUNT,
} PowerKind;

typedef struct {
	bool alive;
	uint8_t power;   // PowerKind
} Brick;

typedef struct {
	bool active;
	float x, y;
	uint8_t power;   // PowerKind of the brick it fell from
} Capsule;

typedef enum {
	EVENT_BRICK_BROKEN,
	EVENT_PADDLE_HIT,
	EVENT_LIFE_LOST,
	EVENT_GAME_ENDED,
	EVENT_CAPSULE_CAUGHT,   // at (paddle x, paddle y)
} EventType;

typedef struct {
	EventType type;
	float x, y;
} Event;

typedef struct {
	Event items[MAX_EVENTS];
	int count;
	int dropped;
} EventList;

typedef enum {
	STATE_TITLE,
	STATE_SERVE,
	STATE_PLAY,
	STATE_PAUSED,
	STATE_LIFE_LOST,
	STATE_LEVEL_CLEAR,
	STATE_GAME_OVER,
	STATE_WIN,
} GameState;

typedef struct {
	GameState state;
	GameState paused_from;
	int state_timer;            // frames spent in the current state

	Settings settings;          // snapshot taken on entry to Serve
	Settings menu_settings;     // what the menu currently says

	Paddle paddle;
	Ball balls[MAX_BALLS];
	int ball_count;
	float speed;                // px/frame, shared by all balls

	Brick bricks[BRICK_ROWS][BRICK_COLS];
	int bricks_left;
	int bricks_broken;
	Capsule capsules[MAX_CAPSULES];   // slots; any number may fall at once

	int score;
	int high_score;
	bool new_high_score;
	int lives;
	int level;
} Game;

static inline void events_clear(EventList* list)
{
	list->count = 0;
}

static inline void events_push(EventList* list, EventType type, float x, float y)
{
	if (list->count >= MAX_EVENTS) {
		list->dropped++;
		return;
	}
	list->items[list->count].type = type;
	list->items[list->count].x = x;
	list->items[list->count].y = y;
	list->count++;
}

#endif
