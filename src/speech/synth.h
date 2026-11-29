// The formant synthesizer: renders a word into 16-bit samples. Plain C, tested
// on the Mac, never allocates. See docs/designs/speech.md, item 69.
#ifndef TEGEL_SYNTH_H
#define TEGEL_SYNTH_H

#include <stdbool.h>
#include <stdint.h>

#include "speech/words.h"

typedef enum {
	VP_PITCH, VP_SPEED, VP_HEAD, VP_BUZZ, VP_GLIDE, VP_FALL,
	VP_STRETCH, VP_HISS, VP_GAP, VP_ECHO, VP_ECHO_MS, VP_COUNT
} VoiceParamId;

// One voice-wide setting: its label on the Voice screen, its config.h name,
// its default and its test-screen range and step.
typedef struct {
	const char* label;
	const char* define;
	int def, min, max, step;
} VoiceParam;

extern const VoiceParam VOICE_PARAMS[VP_COUNT];

typedef struct {
	int value[VP_COUNT];
} Voice;

// Fill a voice with the defaults from config.h.
void voice_default(Voice* v);

// The word's full length in samples (word plus echo tail), even if it is
// over SPEECH_MAX_SAMPLES.
int speech_word_length(SpeechWord w, const Voice* v);

// Render a word into out[0, n) and return n, the full length or max if that is
// smaller. *cut tells whether the word was cut. max is clamped to SPEECH_MAX_SAMPLES.
int speech_render(SpeechWord w, const Voice* v, int16_t* out, int max, bool* cut);

#endif
