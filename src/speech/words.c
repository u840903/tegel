#include "speech/words.h"

#include "config.h"

// Starting values, tuned by ear. The silence step keeps the previous step's
// pitch. The L steps use level 80 so the L is quieter than the vowels around it.
static const WordStep MULTIBALL_STEPS[] = {
	{ PH_M,   0, 105, 100, 0 },
	{ PH_AH,  0, 115, 100, 0 },
	{ PH_L,   0, 110, 80,  0 },
	{ PH_T,   0, 105, 100, 0 },
	{ PH_IY,  0, 100, 100, 0 },
	{ PH_SIL, 0, 100, 0,   STEP_GAP },
	{ PH_B,   0, 100, 100, 0 },
	{ PH_AO,  0, 95,  100, STEP_STRETCH },
	{ PH_L,   0, 85,  80,  STEP_STRETCH },
};

static const WordStep FIREBALL_STEPS[] = {
	{ PH_F,   0,  105, 100, 0 },
	{ PH_AH,  0,  115, 100, 0 },
	{ PH_IY,  60, 110, 90,  0 },
	{ PH_ER,  0,  105, 100, 0 },
	{ PH_SIL, 0,  105, 0,   STEP_GAP },
	{ PH_B,   0,  100, 100, 0 },
	{ PH_AO,  0,  95,  100, STEP_STRETCH },
	{ PH_L,   0,  85,  80,  STEP_STRETCH },
};

// UN-STOP-a-ble: the stress (highest pitch) on STOP. The T after the S has no
// burst, as in real speech.
static const WordStep UNSTOPPABLE_STEPS[] = {
	{ PH_AH,  70, 105, 100, 0 },
	{ PH_N,   0,  105, 90,  0 },
	{ PH_S,   0,  110, 100, 0 },
	{ PH_T,   0,  115, 100, 0 },
	{ PH_AA,  0,  120, 100, 0 },
	{ PH_P,   0,  110, 100, 0 },
	{ PH_AH,  60, 105, 90,  0 },
	{ PH_B,   0,  100, 100, 0 },
	{ PH_AH,  50, 95,  90,  0 },
	{ PH_L,   0,  85,  80,  STEP_STRETCH },
};

// LAY-ZER: EH gliding to IY makes the "AY", and the ER is drawn out.
static const WordStep LASER_STEPS[] = {
	{ PH_L,   0,  110, 80,  0 },
	{ PH_EH,  0,  120, 100, 0 },
	{ PH_IY,  50, 115, 90,  0 },
	{ PH_Z,   0,  105, 100, 0 },
	{ PH_ER,  0,  95,  100, STEP_STRETCH },
};

typedef struct {
	const WordStep* steps;
	int count;
} WordData;

static const WordData WORDS[SPEECH_WORD_COUNT] = {
	[SPEECH_MULTIBALL] = { MULTIBALL_STEPS, (int)(sizeof MULTIBALL_STEPS / sizeof MULTIBALL_STEPS[0]) },
	[SPEECH_FIREBALL] = { FIREBALL_STEPS, (int)(sizeof FIREBALL_STEPS / sizeof FIREBALL_STEPS[0]) },
	[SPEECH_UNSTOPPABLE] = { UNSTOPPABLE_STEPS, (int)(sizeof UNSTOPPABLE_STEPS / sizeof UNSTOPPABLE_STEPS[0]) },
	[SPEECH_LASER] = { LASER_STEPS, (int)(sizeof LASER_STEPS / sizeof LASER_STEPS[0]) },
};

#define SPEECH_WORD_NAME(name) #name,
static const char* const WORD_NAMES[SPEECH_WORD_COUNT] = { SPEECH_WORDS(SPEECH_WORD_NAME) };
#undef SPEECH_WORD_NAME

static bool valid_word(SpeechWord w)
{
	return (int)w >= 0 && (int)w < (int)SPEECH_WORD_COUNT;
}

const WordStep* speech_word_steps(SpeechWord w, int* count)
{
	if (!valid_word(w)) {
		*count = 0;
		return 0;
	}
	*count = WORDS[w].count;
	return WORDS[w].steps;
}

const char* speech_word_name(SpeechWord w)
{
	return valid_word(w) ? WORD_NAMES[w] : "NONE";
}

static bool fail(WordError* error, int step, const char* reason)
{
	error->step = step;
	error->reason = reason;
	return false;
}

bool speech_word_check(const WordStep* steps, int count, WordError* error)
{
	if (count <= 0)
		return fail(error, -1, "empty word");
	if (count > SPEECH_MAX_STEPS)
		return fail(error, -1, "more than SPEECH_MAX_STEPS steps");

	for (int i = 0; i < count; i++) {
		const WordStep* s = &steps[i];
		int ph = (int)s->phoneme;
		if (ph < 0 || ph >= (int)PH_COUNT)
			return fail(error, i, "unknown phoneme");
		if (s->ms != 0 && (s->ms < 10 || s->ms > 1000))
			return fail(error, i, "ms outside 0 or 10-1000");
		if (s->pitch_pct < 50 || s->pitch_pct > 200)
			return fail(error, i, "pitch outside 50-200");
		if (s->level_pct < 0 || s->level_pct > 200)
			return fail(error, i, "level outside 0-200");
		if ((s->flags & ~(STEP_STRETCH | STEP_GAP)) != 0)
			return fail(error, i, "unknown flag");
		if ((s->flags & STEP_GAP) && s->phoneme != PH_SIL)
			return fail(error, i, "STEP_GAP on a phoneme other than SIL");
		const Phoneme* p = &PHONEMES[ph];
		if (p->kind == PK_STOP && s->ms != 0 && s->ms <= p->closure_ms)
			return fail(error, i, "stop shorter than its closure");
	}
	return true;
}
