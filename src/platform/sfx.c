#include "platform/sfx.h"

#include "config.h"
#include "platform/pd.h"

static SoundChannel* channel = NULL;
static PDSynthInstrument* paddle = NULL;
static PDSynthInstrument* brick = NULL;
static PDSynthInstrument* boom = NULL;

// Brick pings by row, top row highest: a descending pentatonic scale
// (C major pentatonic, MIDI notes), so pings sit with most of the music.
static const MIDINote BRICK_NOTES[BRICK_ROWS] = { 96, 93, 91, 88, 86, 84, 81, 79 };

static PDSynthInstrument* new_instrument(SoundWaveform wave, float decay, float volume, int voices)
{
	PDSynthInstrument* inst = pd->sound->instrument->newInstrument();
	pd->sound->channel->addSource(channel, (SoundSource*)inst);
	pd->sound->instrument->setVolume(inst, volume, volume);
	for (int v = 0; v < voices; v++) {
		PDSynth* synth = pd->sound->synth->newSynth();
		pd->sound->synth->setWaveform(synth, wave);
		pd->sound->synth->setAttackTime(synth, 0.001f);
		pd->sound->synth->setDecayTime(synth, decay);
		pd->sound->synth->setSustainLevel(synth, 0.0f);
		pd->sound->synth->setReleaseTime(synth, 0.01f);
		pd->sound->instrument->addVoice(inst, synth, 0, 127, 0.0f);
	}
	return inst;
}

void sfx_init(void)
{
	channel = pd->sound->channel->newChannel();
	pd->sound->addChannel(channel);
	pd->sound->channel->setVolume(channel, SFX_VOLUME);

	paddle = new_instrument(kWaveformSquare, 0.06f, 0.5f, 2);
	brick = new_instrument(kWaveformTriangle, 0.09f, 0.7f, 4);
	boom = new_instrument(kWaveformNoise, 0.35f, 0.8f, 2);
}

static int brick_row(float y)
{
	int row = (int)((y - BRICK_TOP) / BRICK_H);
	if (row < 0)
		return 0;
	return row < BRICK_ROWS ? row : BRICK_ROWS - 1;
}

void sfx_frame(const EventList* events)
{
	bool paddle_hit = false;
	bool exploded = false;
	int top_row = -1;   // the highest broken brick this frame sets the ping

	for (int i = 0; i < events->count; i++) {
		const Event* e = &events->items[i];
		switch (e->type) {
		case EVENT_PADDLE_HIT:
			paddle_hit = true;
			break;
		case EVENT_BRICK_BROKEN: {
			int row = brick_row(e->y);
			if (top_row < 0 || row < top_row)
				top_row = row;
			break;
		}
		case EVENT_EXPLOSION:
			exploded = true;
			break;
		default:
			break;
		}
	}

	// len is in seconds; the envelopes decay to silence before it ends.
	if (paddle_hit)
		pd->sound->instrument->playMIDINote(paddle, 72, 1.0f, 0.08f, 0);
	if (top_row >= 0 && !exploded)
		pd->sound->instrument->playMIDINote(brick, BRICK_NOTES[top_row], 1.0f, 0.1f, 0);
	if (exploded)
		pd->sound->instrument->playMIDINote(boom, 40, 1.0f, 0.4f, 0);
}
