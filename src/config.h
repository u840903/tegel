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
#define START_LIVES         7     // the author's choice (was 3)
#define POINTS_BRICK        10
#define LIFE_BONUS          500
#define POWER_CAP_POINTS    100   // a catch at the cap: 9 balls, or 3 charges
#define MAX_CHARGES         3     // Unstoppable charges waiting on the paddle
#define FIRE_MAX_LEVEL      3     // fire stacks on the paddle up to this level; the explosion reaches this many cells out

// Laser (frames, px, px/frame). See docs/designs/powerups.md §6.
#define LASER_FRAMES        500   // 10 s of Laser per catch
#define LASER_WARN_FRAMES   50    // the cannons blink during the last second
#define SHOT_SPEED          6.0f  // up; less than BRICK_H, so a shot never skips a brick
#define SHOT_W              1
#define SHOT_H              6
#define LASER_INSET         3.0f  // shots start this far in from each paddle end
#define LASER_MAX_PAIRS     3     // each L caught during Laser adds a pair of cannons, up to 3 (6 cannons)
#define LASER_VOLLEYS       3     // at most this many volleys in flight
#define CANNON_H            4     // the cannons stand this tall on the paddle top

// Capsule (px, px/frame). Used from M5.
#define CAPSULE_W           16.0f
#define CAPSULE_H           8.0f
#define CAPSULE_SPEED       1.2f

// State durations (frames)
#define FRAMES_PER_SECOND   50
#define LIFE_LOST_FRAMES    50
#define LEVEL_CLEAR_FRAMES  150   // 3 s: the LEVEL CLEAR banner and the time bonus tally

// LEVEL CLEAR presentation (frames into the state). The banner's glow reveals
// the letters, the time bonus counts up with a tick, then a ding and a shine.
#define CLEAR_TALLY_START   20    // the tally starts counting
#define CLEAR_TALLY_FRAMES  60    // and reaches the full bonus this many frames later
#define CLEAR_TICK_EVERY    3     // a tick every this many frames while counting

// YOU WIN presentation (frames into the state): the banner, the lives bonus
// counted into the score, a ding, NEW HIGH SCORE, then PRESS A. Fireworks all along.
#define WIN_TALLY_START     24
#define WIN_TALLY_FRAMES    50
#define WIN_PRESS_A_FRAMES  100   // PRESS A shows from here (A works at any time)
#define WIN_FIREWORK_EVERY  14    // a firework burst every this many frames
#define FX_FIREWORK_PARTICLES 14

// Title screen (frames into the state): the TEGEL banner shines every
// TITLE_SHINE_EVERY frames, PRESS A blinks, sparks fly off the comet's impact.
#define TITLE_SHINE_EVERY   150
#define TITLE_BLINK_FRAMES  60    // PRESS A: one on-off cycle
#define TITLE_SPARK_EVERY   3     // a few sparks at the impact every this many frames
#define TITLE_IMPACT_X      296.0f   // where the comet meets the bricks in title.png
#define TITLE_IMPACT_Y      119.0f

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

// Speech (M11+). See docs/designs/speech.md, item 66.
#define SPEECH_ENABLED      1       // 0: silent, no player, no sample buffers
#define SPEECH_RATE         22050   // samples per second
#define SPEECH_MAX_SAMPLES  66150   // 3.0 s per word
#define SPEECH_MAX_STEPS    32      // most steps in one word
#define SPEECH_CTRL_BLOCK   64      // samples between filter updates (about 3 ms)
#define SPEECH_FADE_MS      5       // fade-in and fade-out of every word
#define SPEECH_PEAK         29204   // loudest sample after scaling: -1 dBFS of 32767
#define SPEECH_PRESENCE_HZ  3500    // the fixed 4th formant
#define SPEECH_PRESENCE_BW  300
#define SPEECH_PULSE_PCT    10      // pulse width, percent of the pitch period
#define SPEECH_B_RISE_MS    20      // the voice's rise after B's silence
#define SPEECH_T_BURST_MS   15      // T's burst of hiss
#define SPEECH_HISS_GLIDE_MS 10     // hiss fades between steps this fast (formants glide slower)
#define SPEECH_VOICE_SMOOTH_MS 4    // the voice level never jumps: it follows its target this fast (no clicks)
#define SPEECH_HISS_SMOOTH_MS 15    // the same for the hiss: a fricative fades in instead of starting hard
#define SPEECH_END_FADE_MS  40      // the voice fades out over the word's last ms, before the echo tail
#define SPEECH_MIN_BW_HZ    40      // filter widths at least this
#define SPEECH_MAX_F_PCT    45      // filter frequencies at most this percent of SPEECH_RATE
#define SPEECH_ECHO_TAIL    3       // the buffer continues for this many echo delays after the word
#define SPEECH_NOISE_SEED   0x9E3779B9u

// Voice defaults (the announcer). Names, ranges and steps: VOICE_PARAMS in speech/synth.c.
#define VOICE_PITCH_HZ      110
#define VOICE_SPEED_PCT     80
#define VOICE_HEAD_PCT      100
#define VOICE_BUZZ_PCT      30
#define VOICE_GLIDE_MS      40
#define VOICE_FALL_PCT      30
#define VOICE_STRETCH_PCT   180
#define VOICE_HISS_PCT      100
#define VOICE_GAP_MS        40
#define VOICE_ECHO_PCT      25
#define VOICE_ECHO_MS       130

// Music (src/platform/music.c; songs arranged in the Klang Studio)
#define MUSIC_VOLUME        0.5f  // music channel volume; the voice plays on the default channel at full volume
#define SFX_VOLUME          0.6f  // sound effects channel volume (paddle, brick, explosion)
#define MUSIC_LEAD_FRAMES   2     // state changes are applied this many frames before the bar line
#define MUSIC_FAST_SPEED    4.0f  // ball speed (px/frame) from which Play counts as "Fast ball"
#define MUSIC_FAST_BALLS    3     // or this many balls in play
#define MUSIC_LAST_BRICKS   6     // bricks left at or below which Play counts as "Last brick"

// Last-brick finale (docs/designs/finale.md): slow motion, zoom, a big explosion.
#define FINALE_LOOKAHEAD    25    // frames ahead the core looks for a hit on the last brick
#define FINALE_SLOW         0.75f // slow motion at its deepest: things move 1 - this per frame (quarter speed)
#define FINALE_EASE_FRAMES  20    // frames to ease into, and out of, slow motion
#define FINALE_MAX_FRAMES   160   // a finale that hasn't hit by then ends (the ball missed)
#define FINALE_OUT_FRAMES   0     // LEVEL CLEAR waits this long after a finale hit (0: cut straight to it, the author's choice)
#define FINALE_ZOOM_MAX     3.0f  // the camera's closest zoom
#define FX_FINALE_PARTICLES 48
#define FX_FINALE_SHAKE_PX  6
#define FX_FINALE_SHAKE_FRAMES 16
#define FX_RING_FRAMES      30    // the shockwave ring grows this long

// Pool sizes
#define MAX_BALLS           9     // every ball splits in 3: 1 -> 3 -> 9
#define MAX_CAPSULES        16    // falling at once; a level may hold at most this many capsule bricks (any kind)
#define MAX_PARTICLES       64
#define MAX_SHOTS           18    // laser shots in flight: 3 volleys of up to 6
#define MAX_EVENTS          96    // 9 balls can break dozens of bricks in one frame

#endif
