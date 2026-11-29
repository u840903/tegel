// Paddle and ball movement and collision. Pure C, tested on the Mac.
#ifndef TEGEL_PHYSICS_H
#define TEGEL_PHYSICS_H

#include "core/types.h"

// Paddle bounce directions: unit vectors from -60 to +60 degrees from straight
// up, in 10 degree steps. Index 6 is straight up. Negative x is left.
#define BOUNCE_DIR_COUNT 13
extern const float BOUNCE_DIRS[BOUNCE_DIR_COUNT][2];

// Centre of the brick in a grid cell.
static inline float brick_center_x(int col)
{
	return BRICK_SIDE + (float)col * BRICK_W + BRICK_W / 2.0f;
}

static inline float brick_center_y(int row)
{
	return BRICK_TOP + (float)row * BRICK_H + BRICK_H / 2.0f;
}

static inline int floor_to_int(float v)
{
	int i = (int)v;
	return v < (float)i ? i - 1 : i;
}

// The grid column and row under a point, rounded down. They may be outside the grid.
static inline int brick_col_at(float x)
{
	return floor_to_int((x - BRICK_SIDE) / BRICK_W);
}

static inline int brick_row_at(float y)
{
	return floor_to_int((y - BRICK_TOP) / BRICK_H);
}

// The grid cell under a point. False if the point is outside the grid.
static inline bool brick_at(float x, float y, int* row, int* col)
{
	*row = brick_row_at(y);
	*col = brick_col_at(x);
	return *row >= 0 && *row < BRICK_ROWS && *col >= 0 && *col < BRICK_COLS;
}

// Sensitivity in px per degree for a Settings.sensitivity index.
float physics_sensitivity(uint8_t index);

// Move the paddle by the crank change, applying sensitivity and boost (CRANK_BOOST),
// and clamp it inside the walls.
void paddle_apply_crank(Paddle* paddle, int16_t crank_hundredths, const Settings* settings);

// Move ball i by one frame at the game speed. Handles walls, bricks and the paddle.
// Breaking a brick updates the grid, bricks_left, bricks_broken and the score.
// Returns true while the ball is still in play, false once it is lost.
bool ball_step(Game* game, int i, EventList* events);

// Launch a ball resting on the paddle straight up at the given speed.
void ball_launch(Ball* ball, float paddle_x, float speed);

// Make sure |vy| is at least MIN_VY_RATIO * speed, keeping the speed.
void physics_enforce_min_vy(Ball* ball, float speed);

// Split every ball into three: itself plus copies turned +20 and -20 degrees.
// If MAX_BALLS cuts it short, the highest balls split first (smallest y; on a
// tie, the lowest index). False if no split happened (no balls, or already at
// MAX_BALLS).
bool game_spawn_multiball(Game* game);

// Fireball: break the brick at (row, col) and every living brick in the square
// block reaching `reach` cells around it (1: 3x3, 2: 5x5, 3: 7x7), row by row
// and left to right, without events of their own. Pushes one EVENT_EXPLOSION
// at the centre with the map of the cells that broke. Bricks broken this way
// never explode in turn.
void explode(Game* game, int row, int col, int reach, EventList* events);

// Laser: move every shot up SHOT_SPEED. A shot whose top passes WALL_TOP is
// gone. Otherwise the living brick under its top end, if any, breaks (with an
// EVENT_BRICK_BROKEN) and the shot is gone. Shots pass through balls and capsules.
void shots_step(Game* game, EventList* events);

// Laser: the cannons' x positions (each pair symmetric about the paddle's
// centre, outermost first). Writes them to xs and returns how many: 2 per pair
// (laser_pairs; at least one pair).
int laser_cannons(const Game* game, float xs[2 * LASER_MAX_PAIRS]);

// Laser: fire one shot from every cannon into the first free slots. False (and
// nothing fired) if that would put more than LASER_VOLLEYS volleys in flight.
bool shots_fire(Game* game);

// Move the falling capsules. Writes the kind of each capsule the paddle caught
// this frame to caught[], in slot order, and returns how many. A capsule with
// POWER_NONE is removed when it touches the paddle but not reported.
int capsule_step(Game* game, uint8_t caught[MAX_CAPSULES]);

// Start a capsule of the given kind falling from (x, y) in the first free
// slot. False if every slot is in use.
bool capsule_spawn(Game* game, float x, float y, PowerKind power);

// Remove every falling capsule.
void capsules_clear(Game* game);

// True if two axis-aligned rectangles (centre and size) overlap.
bool rects_overlap(float ax, float ay, float aw, float ah, float bx, float by, float bw, float bh);

// True if a circle overlaps an axis-aligned rectangle given by its centre and size.
bool circle_overlaps_rect(float cx, float cy, float r, float rx, float ry, float rw, float rh);

#endif
