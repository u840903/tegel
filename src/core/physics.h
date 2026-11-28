// Paddle and ball movement and collision. Pure C, tested on the Mac.
#ifndef TEGEL_PHYSICS_H
#define TEGEL_PHYSICS_H

#include "core/types.h"

// Paddle bounce directions: unit vectors from -60 to +60 degrees from straight
// up, in 10 degree steps. Index 6 is straight up. Negative x is left.
#define BOUNCE_DIR_COUNT 13
extern const float BOUNCE_DIRS[BOUNCE_DIR_COUNT][2];

// Sensitivity in px per degree for a Settings.sensitivity index.
float physics_sensitivity(uint8_t index);

// Move the paddle by the crank change, applying sensitivity and boost (CRANK_BOOST),
// and clamp it inside the walls.
void paddle_apply_crank(Paddle* paddle, int16_t crank_hundredths, const Settings* settings);

// Move ball i by one frame at the game speed. Handles walls and the paddle.
// Returns true while the ball is still in play, false once it is lost.
bool ball_step(Game* game, int i, EventList* events);

// Launch a ball resting on the paddle straight up at the given speed.
void ball_launch(Ball* ball, float paddle_x, float speed);

// Make sure |vy| is at least MIN_VY_RATIO * speed, keeping the speed.
void physics_enforce_min_vy(Ball* ball, float speed);

#endif
