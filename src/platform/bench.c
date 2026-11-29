#include "platform/bench.h"

#ifdef TEGEL_BENCH

#include <string.h>

#include "platform/pd.h"
#include "platform/text.h"

#define BENCH_FRAMES   3000   // Play frames measured: 60 s at 50 fps
#define BENCH_SKIP     50     // Play frames skipped first (the scene filling up)
#define DROPPED_US     25000

static const char* const PART_NAMES[BENCH_PARTS] = {
	"core (input, game_step)", "fx_frame", "audio (speech, music, sfx)", "sync: paddle, brick layer",
	"sync: score bar, camera", "sprites (updateAndDrawSprites)", "overlay: banner", "overlay: cannons, charges",
	"overlay: shots", "overlay: capsules", "overlay: balls, trails", "overlay: particles, rest", "end (debug)",
};

static int mark_us[BENCH_PARTS];
static int timer_start_us[BENCH_TIMERS], timer_frame_us[BENCH_TIMERS], timer_count[BENCH_TIMERS];
static long long timer_sum_us[BENCH_TIMERS];
static int timer_max_us[BENCH_TIMERS], timer_frames_used[BENCH_TIMERS];
static const char* const TIMER_NAMES[BENCH_TIMERS] = { "inside sprites: score bar drawing" };

void bench_timer_start(BenchTimer t)
{
	timer_start_us[t] = (int)(pd->system->getElapsedTime() * 1000000.0f);
}

void bench_timer_stop(BenchTimer t)
{
	timer_frame_us[t] += (int)(pd->system->getElapsedTime() * 1000000.0f) - timer_start_us[t];
	timer_count[t]++;
}
static long long sum_us[BENCH_PARTS + 1];   // the last one is the whole update
static int max_us[BENCH_PARTS + 1];
static int frames, play_frames, dropped, max_interval_us;
static int buckets[6];   // update time: <10, <15, <18, <20, <25, >=25 ms
static unsigned int last_ms;
static bool done;

void bench_init(Settings* menu)
{
	menu->stress = true;   // Stress starts from the title with A
	pd->system->logToConsole("bench: Stress, %d frames", BENCH_FRAMES);
}

void bench_input(const Game* game, GameInput* input)
{
	input->docked = false;
	input->a_pressed = !done && (game->state == STATE_TITLE || game->state == STATE_SERVE) && frames % 20 == 10;
	frames++;
	memset(mark_us, 0, sizeof(mark_us));
	memset(timer_frame_us, 0, sizeof(timer_frame_us));
}

void bench_mark(BenchPart part)
{
	mark_us[part] = (int)(pd->system->getElapsedTime() * 1000000.0f);
}

static void line(SDFile* f, const char* text)
{
	pd->file->write(f, text, (unsigned int)strlen(text));
	pd->file->write(f, "\n", 1);
}

static void write_results(void)
{
	SDFile* f = pd->file->open("bench.txt", kFileWrite);
	if (f == NULL) {
		pd->system->logToConsole("bench: can't write bench.txt");
		return;
	}
	char buf[160];
	int n = play_frames - BENCH_SKIP;
	buf[0] = '\0';
	text_append(buf, (int)sizeof(buf), "Stress, frames ");
	text_append_int(buf, (int)sizeof(buf), n);
	text_append(buf, (int)sizeof(buf), ", dropped (>25 ms) ");
	text_append_int(buf, (int)sizeof(buf), dropped);
	text_append(buf, (int)sizeof(buf), ", longest frame us ");
	text_append_int(buf, (int)sizeof(buf), max_interval_us);
	line(f, buf);
	line(f, "part: average us, longest us");
	for (int p = 0; p <= BENCH_PARTS; p++) {
		buf[0] = '\0';
		text_append(buf, (int)sizeof(buf), p < BENCH_PARTS ? PART_NAMES[p] : "WHOLE UPDATE");
		text_append(buf, (int)sizeof(buf), ": ");
		text_append_int(buf, (int)sizeof(buf), (int)(sum_us[p] / (n > 0 ? n : 1)));
		text_append(buf, (int)sizeof(buf), ", ");
		text_append_int(buf, (int)sizeof(buf), max_us[p]);
		line(f, buf);
	}
	for (int t = 0; t < BENCH_TIMERS; t++) {
		buf[0] = '\0';
		text_append(buf, (int)sizeof(buf), TIMER_NAMES[t]);
		text_append(buf, (int)sizeof(buf), ": average us ");
		text_append_int(buf, (int)sizeof(buf), (int)(timer_sum_us[t] / (n > 0 ? n : 1)));
		text_append(buf, (int)sizeof(buf), ", longest ");
		text_append_int(buf, (int)sizeof(buf), timer_max_us[t]);
		text_append(buf, (int)sizeof(buf), ", in frames ");
		text_append_int(buf, (int)sizeof(buf), timer_frames_used[t]);
		line(f, buf);
	}
	static const char* const BUCKETS[6] = { "<10 ms", "10-15 ms", "15-18 ms", "18-20 ms", "20-25 ms", ">=25 ms" };
	line(f, "update time per frame:");
	for (int b = 0; b < 6; b++) {
		buf[0] = '\0';
		text_append(buf, (int)sizeof(buf), BUCKETS[b]);
		text_append(buf, (int)sizeof(buf), ": ");
		text_append_int(buf, (int)sizeof(buf), buckets[b]);
		line(f, buf);
	}
	pd->file->close(f);
	pd->system->logToConsole("bench: wrote bench.txt");
}

void bench_frame_end(const Game* game)
{
	unsigned int now = pd->system->getCurrentTimeMilliseconds();
	int interval_us = (int)(now - last_ms) * 1000;
	last_ms = now;
	if (done || game->state != STATE_PLAY)
		return;
	if (++play_frames <= BENCH_SKIP)
		return;
	int prev = 0;
	for (int p = 0; p < BENCH_PARTS; p++) {
		int us = mark_us[p] - prev;
		if (mark_us[p] == 0)
			us = 0;
		else
			prev = mark_us[p];
		sum_us[p] += us;
		if (us > max_us[p]) max_us[p] = us;
	}
	for (int t = 0; t < BENCH_TIMERS; t++) {
		timer_sum_us[t] += timer_frame_us[t];
		if (timer_frame_us[t] > timer_max_us[t]) timer_max_us[t] = timer_frame_us[t];
		if (timer_frame_us[t] > 0) timer_frames_used[t]++;
	}
	int total = mark_us[BENCH_END];
	sum_us[BENCH_PARTS] += total;
	if (total > max_us[BENCH_PARTS]) max_us[BENCH_PARTS] = total;
	int ms = total / 1000;
	buckets[ms < 10 ? 0 : ms < 15 ? 1 : ms < 18 ? 2 : ms < 20 ? 3 : ms < 25 ? 4 : 5]++;
	if (interval_us > DROPPED_US) dropped++;
	if (interval_us > max_interval_us) max_interval_us = interval_us;
	if (play_frames - BENCH_SKIP >= BENCH_FRAMES) {
		done = true;
		write_results();
	}
}

#endif
