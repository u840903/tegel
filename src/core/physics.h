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

// Move the falling capsules. Returns how many the paddle caught this frame.
int capsule_step(Game* game);

// Start a capsule falling from (x, y) in the first free slot. False if every
// slot is in use.
bool capsule_spawn(Game* game, float x, float y);

// Remove every falling capsule.
void capsules_clear(Game* game);

// True if two axis-aligned rectangles (centre and size) overlap.
bool rects_overlap(float ax, float ay, float aw, float ah, float bx, float by, float bw, float bh);

// True if a circle overlaps an axis-aligned rectangle given by its centre and size.
bool circle_overlaps_rect(float cx, float cy, float r, float rx, float ry, float rw, float rh);

#endif
