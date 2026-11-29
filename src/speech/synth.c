#include "speech/synth.h"

#include <math.h>
#include <string.h>

#include "config.h"

const VoiceParam VOICE_PARAMS[VP_COUNT] = {
	[VP_PITCH]   = { "Pitch",           "VOICE_PITCH_HZ",    VOICE_PITCH_HZ,    60, 220, 5 },
	[VP_SPEED]   = { "Speed",           "VOICE_SPEED_PCT",   VOICE_SPEED_PCT,   50, 150, 5 },
	[VP_HEAD]    = { "Head size",       "VOICE_HEAD_PCT",    VOICE_HEAD_PCT,    70, 130, 5 },
	[VP_BUZZ]    = { "Buzz",            "VOICE_BUZZ_PCT",    VOICE_BUZZ_PCT,    0,  100, 10 },
	[VP_GLIDE]   = { "Glide",           "VOICE_GLIDE_MS",    VOICE_GLIDE_MS,    10, 100, 5 },
	[VP_FALL]    = { "Pitch fall",      "VOICE_FALL_PCT",    VOICE_FALL_PCT,    0,  60,  5 },
	[VP_STRETCH] = { "BALL stretch",    "VOICE_STRETCH_PCT", VOICE_STRETCH_PCT, 100, 300, 10 },
	[VP_HISS]    = { "Hiss",            "VOICE_HISS_PCT",    VOICE_HISS_PCT,    0,  200, 10 },
	[VP_GAP]     = { "Gap before BALL", "VOICE_GAP_MS",      VOICE_GAP_MS,      0,  150, 10 },
	[VP_ECHO]    = { "Echo",            "VOICE_ECHO_PCT",    VOICE_ECHO_PCT,    0,  80,  5 },
	[VP_ECHO_MS] = { "Echo delay",      "VOICE_ECHO_MS",     VOICE_ECHO_MS,     50, 300, 10 },
};

void voice_default(Voice* v)
{
	for (int i = 0; i < VP_COUNT; i++)
		v->value[i] = VOICE_PARAMS[i].def;
}

// ---- Length arithmetic (C int arithmetic; division truncates) ---------------

static int ms_to_samples(int ms)
{
	return ms * SPEECH_RATE / 1000;
}

static int step_samples(const WordStep* s, const Voice* v)
{
	int ms;
	if (s->flags & STEP_GAP)
		ms = v->value[VP_GAP];
	else
		ms = s->ms != 0 ? s->ms : PHONEMES[s->phoneme].ms;
	ms = ms * 100 / v->value[VP_SPEED];
	if (s->flags & STEP_STRETCH)
		ms = ms * v->value[VP_STRETCH] / 100;
	return ms_to_samples(ms);
}

static int closure_samples(const WordStep* s, const Voice* v, int len)
{
	const Phoneme* p = &PHONEMES[s->phoneme];
	if (p->kind != PK_STOP)
		return 0;
	int n = ms_to_samples(p->closure_ms * 100 / v->value[VP_SPEED]);
	return n < len ? n : len;
}

static int tail_samples(const Voice* v)
{
	if (v->value[VP_ECHO] <= 0)
		return 0;
	return SPEECH_ECHO_TAIL * v->value[VP_ECHO_MS] * SPEECH_RATE / 1000;
}

static int word_samples(const WordStep* steps, int count, const Voice* v)
{
	int total = 0;
	for (int i = 0; i < count; i++)
		total += step_samples(&steps[i], v);
	return total;
}

int speech_word_length(SpeechWord w, const Voice* v)
{
	int count;
	const WordStep* steps = speech_word_steps(w, &count);
	if (steps == 0)
		return 0;
	return word_samples(steps, count, v) + tail_samples(v);
}

// ---- Rendering --------------------------------------------------------------

#define PI_F 3.14159265f

// One step of the timeline: its sample range and its targets.
typedef struct {
	int start, len, closure;
	PhonemeKind kind;
	bool stop_voiced;   // a stop with voice > 0 (B): rises after the closure
	bool stop_hissed;   // a stop with hiss > 0 (T): a burst after the closure
	float f[3], bw[3];
	float voice, hiss;  // levels as amplitudes (1.0 = 100 %)
	float pitch;        // percent of base pitch
	bool has_hiss;      // takes its own hiss band
	float hiss_hz, hiss_bw;
} Segment;

// A two-pole resonator: y[n] = A x[n] + B y[n-1] + C y[n-2].
typedef struct {
	float a, b, c;
	float y1, y2;
} Resonator;

static float work[SPEECH_MAX_SAMPLES];
static Segment timeline[SPEECH_MAX_STEPS];

static void resonator_set(Resonator* r, float f, float bw)
{
	const float fs = (float)SPEECH_RATE;
	const float f_max = fs * (float)SPEECH_MAX_F_PCT / 100.0f;
	if (bw < (float)SPEECH_MIN_BW_HZ)
		bw = (float)SPEECH_MIN_BW_HZ;
	if (f > f_max)
		f = f_max;
	r->c = -expf(-2.0f * PI_F * bw / fs);
	r->b = 2.0f * expf(-PI_F * bw / fs) * cosf(2.0f * PI_F * f / fs);
	r->a = 1.0f - r->b - r->c;
}

static float resonator_run(Resonator* r, float x)
{
	float y = r->a * x + r->b * r->y1 + r->c * r->y2;
	r->y2 = r->y1;
	r->y1 = y;
	return y;
}

// Pass 1: the timeline. Returns the word's length without the tail.
static int build_timeline(const WordStep* steps, int count, const Voice* v)
{
	const float head = (float)v->value[VP_HEAD] / 100.0f;
	const float hiss_gain = (float)v->value[VP_HISS] / 100.0f;
	int pos = 0;
	for (int i = 0; i < count; i++) {
		const WordStep* s = &steps[i];
		const Phoneme* p = &PHONEMES[s->phoneme];
		Segment* g = &timeline[i];
		g->start = pos;
		g->len = step_samples(s, v);
		g->closure = closure_samples(s, v, g->len);
		g->kind = p->kind;
		g->stop_voiced = p->kind == PK_STOP && p->voice > 0;
		g->stop_hissed = p->kind == PK_STOP && p->hiss > 0;
		const float level = (float)s->level_pct / 100.0f;
		g->voice = (float)p->voice / 100.0f * level;
		g->hiss = (float)p->hiss / 100.0f * level * hiss_gain;
		g->has_hiss = p->hiss > 0;
		g->hiss_hz = (float)p->hiss_hz;
		g->hiss_bw = (float)p->hiss_bw;
		if (p->kind == PK_SILENCE && i > 0) {
			// A silence keeps the previous step's formants and pitch.
			const Segment* prev = &timeline[i - 1];
			for (int k = 0; k < 3; k++) {
				g->f[k] = prev->f[k];
				g->bw[k] = prev->bw[k];
			}
			g->pitch = prev->pitch;
		} else {
			g->f[0] = (float)p->f1 * head;
			g->f[1] = (float)p->f2 * head;
			g->f[2] = (float)p->f3 * head;
			g->bw[0] = (float)p->bw1;
			g->bw[1] = (float)p->bw2;
			g->bw[2] = (float)p->bw3;
			g->pitch = (float)s->pitch_pct;
		}
		pos += g->len;
	}
	return pos;
}

static float lerp(float a, float b, float t)
{
	return a + (b - a) * t;
}

static uint32_t noise_state;

static float noise(void)
{
	uint32_t x = noise_state;
	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	noise_state = x;
	return (float)(int32_t)x * (1.0f / 2147483648.0f);
}

// Pass 2: generate the word into work[0, end).
static void generate(int count, int word_len, int end, const Voice* v)
{
	const float fs = (float)SPEECH_RATE;
	const float base_pitch = (float)v->value[VP_PITCH];
	const float fall = (float)v->value[VP_FALL] / 100.0f;
	const float buzz_mix = (float)v->value[VP_BUZZ] / 100.0f;
	const float pulse_w = (float)SPEECH_PULSE_PCT / 100.0f;
	const int glide = ms_to_samples(v->value[VP_GLIDE]);
	const int rise = ms_to_samples(SPEECH_B_RISE_MS);
	const int burst = ms_to_samples(SPEECH_T_BURST_MS);
	const int hiss_glide = ms_to_samples(SPEECH_HISS_GLIDE_MS);

	Resonator formant[3];
	Resonator presence;
	Resonator hiss_filter;
	memset(formant, 0, sizeof formant);
	memset(&presence, 0, sizeof presence);
	memset(&hiss_filter, 0, sizeof hiss_filter);
	resonator_set(&presence, (float)SPEECH_PRESENCE_HZ, (float)SPEECH_PRESENCE_BW);
	noise_state = SPEECH_NOISE_SEED;

	// The voice and hiss levels follow their targets through one-pole
	// smoothers, so switching a sound on or off never makes a click.
	const float voice_k = 1.0f - expf(-1000.0f / (fs * (float)SPEECH_VOICE_SMOOTH_MS));
	const float hiss_k = 1.0f - expf(-1000.0f / (fs * (float)SPEECH_HISS_SMOOTH_MS));
	float voice_level = 0.0f;
	float hiss_level = 0.0f;
	const int end_fade = ms_to_samples(SPEECH_END_FADE_MS);

	float phase = 0.0f;
	// The hiss band before any step with hiss: unused while the hiss level is 0.
	float band_hz = 4000.0f;
	float band_bw = 2000.0f;
	bool bypass = false;      // flat noise with no band (F)
	float last_noise = 0.0f;

	for (int si = 0; si < count; si++) {
		const Segment* g = &timeline[si];
		const Segment* prev = si > 0 ? &timeline[si - 1] : g;
		if (g->has_hiss) {
			bypass = g->hiss_hz <= 0.0f;
			if (!bypass) {
				band_hz = g->hiss_hz;
				band_bw = g->hiss_bw;
			}
		}
		const int glide_len = glide < g->len ? glide : g->len;
		const int hiss_glide_len = hiss_glide < g->len ? hiss_glide : g->len;
		// The hiss starts from where the previous step's hiss ended: a T's
		// burst is over by then, so after a T it starts from 0.
		const float hiss_from = prev->stop_hissed ? 0.0f : prev->hiss;

		for (int t = 0; t < g->len; t++) {
			const int i = g->start + t;
			if (i >= end)
				return;

			const float gt = (si == 0 || glide_len == 0 || t >= glide_len) ? 1.0f : (float)t / (float)glide_len;

			if (t % SPEECH_CTRL_BLOCK == 0) {
				for (int k = 0; k < 3; k++)
					resonator_set(&formant[k], lerp(prev->f[k], g->f[k], gt), lerp(prev->bw[k], g->bw[k], gt));
				resonator_set(&hiss_filter, band_hz, band_bw);
			}

			// Gates: silence and closures; B's rise; T's burst.
			float voice_gate = 1.0f;
			float hiss_gate = 1.0f;
			if (g->kind == PK_SILENCE) {
				voice_gate = 0.0f;
				hiss_gate = 0.0f;
			} else if (g->kind == PK_STOP) {
				if (t < g->closure) {
					voice_gate = 0.0f;
					hiss_gate = 0.0f;
				} else {
					int after = t - g->closure;
					if (g->stop_voiced && after < rise)
						voice_gate = (float)after / (float)rise;
					if (g->stop_hissed && after >= burst)
						hiss_gate = 0.0f;
				}
			}
			float end_gain = 1.0f;
			if (end_fade > 0 && word_len - i < end_fade)
				end_gain = (float)(word_len - i) / (float)end_fade;
			voice_level += (lerp(prev->voice, g->voice, gt) * voice_gate * end_gain - voice_level) * voice_k;
			const float voice = voice_level;
			const float ht = (si == 0 || hiss_glide_len == 0 || t >= hiss_glide_len) ? 1.0f
			                 : (float)t / (float)hiss_glide_len;
			hiss_level += (lerp(hiss_from, g->hiss, ht) * hiss_gate * end_gain - hiss_level) * hiss_k;
			const float hiss = hiss_level;

			// Pitch: a straight line across the step, times the fall over the word.
			const float step_t = si == 0 ? 1.0f : (float)t / (float)g->len;
			const float pitch_pct = lerp(prev->pitch, g->pitch, step_t);
			const float word_t = word_len > 1 ? (float)i / (float)(word_len - 1) : 0.0f;
			const float pitch = base_pitch * pitch_pct / 100.0f * (1.0f - fall * word_t);

			phase += pitch / fs;
			if (phase >= 1.0f)
				phase -= floorf(phase);
			const float saw = 2.0f * phase - 1.0f;
			const float pulse = (phase < pulse_w ? 1.0f : 0.0f) - pulse_w;
			const float buzz = saw * (1.0f - buzz_mix) + pulse * buzz_mix;

			float voiced = buzz * voice;
			for (int k = 0; k < 3; k++)
				voiced = resonator_run(&formant[k], voiced);
			voiced = resonator_run(&presence, voiced);
			// The bypass is white noise tilted up 6 dB per octave by a first
			// difference: no peak, more air than rumble.
			const float n = noise();
			const float hissed = bypass ? (n - last_noise) * 0.5f * hiss : resonator_run(&hiss_filter, n * hiss);
			last_noise = n;

			work[i] = voiced + hissed;
		}
	}
}

int speech_render(SpeechWord w, const Voice* v, int16_t* out, int max, bool* cut)
{
	int count;
	const WordStep* steps = speech_word_steps(w, &count);
	if (max > SPEECH_MAX_SAMPLES)
		max = SPEECH_MAX_SAMPLES;
	if (steps == 0 || count > SPEECH_MAX_STEPS || max <= 0) {
		*cut = false;
		return 0;
	}

	const int full = speech_word_length(w, v);
	const int n = full < max ? full : max;
	*cut = n < full;

	// Pass 1: timeline.
	memset(work, 0, (size_t)n * sizeof work[0]);
	const int word_len = build_timeline(steps, count, v);

	// Pass 2: generate.
	generate(count, word_len, n, v);

	// Pass 3: echo.
	const float echo = (float)v->value[VP_ECHO] / 100.0f;
	const int delay = ms_to_samples(v->value[VP_ECHO_MS]);
	if (echo > 0.0f) {
		for (int i = delay; i < n; i++)
			work[i] += work[i - delay] * echo;
	}

	// Pass 4: fade in and out (0 at the first and last sample).
	const int fade = ms_to_samples(SPEECH_FADE_MS);
	for (int i = 0; i < n; i++) {
		float gain = 1.0f;
		if (i < fade)
			gain = (float)i / (float)fade;
		const int from_end = n - 1 - i;
		if (from_end < fade) {
			float g_end = (float)from_end / (float)fade;
			if (g_end < gain)
				gain = g_end;
		}
		work[i] *= gain;
	}

	// Pass 5: scale to SPEECH_PEAK and convert.
	float peak = 0.0f;
	for (int i = 0; i < n; i++) {
		float a = fabsf(work[i]);
		if (a > peak)
			peak = a;
	}
	if (peak <= 0.0f) {
		memset(out, 0, (size_t)n * sizeof out[0]);
		return n;
	}
	const float scale = (float)SPEECH_PEAK / peak;
	for (int i = 0; i < n; i++) {
		float s = roundf(work[i] * scale);
		if (s > 32767.0f)
			s = 32767.0f;
		if (s < -32768.0f)
			s = -32768.0f;
		out[i] = (int16_t)s;
	}
	return n;
}
