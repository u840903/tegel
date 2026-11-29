// Debug tools: frame timing, the overlay, and input recording.
// Compiled only with TEGEL_DEBUG; in release builds every call is an empty stub.
// See docs/designs/tegel.md, Technical Plan §12.
#ifndef TEGEL_DEBUG_H
#define TEGEL_DEBUG_H

#include "core/types.h"
#include "pd_api.h"

#ifdef TEGEL_DEBUG

void debug_init(LCDFont* game_font);

// Call first thing in update(): measures the time between update starts.
void debug_frame_start(void);

// Call just before game_step: starts a recording on Title + A, then records the input.
void debug_before_step(const Game* game, const GameInput* input, const Settings* menu);

// Call just after game_step: checksums, and saves the recording when the game ends.
void debug_after_step(const Game* game, const EventList* events);

// Call last in update(): measures work time and refreshes the overlay.
void debug_frame_end(const Game* game, const GameInput* input);

// Show or hide the overlay. Also resets the frame counters.
void debug_set_overlay(bool on);

// Don't count the next frame's timing (e.g. after a slow file write).
void debug_skip_frame_timing(void);

void debug_on_pause(void);
void debug_on_resume(void);
void debug_on_terminate(void);

// The overlay's small font (also used by the Voice screen).
LCDFont* debug_small_font(void);

#else

static inline void debug_init(LCDFont* game_font) { (void)game_font; }
static inline void debug_frame_start(void) {}
static inline void debug_before_step(const Game* game, const GameInput* input, const Settings* menu)
{
	(void)game; (void)input; (void)menu;
}
static inline void debug_after_step(const Game* game, const EventList* events)
{
	(void)game; (void)events;
}
static inline void debug_frame_end(const Game* game, const GameInput* input)
{
	(void)game; (void)input;
}
static inline void debug_skip_frame_timing(void) {}
static inline void debug_on_pause(void) {}
static inline void debug_on_resume(void) {}
static inline void debug_on_terminate(void) {}
static inline LCDFont* debug_small_font(void) { return NULL; }

#endif

#endif
