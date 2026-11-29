// Mac tests for the speech synthesizer and its data (docs/designs/speech.md, item 71).
#include "test.h"

#include <math.h>
#include <stdlib.h>

#include "config.h"
#include "speech/announce.h"
#include "speech/phonemes.h"
#include "speech/synth.h"
#include "speech/words.h"

static int16_t buf_a[SPEECH_MAX_SAMPLES];
static int16_t buf_b[SPEECH_MAX_SAMPLES];

static void test_phoneme_data(void)
{
	const int f_max = SPEECH_RATE * SPEECH_MAX_F_PCT / 100;
	for (int i = 0; i < PH_COUNT; i++) {
		const Phoneme* p = &PHONEMES[i];
		CHECK(p->name != 0);
		CHECK(p->f1 >= 100 && p->f1 <= f_max);
		CHECK(p->f2 >= 100 && p->f2 <= f_max);
		CHECK(p->f3 >= 100 && p->f3 <= f_max);
		CHECK(p->bw1 >= SPEECH_MIN_BW_HZ && p->bw2 >= SPEECH_MIN_BW_HZ && p->bw3 >= SPEECH_MIN_BW_HZ);
		CHECK(p->voice >= 0 && p->voice <= 200);
		CHECK(p->hiss >= 0 && p->hiss <= 200);
		CHECK(p->ms >= 10 && p->ms <= 500);
		if (p->kind == PK_STOP)
			CHECK(p->closure_ms > 0 && p->closure_ms < p->ms);
		else
			CHECK(p->closure_ms == 0);
		if (p->hiss > 0 && p->hiss_hz != 0)
			CHECK(p->hiss_hz >= 500 && p->hiss_hz <= 9000 && p->hiss_bw > 0);
		if (p->hiss > 0 && p->hiss_hz == 0)
			CHECK(p->hiss_bw == 0);   // the bypass: flat noise
	}
}

static void check_bad_word(const WordStep* steps, int count, int want_step)
{
	WordError err = { 99, 0 };
	CHECK(!speech_word_check(steps, count, &err));
	CHECK(err.step == want_step);
	CHECK(err.reason != 0);
}

static void test_word_data(void)
{
	for (int w = 0; w < SPEECH_WORD_COUNT; w++) {
		int count;
		const WordStep* steps = speech_word_steps((SpeechWord)w, &count);
		WordError err = { 0, 0 };
		bool ok = speech_word_check(steps, count, &err);
		if (!ok)
			fprintf(stderr, "%s: step %d: %s\n", speech_word_name((SpeechWord)w), err.step, err.reason);
		CHECK(ok);
	}
	CHECK(speech_word_steps(SPEECH_NONE, &(int){ 0 }) == 0);

	const WordStep good = { PH_AH, 0, 100, 100, 0 };
	WordStep bad[2] = { good, good };

	bad[1].phoneme = (PhonemeId)PH_COUNT;
	check_bad_word(bad, 2, 1);
	bad[1] = good;
	bad[1].pitch_pct = 500;
	check_bad_word(bad, 2, 1);
	bad[1] = good;
	bad[1].flags = 4;
	check_bad_word(bad, 2, 1);
	bad[1] = good;
	bad[1].flags = STEP_GAP;   // on a vowel
	check_bad_word(bad, 2, 1);
	bad[1] = (WordStep){ PH_T, 30, 100, 100, 0 };   // shorter than its 40 ms closure
	check_bad_word(bad, 2, 1);

	WordStep many[SPEECH_MAX_STEPS + 1];
	for (int i = 0; i < SPEECH_MAX_STEPS + 1; i++)
		many[i] = good;
	check_bad_word(many, SPEECH_MAX_STEPS + 1, -1);
	check_bad_word(many, 0, -1);
	WordError err = { 0, 0 };
	CHECK(speech_word_check(many, SPEECH_MAX_STEPS, &err));
}

static int render(SpeechWord w, const Voice* v, int16_t* out, bool* cut)
{
	return speech_render(w, v, out, SPEECH_MAX_SAMPLES, cut);
}

static int peak_of(const int16_t* s, int n)
{
	int peak = 0;
	for (int i = 0; i < n; i++) {
		int a = abs(s[i]);
		if (a > peak)
			peak = a;
	}
	return peak;
}

static float rms_of(const int16_t* s, int n)
{
	float sum = 0.0f;
	for (int i = 0; i < n; i++)
		sum += (float)s[i] * (float)s[i];
	return n > 0 ? sqrtf(sum / (float)n) : 0.0f;
}

static void test_same_output(void)
{
	Voice v;
	voice_default(&v);
	bool cut;
	int n1 = render(SPEECH_FIREBALL, &v, buf_a, &cut);
	// A longer word in between must not leak into the next render.
	Voice slow = v;
	slow.value[VP_SPEED] = 50;
	render(SPEECH_MULTIBALL, &slow, buf_b, &cut);
	int n2 = render(SPEECH_FIREBALL, &v, buf_b, &cut);
	CHECK(n1 == n2);
	int same = 1;
	for (int i = 0; i < n1 && i < n2; i++)
		if (buf_a[i] != buf_b[i])
			same = 0;
	CHECK(same);
}

static void test_lengths(void)
{
	Voice v;
	voice_default(&v);
	bool cut;
	CHECK(speech_word_length(SPEECH_MULTIBALL, &v) == 36533);
	CHECK(speech_word_length(SPEECH_FIREBALL, &v) == 33512);
	CHECK(render(SPEECH_MULTIBALL, &v, buf_a, &cut) == 36533);
	CHECK(!cut);
	CHECK(render(SPEECH_FIREBALL, &v, buf_a, &cut) == 33512);
	CHECK(!cut);
	// Both words, without their tails, fit in 1.8 s.
	CHECK(36533 - 8599 <= SPEECH_RATE * 18 / 10);

	Voice plain = v;
	plain.value[VP_SPEED] = 100;
	plain.value[VP_STRETCH] = 100;
	plain.value[VP_GAP] = 0;
	plain.value[VP_ECHO] = 0;   // no tail
	CHECK(speech_word_length(SPEECH_MULTIBALL, &plain) == 16756);
	CHECK(render(SPEECH_MULTIBALL, &plain, buf_a, &cut) == 16756);
	plain.value[VP_SPEED] = 50;
	CHECK(speech_word_length(SPEECH_MULTIBALL, &plain) == 33516);
	CHECK(speech_word_length(SPEECH_NONE, &plain) == 0);
}

static void check_level_and_fades(const int16_t* s, int n)
{
	CHECK(n > 0);
	int peak = peak_of(s, n);
	CHECK(peak >= SPEECH_PEAK - 1 && peak <= SPEECH_PEAK + 1);
	CHECK(rms_of(s, n) >= (float)SPEECH_PEAK / 16.0f);
	CHECK(s[0] == 0);
	CHECK(s[n - 1] == 0);
}

static void test_level_and_fades(void)
{
	Voice v;
	voice_default(&v);
	bool cut;
	for (int w = 0; w < SPEECH_WORD_COUNT; w++) {
		int n = render((SpeechWord)w, &v, buf_a, &cut);
		check_level_and_fades(buf_a, n);
		fprintf(stderr, "speech: %s %d samples, rms %d\n", speech_word_name((SpeechWord)w), n,
		        (int)rms_of(buf_a, n));
	}
}

static void test_extremes(void)
{
	for (int p = 0; p < VP_COUNT; p++) {
		for (int end = 0; end < 2; end++) {
			Voice v;
			voice_default(&v);
			v.value[p] = end == 0 ? VOICE_PARAMS[p].min : VOICE_PARAMS[p].max;
			for (int w = 0; w < SPEECH_WORD_COUNT; w++) {
				bool cut = true;
				int n = render((SpeechWord)w, &v, buf_a, &cut);
				if (cut)
					fprintf(stderr, "speech: %s cut with %s = %d\n", speech_word_name((SpeechWord)w),
					        VOICE_PARAMS[p].define, v.value[p]);
				CHECK(!cut);
				int peak = peak_of(buf_a, n);
				CHECK(peak >= SPEECH_PEAK - 1 && peak <= SPEECH_PEAK + 1);
			}
		}
	}
}

static void test_cut(void)
{
	Voice v;
	voice_default(&v);
	bool cut = false;
	int n = speech_render(SPEECH_MULTIBALL, &v, buf_a, 1000, &cut);
	CHECK(cut);
	CHECK(n == 1000);
	CHECK(buf_a[n - 1] == 0);
}

static void test_settings_table(void)
{
	for (int p = 0; p < VP_COUNT; p++) {
		const VoiceParam* vp = &VOICE_PARAMS[p];
		CHECK(vp->label != 0 && vp->define != 0);
		CHECK(vp->min <= vp->def && vp->def <= vp->max);
		CHECK(vp->step > 0);
	}
	// The table is in VoiceParamId order (spot checks on both ends).
	CHECK(VOICE_PARAMS[VP_PITCH].def == VOICE_PITCH_HZ);
	CHECK(VOICE_PARAMS[VP_ECHO_MS].def == VOICE_ECHO_MS);
	CHECK(VOICE_PARAMS[VP_GAP].def == VOICE_GAP_MS);
}

static void add_event(EventList* list, EventType type, uint16_t data)
{
	Event e = { type, 0.0f, 0.0f, data };
	list->items[list->count++] = e;
}

static void test_rule(void)
{
	CHECK(speech_word_for_power(POWER_NONE) == SPEECH_NONE);
	CHECK(speech_word_for_power(POWER_MULTIBALL) == SPEECH_MULTIBALL);
	CHECK(speech_word_for_power(POWER_FIRE) == SPEECH_FIREBALL);
	CHECK(speech_word_for_power(POWER_UNSTOPPABLE) == SPEECH_UNSTOPPABLE);
	CHECK(speech_word_for_power(POWER_LASER) == SPEECH_LASER);
	CHECK(speech_word_for_power(-1) == SPEECH_NONE);
	CHECK(speech_word_for_power(POWER_KIND_COUNT) == SPEECH_NONE);

	EventList ev = { .count = 0 };
	CHECK(speech_pick(&ev) == SPEECH_NONE);
	add_event(&ev, EVENT_CAPSULE_CAUGHT, POWER_MULTIBALL);
	CHECK(speech_pick(&ev) == SPEECH_MULTIBALL);
	add_event(&ev, EVENT_CAPSULE_CAUGHT, POWER_UNSTOPPABLE);   // M then U on one frame: the last, UNSTOPPABLE
	CHECK(speech_pick(&ev) == SPEECH_UNSTOPPABLE);
	add_event(&ev, EVENT_BRICK_BROKEN, 0);
	add_event(&ev, EVENT_CAPSULE_CAUGHT, POWER_FIRE);          // then F: FIREBALL
	CHECK(speech_pick(&ev) == SPEECH_FIREBALL);
	add_event(&ev, EVENT_CAPSULE_CAUGHT, POWER_MULTIBALL);     // then M again: MULTIBALL
	CHECK(speech_pick(&ev) == SPEECH_MULTIBALL);

	EventList only_u = { .count = 0 };
	add_event(&only_u, EVENT_CAPSULE_CAUGHT, POWER_UNSTOPPABLE);
	add_event(&only_u, EVENT_CAPSULE_CAUGHT, POWER_LASER);
	CHECK(speech_pick(&only_u) == SPEECH_LASER);
	EventList none = { .count = 0 };
	add_event(&none, EVENT_CAPSULE_CAUGHT, POWER_NONE);
	CHECK(speech_pick(&none) == SPEECH_NONE);

	CHECK(!speech_should_play(SPEECH_NONE, SPEECH_NONE));
	CHECK(speech_should_play(SPEECH_NONE, SPEECH_MULTIBALL));
	CHECK(!speech_should_play(SPEECH_MULTIBALL, SPEECH_MULTIBALL));
	CHECK(speech_should_play(SPEECH_MULTIBALL, SPEECH_FIREBALL));
	CHECK(!speech_should_play(SPEECH_MULTIBALL, SPEECH_NONE));
}

void test_speech(void)
{
	test_rule();
	test_phoneme_data();
	test_word_data();
	test_same_output();
	test_lengths();
	test_level_and_fades();
	test_extremes();
	test_cut();
	test_settings_table();
}
