#include "platform/speech.h"

#include "config.h"
#include "platform/pd.h"
#include "speech/announce.h"

#if SPEECH_ENABLED

static int16_t buffers[SPEECH_WORD_COUNT][SPEECH_MAX_SAMPLES];
static int lengths[SPEECH_WORD_COUNT];
static AudioSample* samples[SPEECH_WORD_COUNT];
static SamplePlayer* player = NULL;
static SpeechWord current = SPEECH_NONE;   // the last word played
static bool cut_any = false;

#ifdef TEGEL_DEBUG
// For the M12 check that a word stops at its own length, not after 3 s.
static unsigned int play_started_ms;
static bool was_playing;
#endif

// Render every word into its buffer and wrap it as a sample of exactly its length.
static void render_all(const Voice* v)
{
	cut_any = false;
	for (int w = 0; w < SPEECH_WORD_COUNT; w++) {
		bool cut = false;
		lengths[w] = speech_render((SpeechWord)w, v, buffers[w], SPEECH_MAX_SAMPLES, &cut);
		if (cut)
			cut_any = true;
		samples[w] = pd->sound->sample->newSampleFromData((uint8_t*)buffers[w], kSound16bitMono, SPEECH_RATE,
		                                                  lengths[w] * (int)sizeof(int16_t), 0);
	}
}

void speech_init(void)
{
#ifdef TEGEL_DEBUG
	unsigned int start = pd->system->getCurrentTimeMilliseconds();
#endif
	Voice v;
	voice_default(&v);
	render_all(&v);
	player = pd->sound->sampleplayer->newPlayer();
#ifdef TEGEL_DEBUG
	unsigned int took = pd->system->getCurrentTimeMilliseconds() - start;
	pd->system->logToConsole("speech: rendered %d words in %d ms%s", (int)SPEECH_WORD_COUNT, (int)took,
	                         cut_any ? " (CUT)" : "");
#endif
}

void speech_play(SpeechWord w)
{
	if (player == NULL || (int)w < 0 || (int)w >= (int)SPEECH_WORD_COUNT || samples[w] == NULL)
		return;
	pd->sound->sampleplayer->stop(player);
	pd->sound->sampleplayer->setSample(player, samples[w]);
	pd->sound->sampleplayer->play(player, 1, 1.0f);   // repeat 1: once (0 would loop forever)
	current = w;
#ifdef TEGEL_DEBUG
	play_started_ms = pd->system->getCurrentTimeMilliseconds();
	was_playing = true;
#endif
}

void speech_frame(const Game* game, const EventList* events)
{
	if (player == NULL || game->settings.stress)
		return;

	bool is_playing = pd->sound->sampleplayer->isPlaying(player) != 0;
#ifdef TEGEL_DEBUG
	if (was_playing && !is_playing) {
		unsigned int ms = pd->system->getCurrentTimeMilliseconds() - play_started_ms;
		pd->system->logToConsole("speech: %s ended after %d ms (expected %d ms)", speech_word_name(current), (int)ms,
		                         lengths[current] * 1000 / SPEECH_RATE);
	}
	was_playing = is_playing;
#endif

	SpeechWord playing = is_playing ? current : SPEECH_NONE;
	SpeechWord w = speech_pick(events);
	if (speech_should_play(playing, w))
		speech_play(w);
}

void speech_stop(void)
{
	if (player != NULL)
		pd->sound->sampleplayer->stop(player);
}

bool speech_set_voice(const Voice* v)
{
	if (player == NULL)
		return false;
	pd->sound->sampleplayer->stop(player);
	for (int w = 0; w < SPEECH_WORD_COUNT; w++) {
		if (samples[w] != NULL)
			pd->sound->sample->freeSample(samples[w]);
		samples[w] = NULL;
	}
	render_all(v);
	return cut_any;
}

bool speech_was_cut(void)
{
	return cut_any;
}

#else   // SPEECH_ENABLED == 0: silent

void speech_init(void) {}
void speech_frame(const Game* game, const EventList* events)
{
	(void)game;
	(void)events;
}
void speech_play(SpeechWord w)
{
	(void)w;
}
void speech_stop(void) {}
bool speech_set_voice(const Voice* v)
{
	(void)v;
	return false;
}
bool speech_was_cut(void)
{
	return false;
}

#endif
