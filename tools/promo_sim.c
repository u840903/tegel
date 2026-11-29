// Mac tool: plays promo takes with the real core and ranks them by how well
// they tell the Vault story. `make promo-sim [TAKES=n]`, or with TAKE=n to
// print one take's timeline.
#include <stdio.h>
#include <stdlib.h>

#include "core/game.h"
#include "promo/promo.h"

#define LIMIT (50 * 120)

typedef struct {
	int take, clear, lost, score;
	int first[POWER_KIND_COUNT];   // frame of the first catch of each kind, -1 none
	int vault;                     // first frame a ball is inside the vault room
	int slow_frames;               // frames of slow motion before the clear (the finale's build-up)
	int shot_end;                  // the laser was on, or a shot in the air, when the last brick broke
	int last_one;                  // frame the last brick was left alone, -1 never
} Run;

static const char* KIND[POWER_KIND_COUNT] = { "-", "MULTIBALL", "FIREBALL", "UNSTOPPABLE", "LASER" };

static Run play(int take, int print)
{
	Game g;
	EventList ev = { 0 };
	Settings s = { 0 };
	s.sensitivity = SENS_DEFAULT_INDEX;
	game_init(&g, 0, &s, 0);
	promo_reset((unsigned)take);
	Run r = { take, -1, 0, 0, { -1, -1, -1, -1, -1 }, -1, 0, 0, -1 };
	int start = -1;
	for (int f = 0; f < LIMIT; f++) {
		GameState before = g.state;
		int laser_before = g.powers.laser_frames;
		int shots_before = 0;
		for (int i = 0; i < MAX_SHOTS; i++)
			shots_before += g.powers.shots[i].active;
		int lives = g.lives;
		promo_frame(&g, &ev);
		if (before == STATE_SERVE && g.state == STATE_PLAY && start < 0)
			start = f;
		for (int i = 0; i < ev.count; i++)
			if (ev.items[i].type == EVENT_CAPSULE_CAUGHT) {
				int k = ev.items[i].data;
				if (r.first[k] < 0) r.first[k] = f - start;
				if (print) printf("%6.2f s  caught %s (%d balls)\n", (double)(f - start) / 50.0, KIND[k], g.ball_count);
			}
		if (print && g.state == STATE_PLAY && g.bricks_left <= 3 && f % 25 == 0)
			printf("%6.2f s  %d bricks left, %d balls\n", (double)(f - start) / 50.0, g.bricks_left, g.ball_count);
		if (print && g.finale_frames == 1)
			printf("%6.2f s  FINALE starts\n", (double)(f - start) / 50.0);
		if (g.state == STATE_PLAY && g.bricks_left == 1 && r.last_one < 0)
			r.last_one = f - start;
		if (g.state == STATE_PLAY && g.slow > 0.0f)
			r.slow_frames++;
		if (g.lives < lives) {
			r.lost++;
			if (print) printf("%6.2f s  LIFE LOST\n", (double)(f - start) / 50.0);
		}
		if (r.vault < 0 && g.state == STATE_PLAY)
			for (int i = 0; i < g.ball_count; i++)
				if (g.balls[i].y > 42.0f && g.balls[i].y < 72.0f && g.balls[i].x > 104.0f && g.balls[i].x < 296.0f) {
					r.vault = f - start;
					if (print) printf("%6.2f s  a ball is inside the vault\n", (double)r.vault / 50.0);
					break;
				}
		if (g.state == STATE_LEVEL_CLEAR && before == STATE_PLAY)
			r.shot_end = shots_before > 0 || laser_before > 0;
		if (g.state == STATE_LEVEL_CLEAR || g.state == STATE_GAME_OVER) {
			r.clear = g.state == STATE_LEVEL_CLEAR ? f - start : -1;
			if (print) printf("%6.2f s  %s, score %d, time bonus %d, finale %s, last brick by %s\n", (double)(f - start) / 50.0,
			                  g.state == STATE_LEVEL_CLEAR ? "LEVEL CLEAR" : "GAME OVER", g.score, g.time_bonus,
			                  g.finale_hit ? "yes" : "no", r.shot_end ? "a ball, but the laser was on" : "a ball, laser off");
			break;
		}
	}
	// The story: cleared, no life lost, multiball, then fireball, then laser, short.
	int m = r.first[POWER_MULTIBALL], fi = r.first[POWER_FIRE], l = r.first[POWER_LASER];
	if (r.clear < 0) return r;
	r.score = 1000 - r.lost * 400 - r.clear / 50 * 5;
	if (m >= 0) r.score += 150;
	if (fi >= 0) r.score += 150;
	if (l >= 0) r.score += 150;
	if (m >= 0 && fi > m) r.score += 250;
	if (fi >= 0 && l > fi) r.score += 250;
	if (r.vault >= 0 && r.vault < 15 * 50) r.score += 100;
	// The finale needs a real build-up: about a second of slow motion or more.
	if (r.slow_frames >= 50) r.score += 400;
	// It must end with a ball breaking the last brick, not a laser shot.
	if (r.shot_end) r.score -= 2000;
	// A short hunt for the last brick: up to 3 s is fine, then 40 points a second.
	if (r.last_one >= 0 && r.clear - r.last_one > 150) r.score -= (r.clear - r.last_one - 150) / 50 * 40;
	return r;
}

static int by_score(const void* a, const void* b)
{
	return ((const Run*)b)->score - ((const Run*)a)->score;
}

int main(int argc, char** argv)
{
	if (argc > 2 && atoi(argv[1]) == -1) {
		play(atoi(argv[2]), 1);
		return 0;
	}
	int takes = argc > 1 ? atoi(argv[1]) : 500;
	Run* runs = calloc((size_t)takes, sizeof(Run));
	if (runs == NULL) return 1;
	int cleared = 0;
	for (int t = 0; t < takes; t++) {
		runs[t] = play(t, 0);
		if (runs[t].clear >= 0) cleared++;
	}
	qsort(runs, (size_t)takes, sizeof(Run), by_score);
	printf("%d takes, %d cleared Level 3 within %d s. Best:\n", takes, cleared, LIMIT / 50);
	for (int i = 0; i < 10 && i < takes; i++) {
		const Run* r = &runs[i];
		printf("  take %4d: score %4d, clear %5.1f s, lives lost %d, vault %5.1f s, M %5.1f F %5.1f U %5.1f L %5.1f, slow %3d frames, last brick alone %4.1f s\n",
		       r->take, r->score, (double)r->clear / 50.0, r->lost, (double)r->vault / 50.0,
		       (double)r->first[POWER_MULTIBALL] / 50.0, (double)r->first[POWER_FIRE] / 50.0,
		       (double)r->first[POWER_UNSTOPPABLE] / 50.0, (double)r->first[POWER_LASER] / 50.0, r->slow_frames,
		       r->last_one >= 0 ? (double)(r->clear - r->last_one) / 50.0 : 0.0);
	}
	free(runs);
	return 0;
}
