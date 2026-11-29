// Mac-only listening tool: renders every word with the default voice into
// build/speech/<name>.wav (16-bit mono). Never part of the game.
// Build and run with `make speech-wav`.
#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "config.h"
#include "speech/synth.h"
#include "speech/words.h"

static int16_t samples[SPEECH_MAX_SAMPLES];

static void put_u32(FILE* f, uint32_t v)
{
	unsigned char b[4] = { (unsigned char)v, (unsigned char)(v >> 8), (unsigned char)(v >> 16),
	                       (unsigned char)(v >> 24) };
	fwrite(b, 1, 4, f);
}

static void put_u16(FILE* f, uint16_t v)
{
	unsigned char b[2] = { (unsigned char)v, (unsigned char)(v >> 8) };
	fwrite(b, 1, 2, f);
}

static int write_wav(const char* path, const int16_t* s, int n)
{
	FILE* f = fopen(path, "wb");
	if (f == NULL)
		return 0;
	uint32_t data_bytes = (uint32_t)n * 2u;
	fwrite("RIFF", 1, 4, f);
	put_u32(f, 36u + data_bytes);
	fwrite("WAVEfmt ", 1, 8, f);
	put_u32(f, 16);
	put_u16(f, 1);   // PCM
	put_u16(f, 1);   // mono
	put_u32(f, SPEECH_RATE);
	put_u32(f, SPEECH_RATE * 2u);
	put_u16(f, 2);
	put_u16(f, 16);
	fwrite("data", 1, 4, f);
	put_u32(f, data_bytes);
	for (int i = 0; i < n; i++)
		put_u16(f, (uint16_t)s[i]);
	fclose(f);
	return 1;
}

int main(void)
{
	Voice v;
	voice_default(&v);
	for (int w = 0; w < SPEECH_WORD_COUNT; w++) {
		bool cut = false;
		int n = speech_render((SpeechWord)w, &v, samples, SPEECH_MAX_SAMPLES, &cut);

		char name[32];
		snprintf(name, sizeof name, "%s", speech_word_name((SpeechWord)w));
		for (char* c = name; *c; c++)
			*c = (char)tolower((unsigned char)*c);
		char path[64];
		snprintf(path, sizeof path, "build/speech/%s.wav", name);

		if (!write_wav(path, samples, n)) {
			fprintf(stderr, "could not write %s\n", path);
			return 1;
		}
		printf("%s: %d samples (%d ms)%s\n", path, n, n * 1000 / SPEECH_RATE, cut ? ", CUT" : "");
	}
	return 0;
}
