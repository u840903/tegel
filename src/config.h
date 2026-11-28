// Tuning numbers. When the design doc and this file disagree, this file wins.
// Positions are sprite centres; speeds are px per frame (50 frames per second).
#ifndef TEGEL_CONFIG_H
#define TEGEL_CONFIG_H

// Screen and walls (px)
#define SCREEN_W            400.0f
#define SCREEN_H            240.0f
#define SCOREBAR_H          16.0f
#define WALL_TOP            16.0f   // the top wall sits under the score bar

// Bricks (px). Used from M2.
#define BRICK_COLS          16
#define BRICK_ROWS          8
#define BRICK_W             24.0f
#define BRICK_H             10.0f
#define BRICK_TOP           32.0f   // top edge of the first row
#define BRICK_SIDE          8.0f    // left and right margin

// Paddle (px)
#define PADDLE_W            48.0f
#define PADDLE_H            6.0f
#define PADDLE_Y            224.0f  // centre

// Ball (px, px/frame)
#define BALL_R              3.0f
#define BALL_SPEED_START    2.5f
#define BALL_SPEED_STEP     0.25f   // added every BALL_SPEED_STEP_BRICKS bricks (M2)
#define BALL_SPEED_STEP_BRICKS 10
#define BALL_SPEED_MAX      5.0f    // top speed
#define SUBSTEP_MAX         2.5f    // a ball never moves further than this per sub-step
#define MIN_VY_RATIO        0.3f    // |vy| >= MIN_VY_RATIO * speed after every bounce

// Crank (px per degree)
#define SENS_LOW            1.0f
#define SENS_MID            1.5f
#define SENS_HIGH           2.0f
#define SENS_DEFAULT_INDEX  2       // High (author choice after M1)
#define BOOST_THRESHOLD_DEG 10.0f   // degrees per frame before boost kicks in
#define BOOST_FACTOR        1.5f    // each degree beyond the threshold counts this much
#define CRANK_BOOST         1       // always on (author choice after M1)

// D-pad fallback, used only if the crank fails the M1 test (px/frame)
#define DPAD_SPEED          6.0f

// Rules (M2+)
#define START_LIVES         3
#define POINTS_BRICK        10
#define LIFE_BONUS          500
#define CAPSULE_CAP_POINTS  100

// Capsule (px, px/frame). Used from M5.
#define CAPSULE_W           12.0f
#define CAPSULE_H           6.0f
#define CAPSULE_SPEED       1.2f

// State durations (frames)
#define LIFE_LOST_FRAMES    50
#define LEVEL_CLEAR_FRAMES  50

// Pool sizes
#define MAX_BALLS           3
#define MAX_PARTICLES       64
#define MAX_EVENTS          32

#endif
