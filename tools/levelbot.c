// Level playtest bot: plays every level with the real core on the Mac and
// prints how long each level takes, how many balls a player loses, how long the
// last 5 bricks take, the time bonus, which cells tend to be the last ones, and how far a
// 3-life game gets. `make levelbot`. Results are a guide, not a verdict: the
// bot never aims at a brick, so its endings are slower than a person's.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/game.h"
#include "core/level.h"
#include "core/physics.h"
#include "levels/level_list.h"

#define RUNS        300
#define MAX_LEVELS  32
#define LEVEL_LIMIT (50 * 900)    // give up on a level after 15 minutes
#define GAME_LIMIT  (50 * 3000)

static unsigned rng;

static float frand(void)
{
	rng = rng * 1103515245u + 12345u;
	return (float)((rng >> 8) & 0xFFFF) / 65535.0f;
}

// A bot player: how far off its aim is, and how fast it can move the paddle.
typedef struct {
	const char* name;
	float noise;    // px, random error per paddle bounce
	float max_px;   // paddle px per frame
} Skill;

static const Skill SKILLS[] = {
	{ "good", 6.0f, 9.0f },
	{ "weak", 14.0f, 6.0f },
	{ "weaker", 18.0f, 5.0f },
};
#define SKILL_COUNT ((int)(sizeof(SKILLS) / sizeof(SKILLS[0])))

typedef struct {
	bool cleared;      // the level (or, in a full game, the game) was won
	int frames;
	int balls_lost;
	int tail_frames;   // Play frames with 5 bricks or fewer left
	int level;         // full game: the last level reached
	int bonus;         // time bonus at the level clear (full game: all levels)
} Result;

static int heat[MAX_LEVELS][BRICK_ROWS][BRICK_COLS];   // last-3-bricks time per cell

// Where a falling ball will cross height y, bouncing off the side walls.
static float predict_x(const Ball* b, float y)
{
	if (b->vy <= 0.0f)
		return b->x;
	float x = b->x + b->vx * (y - b->y) / b->vy;
	float lo = BALL_R, w = SCREEN_W - 2.0f * BALL_R;
	float u = fmodf(x - lo, 2.0f * w);
	if (u < 0.0f)
		u += 2.0f * w;
	return lo + (u <= w ? u : 2.0f * w - u);
}

// One input frame: follow the ball that reaches the paddle first, hitting it
// a random distance off-centre so the angles vary; serve from a random place;
// fire whenever Laser is on.
typedef struct {
	float aim, err, serve_x;
	int serve_wait;
} Bot;

static void reroll(Bot* bot, const Skill* skill)
{
	bot->aim = (frand() - 0.5f) * 32.0f;
	bot->err = (frand() - 0.5f) * 2.0f * skill->noise;
}

static GameInput bot_input(Bot* bot, const Skill* skill, const Game* g, int frame)
{
	GameInput in = { 0 };
	float target = g->paddle.x;
	if (g->state == STATE_SERVE) {
		target = bot->serve_x;
		if (--bot->serve_wait <= 0) {
			in.a_pressed = true;
			bot->serve_wait = 20 + (int)(frand() * 60.0f);
			bot->serve_x = 60.0f + frand() * 280.0f;
			reroll(bot, skill);
		}
	} else if (g->state == STATE_PLAY) {
		int best = -1;
		float best_t = 1e9f;
		for (int i = 0; i < g->ball_count; i++) {
			const Ball* b = &g->balls[i];
			if (b->vy <= 0.0f)
				continue;
			float t = (PADDLE_Y - b->y) / b->vy;
			if (t < best_t) {
				best_t = t;
				best = i;
			}
		}
		if (best >= 0)
			target = predict_x(&g->balls[best], PADDLE_Y - PADDLE_H) + bot->aim + bot->err;
		if (g->powers.laser_frames > 0 && frame % 6 == 0)
			in.a_pressed = true;
	}
	float d = target - g->paddle.x;
	if (d > skill->max_px) d = skill->max_px;
	if (d < -skill->max_px) d = -skill->max_px;
	in.crank_hundredths = (int16_t)(d / SENS_HIGH * 100.0f);
	return in;
}

// Play one level with endless lives (full = false), or a whole 3-life game.
static Result play(int level, int carry_broken, const Skill* skill, bool full)
{
	Game g;
	EventList ev = { 0 };
	Settings s = { 0 };
	s.sensitivity = SENS_DEFAULT_INDEX;
	game_init(&g, 0, &s, 0);
	GameInput a = { 0 };
	a.a_pressed = true;
	game_step(&g, &a, &ev);   // Title -> Serve on level 1
	if (!full) {
		g.level = level;
		level_load(LEVELS[level], &g);
		g.bricks_broken = carry_broken;   // the speed a player arrives with
		g.lives = 100000;
	}

	Bot bot = { 0.0f, 0.0f, 200.0f, 30 };
	Result r = { 0 };
	int limit = full ? GAME_LIMIT : LEVEL_LIMIT;
	for (int f = 0; f < limit; f++) {
		GameInput in = bot_input(&bot, skill, &g, f);
		int lives = g.lives;
		game_step(&g, &in, &ev);
		for (int i = 0; i < ev.count; i++)
			if (ev.items[i].type == EVENT_PADDLE_HIT)
				reroll(&bot, skill);
		if (g.lives < lives)
			r.balls_lost++;
		if (g.state == STATE_PLAY && g.bricks_left <= 5)
			r.tail_frames++;
		if (!full && g.state == STATE_PLAY && g.bricks_left <= 3 && f % 25 == 0)
			for (int row = 0; row < BRICK_ROWS; row++)
				for (int col = 0; col < BRICK_COLS; col++)
					if (g.bricks[row][col].alive)
						heat[level][row][col]++;
		if (g.state == STATE_LEVEL_CLEAR && g.state_timer == 0)
			r.bonus += g.time_bonus;
		if (!full && g.state == STATE_LEVEL_CLEAR) {
			r.cleared = true;
			r.frames = f;
			return r;
		}
		if (full && (g.state == STATE_GAME_OVER || g.state == STATE_WIN)) {
			r.cleared = g.state == STATE_WIN;
			r.level = g.level;
			r.frames = f;
			return r;
		}
	}
	r.frames = limit;
	r.level = g.level;
	return r;
}

static int cmp_int(const void* a, const void* b)
{
	return *(const int*)a - *(const int*)b;
}

static int bricks_in(int level)
{
	Game g;
	level_load(LEVELS[level], &g);
	return g.bricks_left;
}

int main(void)
{
	if (LEVEL_COUNT > MAX_LEVELS)
		return 2;
	int carry[MAX_LEVELS] = { 0 };
	for (int l = 1; l < LEVEL_COUNT; l++)
		carry[l] = carry[l - 1] + bricks_in(l - 1);

	printf("Each level alone, endless lives, %d runs (seconds at 50 fps; median / 90th percentile)\n", RUNS);
	for (int k = 0; k < SKILL_COUNT; k++) {
		const Skill* sk = &SKILLS[k];
		printf("\n%s bot (aim error up to %d px, paddle %d px/frame)\n", sk->name, (int)sk->noise, (int)sk->max_px);
		for (int l = 0; l < LEVEL_COUNT; l++) {
			int times[RUNS], lost[RUNS], tails[RUNS], bonus[RUNS], cleared = 0;
			for (int n = 0; n < RUNS; n++) {
				rng = (unsigned)(n * 7919 + l * 104729 + k * 13 + 1);
				Result r = play(l, carry[l], sk, false);
				times[n] = r.frames / 50;
				lost[n] = r.balls_lost;
				tails[n] = r.tail_frames / 50;
				bonus[n] = r.bonus;
				cleared += r.cleared;
			}
			qsort(times, RUNS, sizeof(int), cmp_int);
			qsort(lost, RUNS, sizeof(int), cmp_int);
			qsort(tails, RUNS, sizeof(int), cmp_int);
			qsort(bonus, RUNS, sizeof(int), cmp_int);
			float speed = BALL_SPEED_START + (float)(carry[l] / BALL_SPEED_STEP_BRICKS) * BALL_SPEED_STEP;
			if (speed > BALL_SPEED_MAX) speed = BALL_SPEED_MAX;
			printf("  %-8s %3d bricks, %3d s clock, start speed %d.%02d: cleared %3d/%d, time %3d/%3d, balls lost %d/%d, last 5 bricks %2d/%3d, time bonus %4d (10th pct %4d, 90th %4d)\n",
			       LEVELS[l]->name, bricks_in(l), LEVELS[l]->seconds, (int)speed, (int)(speed * 100.0f) % 100, cleared, RUNS,
			       times[RUNS / 2], times[RUNS * 9 / 10], lost[RUNS / 2], lost[RUNS * 9 / 10],
			       tails[RUNS / 2], tails[RUNS * 9 / 10], bonus[RUNS / 2], bonus[RUNS / 10], bonus[RUNS * 9 / 10]);
		}
	}

	printf("\nWhere the last 3 bricks sit (all bots; 0-9 relative to the busiest cell, '.' never)\n");
	for (int l = 0; l < LEVEL_COUNT; l++) {
		int most = 1;
		for (int r = 0; r < BRICK_ROWS; r++)
			for (int c = 0; c < BRICK_COLS; c++)
				if (heat[l][r][c] > most) most = heat[l][r][c];
		printf("  %s\n", LEVELS[l]->name);
		for (int r = 0; r < BRICK_ROWS; r++) {
			printf("    %s   ", LEVELS[l]->rows[r]);
			for (int c = 0; c < BRICK_COLS; c++)
				putchar(heat[l][r][c] ? '0' + heat[l][r][c] * 9 / most : '.');
			putchar('\n');
		}
	}

	printf("\nWhole games, %d lives, %d runs\n", START_LIVES, RUNS);
	for (int k = 0; k < SKILL_COUNT; k++) {
		int reached[MAX_LEVELS] = { 0 }, wins = 0;
		for (int n = 0; n < RUNS; n++) {
			rng = (unsigned)(n * 31 + 7 + k);
			Result r = play(0, 0, &SKILLS[k], true);
			wins += r.cleared;
			for (int l = 0; l <= r.level && l < LEVEL_COUNT; l++)
				reached[l]++;
		}
		printf("  %-7s", SKILLS[k].name);
		for (int l = 1; l < LEVEL_COUNT; l++)
			printf(" reached %s %3d%%,", LEVELS[l]->name, reached[l] * 100 / RUNS);
		printf(" won %3d%%\n", wins * 100 / RUNS);
	}
	return 0;
}
