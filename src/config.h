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
#define BRICK_GAP           2     // empty px on the right and bottom of each brick cell (drawing only)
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
#define POWER_CAP_POINTS    100   // a catch at the cap: 9 balls, or 3 charges
#define MAX_CHARGES         3     // fire or Unstoppable charges waiting on the paddle (each)

// Laser (frames, px, px/frame). See docs/designs/powerups.md §6.
#define LASER_FRAMES        500   // 10 s of Laser per catch
#define LASER_WARN_FRAMES   50    // the cannons blink during the last second
#define SHOT_SPEED          6.0f  // up; less than BRICK_H, so a shot never skips a brick
#define SHOT_W              1
#define SHOT_H              6
#define LASER_INSET         3.0f  // shots start this far in from each paddle end
#define CANNON_H            4     // the cannons stand this tall on the paddle top

// Capsule (px, px/frame). Used from M5.
#define CAPSULE_W           16.0f
#define CAPSULE_H           8.0f
#define CAPSULE_SPEED       1.2f

// State durations (frames)
#define FRAMES_PER_SECOND   50
#define LIFE_LOST_FRAMES    50
#define LEVEL_CLEAR_FRAMES  100   // 2 s, time to read the time bonus

// Level clock: each level sets its own seconds (Level.seconds). The clock
// counts Play frames only and stops at 0 without penalty. Seconds left at a
// level clear score TIME_BONUS_PER_SECOND each.
#define TIME_BONUS_PER_SECOND 10
#define LEVEL_SECONDS_MAX   999

// Effects (frames and px). See the design's polish checklist (§10).
#define FX_FLASH_FRAMES       2     // broken brick shown as a flash
#define FX_PARTICLES_MIN      6     // particles per broken brick
#define FX_PARTICLES_MAX      8
#define FX_PARTICLE_LIFE      15    // frames, at most
#define FX_PARTICLE_GRAVITY   0.15f
#define FX_SHAKE_PX           2
#define FX_SHAKE_FRAMES       4
#define FX_SQUASH_FRAMES      3     // paddle squash after a hit
#define FX_SQUASH_W           54
#define FX_SQUASH_H           4
#define FX_TRAIL_LEN          3     // trail positions per ball
#define FX_INVERT_FRAMES      2     // whole screen inverted on a lost life
#define FX_EXPLOSION_PARTICLES 12   // one burst per explosion
#define FX_BANNER_FRAMES      28    // capsule banner ("FIREBALL"): 16 sweep + 12 afterglow
#define FX_FIRE_ANIM_TICKS    3     // frames per paddle-fire animation frame

// Pool sizes
#define MAX_BALLS           9     // every ball splits in 3: 1 -> 3 -> 9
#define MAX_CAPSULES        16    // falling at once; a level may hold at most this many capsule bricks (any kind)
#define MAX_PARTICLES       64
#define MAX_SHOTS           6     // laser shots in flight: 3 pairs
#define MAX_EVENTS          96    // 9 balls can break dozens of bricks in one frame

#endif
