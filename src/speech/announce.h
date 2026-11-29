// When the game speaks: the capsule-to-word table and the speaking rule, as
// pure functions the Mac tests can check. See docs/designs/speech.md, item 73.
// The only file in src/speech/ that knows the game's types.
#ifndef TEGEL_ANNOUNCE_H
#define TEGEL_ANNOUNCE_H

#include <stdbool.h>

#include "core/types.h"
#include "speech/words.h"

// The word for a caught capsule kind, or SPEECH_NONE.
SpeechWord speech_word_for_power(int power);

// The word of the last capsule catch in this frame's events that has one, or SPEECH_NONE.
SpeechWord speech_pick(const EventList* events);

// Speak `caught` now? True when it is a word and differs from the playing one.
bool speech_should_play(SpeechWord playing, SpeechWord caught);

#endif
