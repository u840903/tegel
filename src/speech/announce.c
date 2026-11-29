#include "speech/announce.h"

// Adding a word for a capsule kind is one line here.
static const SpeechWord WORD_FOR_POWER[POWER_KIND_COUNT] = {
	[POWER_NONE] = SPEECH_NONE,
	[POWER_MULTIBALL] = SPEECH_MULTIBALL,
	[POWER_FIRE] = SPEECH_FIREBALL,
	[POWER_UNSTOPPABLE] = SPEECH_UNSTOPPABLE,
	[POWER_LASER] = SPEECH_LASER,
};

SpeechWord speech_word_for_power(int power)
{
	if (power < (int)POWER_NONE || power >= (int)POWER_KIND_COUNT)
		return SPEECH_NONE;
	return WORD_FOR_POWER[power];
}

SpeechWord speech_pick(const EventList* events)
{
	SpeechWord word = SPEECH_NONE;
	for (int i = 0; i < events->count; i++) {
		const Event* e = &events->items[i];
		if (e->type != EVENT_CAPSULE_CAUGHT)
			continue;
		SpeechWord w = speech_word_for_power((int)e->data);
		if (w != SPEECH_NONE)
			word = w;
	}
	return word;
}

bool speech_should_play(SpeechWord playing, SpeechWord caught)
{
	return caught != SPEECH_NONE && caught != playing;
}
