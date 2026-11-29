#include "platform/music.h"

#include "config.h"
#include "platform/music_data.h"

// Song order in music_data.h (the Studio's exportForGame writes it in this order).
enum { SONG_TITLE, SONG_LEVEL1 };

static SoundChannel* channel = NULL;
static SoundSequence* sequences[MUSIC_SONG_COUNT];
static bool enabled = true;
static int current_song = -1;
static int current_state = -1;
static int current_section = -1;

// One drum: a short hit on a range of drum notes. Matches the Studio's kit:
// kick 35-36, snare 37-41, hats 42-46, everything else a short noise.
typedef struct {
	int low, high;
	SoundWaveform wave;
	float decay, volume, transpose;
	int voices;
} Drum;

static const Drum DRUMS[] = {
	{ 0, 34, kWaveformNoise, 0.08f, 0.4f, 36.0f, 1 },
	{ 35, 36, kWaveformSine, 0.15f, 0.9f, 12.0f, 1 },
	{ 37, 41, kWaveformNoise, 0.12f, 0.5f, 36.0f, 1 },
	{ 42, 46, kWaveformNoise, 0.04f, 0.3f, 60.0f, 2 },
	{ 47, 127, kWaveformNoise, 0.08f, 0.4f, 36.0f, 1 },
};

static PDSynth* new_synth(SoundWaveform wave, float a, float d, float s, float r)
{
	PDSynth* synth = pd->sound->synth->newSynth();
	pd->sound->synth->setWaveform(synth, wave);
	pd->sound->synth->setAttackTime(synth, a);
	pd->sound->synth->setDecayTime(synth, d);
	pd->sound->synth->setSustainLevel(synth, s);
	pd->sound->synth->setReleaseTime(synth, r);
	return synth;
}

static void build_instrument(SequenceTrack* track, const MusicTrack* t)
{
	PDSynthInstrument* inst = pd->sound->instrument->newInstrument();
	pd->sound->channel->addSource(channel, (SoundSource*)inst);
	pd->sound->track->setInstrument(track, inst);
	pd->sound->instrument->setVolume(inst, t->volume, t->volume);

	if (t->drums) {
		for (unsigned i = 0; i < sizeof(DRUMS) / sizeof(DRUMS[0]); i++) {
			const Drum* d = &DRUMS[i];
			for (int v = 0; v < d->voices; v++) {
				PDSynth* synth = new_synth(d->wave, 0.001f, d->decay, 0.0f, 0.02f);
				pd->sound->synth->setVolume(synth, d->volume, d->volume);
				pd->sound->instrument->addVoice(inst, synth, (MIDINote)d->low, (MIDINote)d->high, d->transpose);
			}
		}
		return;
	}

	int voices = pd->sound->track->getPolyphony(track);
	if (voices < 1)
		voices = 1;
	for (int v = 0; v < voices; v++) {
		PDSynth* synth = new_synth(t->wave, t->attack, t->decay, t->sustain, t->release);
		pd->sound->instrument->addVoice(inst, synth, 0, 127, 0.0f);
	}
}

// The finale's slow motion slows the music: each song's own tempo (read once
// at start-up, so a slowed song never keeps its slow tempo), scaled.
static float base_tempos[MUSIC_SONG_COUNT];
static float tempo_scale = 1.0f;

void music_init(void)
{
	channel = pd->sound->channel->newChannel();
	pd->sound->addChannel(channel);
	pd->sound->channel->setVolume(channel, MUSIC_VOLUME);

	for (int s = 0; s < MUSIC_SONG_COUNT; s++) {
		const MusicSong* song = &MUSIC_SONGS[s];
		SoundSequence* seq = pd->sound->sequence->newSequence();
		if (pd->sound->sequence->loadMIDIFile(seq, song->path) == 0) {
			pd->system->logToConsole("music: could not load %s", song->path);
			pd->sound->sequence->freeSequence(seq);
			sequences[s] = NULL;
			continue;
		}
		for (int i = 0; i < song->track_count; i++) {
			SequenceTrack* track = pd->sound->sequence->getTrackAtIndex(seq, song->tracks[i].track);
			if (track != NULL)
				build_instrument(track, &song->tracks[i]);
		}
		sequences[s] = seq;
		base_tempos[s] = pd->sound->sequence->getTempo(seq);
	}
}

static void apply_mask(int song, uint32_t mask)
{
	const MusicSong* data = &MUSIC_SONGS[song];
	for (int i = 0; i < data->track_count; i++) {
		int index = data->tracks[i].track;
		SequenceTrack* track = pd->sound->sequence->getTrackAtIndex(sequences[song], (unsigned)index);
		if (track != NULL)
			pd->sound->track->setMuted(track, (mask & (1u << index)) == 0);
	}
}

static void jump_to_section(int song, int section)
{
	const MusicSection* sec = &MUSIC_SONGS[song].sections[section];
	pd->sound->sequence->setLoops(sequences[song], sec->start, sec->end, 0);   // 0: loop forever
	pd->sound->sequence->setCurrentStep(sequences[song], sec->start, 0, 0);
	current_section = section;
}

static void stop_song(void)
{
	if (current_song >= 0 && sequences[current_song] != NULL) {
		pd->sound->sequence->stop(sequences[current_song]);
		pd->sound->sequence->allNotesOff(sequences[current_song]);
	}
	current_song = -1;
	current_state = -1;
	current_section = -1;
}


static void start_song(int song, int state)
{
	stop_song();
	if (sequences[song] == NULL)
		return;
	pd->sound->sequence->setTempo(sequences[song], base_tempos[song]);
	tempo_scale = 1.0f;
	const MusicState* st = &MUSIC_SONGS[song].states[state];
	apply_mask(song, st->on_mask);
	jump_to_section(song, st->section);
	pd->sound->sequence->play(sequences[song], NULL, NULL);
	current_song = song;
	current_state = state;
}

// Switch state at the next bar line. The update loop runs once per frame and
// a change lands up to a frame late (Klang Stage 0 finding), so it is applied
// MUSIC_LEAD_FRAMES early: a note on the downbeat is then already muted, or
// already playing in the new section.
static void follow_state(int state)
{
	if (state == current_state)
		return;
	const MusicSong* data = &MUSIC_SONGS[current_song];
	SoundSequence* seq = sequences[current_song];
	const MusicSection* sec = &data->sections[current_section];

	int step = pd->sound->sequence->getCurrentStep(seq, NULL);
	int lead = (int)(pd->sound->sequence->getTempo(seq) * (float)MUSIC_LEAD_FRAMES / 50.0f) + 1;
	int into = step - sec->start;
	if (into < 0)
		into = 0;
	int next_bar = sec->start + (into / data->bar_steps + 1) * data->bar_steps;
	if (next_bar > sec->end)
		next_bar = sec->end;
	if (step + lead < next_bar)
		return;

	const MusicState* st = &data->states[state];
	apply_mask(current_song, st->on_mask);
	if (st->section != current_section)
		jump_to_section(current_song, st->section);
	current_state = state;
}

static int song_for(const Game* g)
{
	switch (g->state) {
	case STATE_TITLE:
	case STATE_GAME_OVER:
	case STATE_WIN:
		return SONG_TITLE;
	default: {
		int song = SONG_LEVEL1 + g->level;
		return song < MUSIC_SONG_COUNT ? song : MUSIC_SONG_COUNT - 1;
	}
	}
}

static int state_for(const Game* g)
{
	switch (g->state) {
	case STATE_TITLE:
	case STATE_GAME_OVER:
	case STATE_WIN:
		return MUSIC_NORMAL;
	case STATE_PLAY:
		if (g->bricks_left <= MUSIC_LAST_BRICKS)
			return MUSIC_LAST_BRICK;
		if (g->speed >= MUSIC_FAST_SPEED || g->ball_count >= MUSIC_FAST_BALLS)
			return MUSIC_FAST;
		return MUSIC_NORMAL;
	case STATE_LEVEL_CLEAR:
		return current_state >= 0 ? current_state : MUSIC_WAITING;
	default:   // Serve, Paused, Life lost
		return MUSIC_WAITING;
	}
}

void music_frame(const Game* game)
{
	if (!enabled)
		return;
	int song = song_for(game);
	int state = state_for(game);
	if (song != current_song)
		start_song(song, state);
	else if (current_song >= 0)
		follow_state(state);

	// The finale: the music slows with the game (game->slow), then comes back.
	float scale = 1.0f - game->slow;
	if (current_song >= 0 && sequences[current_song] != NULL && scale != tempo_scale) {
		tempo_scale = scale;
		pd->sound->sequence->setTempo(sequences[current_song], base_tempos[current_song] * scale);
	}
}

void music_silence(void)
{
	stop_song();
}

void music_set_enabled(bool on)
{
	enabled = on;
	if (!on)
		stop_song();
}
