// The voice: renders the words at start-up and plays them on catches.
// See docs/designs/speech.md, items 74-75.
#ifndef TEGEL_SPEECH_H
#define TEGEL_SPEECH_H

#include <stdbool.h>

#include "core/types.h"
#include "speech/synth.h"
#include "speech/words.h"

// Render both words and create the player. Called once from kEventInit.
void speech_init(void);

// Once per frame, after fx_frame: speak this frame's catch, by the rule.
void speech_frame(const Game* game, const EventList* events);

// Stop whatever plays and play `w` from the start. Does not apply the rule.
void speech_play(SpeechWord w);

// Stop the voice (system menu, lock).
void speech_stop(void);

// Debug Voice screen only, while the game is frozen: re-render both words
// with `v`. Returns true if either was cut.
bool speech_set_voice(const Voice* v);

// Whether the last render of either word was cut.
bool speech_was_cut(void);

#endif
