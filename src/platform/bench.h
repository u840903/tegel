// Bench builds (`make bench`): the game starts Stress by itself, times each
// part of every frame for BENCH_FRAMES Play frames, writes bench.txt to the
// game's data folder and stops. tools/bench.sh installs it, waits and copies
// the result back. In other builds every call is empty.
#ifndef TEGEL_PLATFORM_BENCH_H
#define TEGEL_PLATFORM_BENCH_H

#include "core/types.h"

// The parts of a frame, in order. bench_mark(BENCH_X) marks the end of part X.
typedef enum {
	BENCH_CORE,      // input and game_step
	BENCH_FX,        // fx_frame
	BENCH_AUDIO,     // speech, music, sound effects
	BENCH_SYNC_BRICKS,   // render_sync: the paddle sprite and the brick layer
	BENCH_SYNC,      // render_sync before the sprites: score bar, camera
	BENCH_SPRITES,   // updateAndDrawSprites
	BENCH_OV_BANNER,     // overlay: the capsule banner
	BENCH_OV_PADDLE,     // overlay: cannons and paddle charges
	BENCH_OV_SHOTS,      // overlay: laser shots
	BENCH_OV_CAPSULES,   // overlay: falling capsules
	BENCH_OV_BALLS,      // overlay: balls and trails
	BENCH_OVERLAY,   // overlay: particles and the rest
	BENCH_END,       // the debug overlay and the rest of the frame
	BENCH_PARTS
} BenchPart;

// Timers inside a part (they overlap the parts above): start and stop around
// a piece of code; the totals are reported separately.
typedef enum { BENCH_T_SCOREBAR, BENCH_TIMERS } BenchTimer;

#ifdef TEGEL_BENCH
void bench_timer_start(BenchTimer t);
void bench_timer_stop(BenchTimer t);
void bench_init(Settings* menu);
void bench_input(const Game* game, GameInput* input);
void bench_mark(BenchPart part);
void bench_frame_end(const Game* game);
#else
static inline void bench_timer_start(BenchTimer t) { (void)t; }
static inline void bench_timer_stop(BenchTimer t) { (void)t; }
static inline void bench_init(Settings* menu) { (void)menu; }
static inline void bench_input(const Game* game, GameInput* input) { (void)game; (void)input; }
static inline void bench_mark(BenchPart part) { (void)part; }
static inline void bench_frame_end(const Game* game) { (void)game; }
#endif

#endif
