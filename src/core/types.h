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
	bool fire;     // burning for this trip (until its next paddle bounce)
	bool unstoppable;     // breaks bricks without bouncing, for this trip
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
	POWER_UNSTOPPABLE,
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
	EVENT_CAPSULE_CAUGHT,   // at (paddle x, paddle y); data is the PowerKind
	EVENT_EXPLOSION,        // at the centre brick; data says which cells broke
} EventType;

typedef struct {
	EventType type;
	float x, y;
	// EVENT_EXPLOSION: the cells that broke, bit (dr+1)*3 + (dc+1) for row
	// offset dr and column offset dc from the centre.
	// EVENT_CAPSULE_CAUGHT: the caught PowerKind. 0 for other events.
	uint16_t data;
} Event;

typedef struct {
	Event items[MAX_EVENTS];
	int count;
	int dropped;
} EventList;

// A laser shot; x, y is its centre. It flies straight up.
typedef struct {
	bool active;
	float x, y;
} Shot;

// Power-up state carried by the paddle. See docs/designs/powerups.md.
// Every field here is in the checksum: when adding one, add it to mix_powers
// (core/replay_format.c) and to test_checksum_covers_powers (tests/test_replay.c).
// Covered now: fire_charges, unstoppable_charges, laser_frames, laser_pairs, shots (active,
// x, y), Ball.fire, Ball.unstoppable.
typedef struct {
	int fire_charges;   // 0..MAX_CHARGES
	int unstoppable_charges;   // 0..MAX_CHARGES
	int laser_frames;   // Play frames of Laser left, 0..LASER_FRAMES
	int laser_pairs;    // pairs of cannons while Laser lasts, 1..LASER_MAX_PAIRS; 0 without Laser
	Shot shots[MAX_SHOTS];
} Powers;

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
	Powers powers;

	// Last-brick finale (docs/designs/finale.md). Every field is in the checksum.
	float slow;                 // slow motion: 0 normal .. FINALE_SLOW; things move 1 - slow per frame
	int finale_frames;          // Play frames since the finale began; 0 = none
	int finale_row, finale_col; // the last brick's cell while a finale runs
	bool finale_hit;            // the last brick broke during the finale: LEVEL CLEAR waits FINALE_OUT_FRAMES

	int time_frames;            // level clock: Play frames left, stops at 0
	int time_bonus;             // points from the clock at the last level clear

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

static inline void events_push_data(EventList* list, EventType type, float x, float y, uint16_t data)
{
	if (list->count >= MAX_EVENTS) {
		list->dropped++;
		return;
	}
	list->items[list->count] = (Event){ type, x, y, data };
	list->count++;
}

static inline void events_push(EventList* list, EventType type, float x, float y)
{
	events_push_data(list, type, x, y, 0);
}

#endif
