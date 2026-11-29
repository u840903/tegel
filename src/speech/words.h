// The words the game can say, as lists of phoneme steps. Plain C, tested on the Mac.
// See docs/designs/speech.md, item 68.
#ifndef TEGEL_WORDS_H
#define TEGEL_WORDS_H

#include <stdbool.h>

#include "speech/phonemes.h"

// The word list, written once. Adding a word: add it here and give it steps in words.c.
#define SPEECH_WORDS(X) X(MULTIBALL) X(FIREBALL) X(UNSTOPPABLE) X(LASER)

// SPEECH_NONE is first and negative: SPEECH_MULTIBALL stays 0, and the enum is signed.
#define SPEECH_WORD_ENUM(name) SPEECH_##name,
typedef enum { SPEECH_NONE = -1, SPEECH_WORDS(SPEECH_WORD_ENUM) SPEECH_WORD_COUNT } SpeechWord;
#undef SPEECH_WORD_ENUM

enum {
	STEP_STRETCH = 1,   // "BALL" vowel and final L: length scaled by VOICE_STRETCH_PCT
	STEP_GAP = 2,       // the silence before "BALL": length is VOICE_GAP_MS
};

typedef struct {
	PhonemeId phoneme;
	int ms;          // 0 = the phoneme's normal length; otherwise 10-1000
	int pitch_pct;   // pitch target, percent of base (50-200)
	int level_pct;   // step level (0-200; 0 is silent)
	int flags;       // STEP_STRETCH, STEP_GAP
} WordStep;

typedef struct {
	int step;             // the bad step's index; -1 for the whole word
	const char* reason;   // a string literal
} WordError;

const WordStep* speech_word_steps(SpeechWord w, int* count);
const char* speech_word_name(SpeechWord w);

// Check a word's steps. Returns false and fills *error on the first problem.
bool speech_word_check(const WordStep* steps, int count, WordError* error);

#endif
