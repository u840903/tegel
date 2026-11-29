// The Voice test screen (debug builds only): plays the words, changes the
// voice-wide settings live, and plays a hidden random word for the
// recognition test. See docs/designs/speech.md, §6 and item 77.
#ifndef TEGEL_VOICETEST_H
#define TEGEL_VOICETEST_H

#include <stdbool.h>

#include "pd_api.h"

#ifdef TEGEL_DEBUG

void voicetest_init(LCDFont* small_font, LCDFont* game_font);
bool voicetest_active(void);
void voicetest_set_active(bool on);
// Read the buttons, act, and draw the screen. Called instead of the game while active.
void voicetest_frame(void);

#else

static inline void voicetest_init(LCDFont* small_font, LCDFont* game_font)
{
	(void)small_font;
	(void)game_font;
}
static inline bool voicetest_active(void) { return false; }
static inline void voicetest_set_active(bool on) { (void)on; }
static inline void voicetest_frame(void) {}

#endif

#endif
