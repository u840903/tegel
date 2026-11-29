// Mac replay: runs a recording through the game core and prints what happened.
// Usage: tools/replay <recording.dat> [frame]
// See docs/designs/tegel.md, Technical Plan §12.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/game.h"
#include "core/replay_format.h"
#include "platform/commit.h"

static Recording rec;
static uint8_t data[REPLAY_MAX_BYTES + 1];

static const char* state_name(GameState s)
{
	switch (s) {
	case STATE_TITLE: return "Title";
	case STATE_SERVE: return "Serve";
	case STATE_PLAY: return "Play";
	case STATE_PAUSED: return "Paused";
	case STATE_LIFE_LOST: return "LifeLost";
	case STATE_LEVEL_CLEAR: return "LevelClear";
	case STATE_GAME_OVER: return "GameOver";
	case STATE_WIN: return "Win";
	}
	return "?";
}

static const char* event_name(EventType t)
{
	switch (t) {
	case EVENT_BRICK_BROKEN: return "BrickBroken";
	case EVENT_PADDLE_HIT: return "PaddleHit";
	case EVENT_LIFE_LOST: return "LifeLost";
	case EVENT_GAME_ENDED: return "GameEnded";
	case EVENT_CAPSULE_CAUGHT: return "CapsuleCaught";
	case EVENT_EXPLOSION: return "Explosion";
	}
	return "?";
}

// Level symbols per PowerKind, as in the level files.
static const char POWER_SYMBOLS[POWER_KIND_COUNT] = { '#', '*', 'F', 'U', 'L' };

static const char* power_name(uint8_t power)
{
	switch (power) {
	case POWER_NONE: return "none";
	case POWER_MULTIBALL: return "multiball";
	case POWER_FIRE: return "fire";
	case POWER_UNSTOPPABLE: return "unstoppable";
	case POWER_LASER: return "laser";
	}
	return "?";
}

static void print_settings(const Settings* s)
{
	printf("sensitivity %d, fast start %s, stress %s", s->sensitivity,
	       s->fast_start ? "on" : "off", s->stress ? "on" : "off");
}

static void print_state(const Game* g, uint32_t frame)
{
	printf("\n--- game state after frame %u ---\n", frame);
	printf("state %s (for %d frames)", state_name(g->state), g->state_timer);
	if (g->state == STATE_PAUSED)
		printf(", paused from %s", state_name(g->paused_from));
	printf("\nscore %d, high score %d%s, lives %d, level %d\n", g->score, g->high_score,
	       g->new_high_score ? " (new)" : "", g->lives, g->level);
	printf("settings: ");
	print_settings(&g->settings);
	printf("\nspeed %.3f, paddle x %.3f\n", (double)g->speed, (double)g->paddle.x);
	for (int i = 0; i < g->ball_count; i++)
		printf("ball %d: x %.3f y %.3f vx %.4f vy %.4f%s%s\n", i, (double)g->balls[i].x,
		       (double)g->balls[i].y, (double)g->balls[i].vx, (double)g->balls[i].vy,
		       g->balls[i].fire ? " fire" : "", g->balls[i].unstoppable ? " unstoppable" : "");
	printf("powers: fire charges %d, unstoppable charges %d, laser frames %d, laser pairs %d\n", g->powers.fire_charges,
	       g->powers.unstoppable_charges, g->powers.laser_frames, g->powers.laser_pairs);
	for (int i = 0; i < MAX_SHOTS; i++)
		if (g->powers.shots[i].active)
			printf("shot %d: x %.1f y %.1f\n", i, (double)g->powers.shots[i].x, (double)g->powers.shots[i].y);
	for (int i = 0; i < MAX_CAPSULES; i++)
		if (g->capsules[i].active)
			printf("capsule %d: %s at x %.1f y %.1f\n", i, power_name(g->capsules[i].power),
			       (double)g->capsules[i].x, (double)g->capsules[i].y);
	printf("bricks left %d, broken %d\n", g->bricks_left, g->bricks_broken);
	printf("clock %d frames left, last time bonus %d\n", g->time_frames, g->time_bonus);
	for (int r = 0; r < BRICK_ROWS; r++) {
		printf("  ");
		for (int c = 0; c < BRICK_COLS; c++)
			putchar(g->bricks[r][c].alive ? POWER_SYMBOLS[g->bricks[r][c].power % POWER_KIND_COUNT] : '.');
		putchar('\n');
	}
	printf("checksum %08x\n", game_checksum(g));
}

int main(int argc, char** argv)
{
	if (argc < 2) {
		fprintf(stderr, "usage: %s <recording.dat> [frame]\n", argv[0]);
		return 2;
	}
	long stop_frame = argc >= 3 && argv[2][0] != '\0' ? strtol(argv[2], NULL, 10) : -1;

	FILE* f = fopen(argv[1], "rb");
	if (f == NULL) {
		fprintf(stderr, "can't open %s\n", argv[1]);
		return 2;
	}
	size_t len = fread(data, 1, sizeof(data), f);
	fclose(f);

	const char* error = NULL;
	if (!recording_decode(data, len, &rec, &error)) {
		fprintf(stderr, "%s: %s\n", argv[1], error);
		return 2;
	}

	printf("recording %s: %u frames (%u s), %u checksums, %u settings changes\n", argv[1],
	       rec.frame_count, rec.frame_count / 50, rec.checksum_count, (unsigned)rec.settings_count);
	printf("recorded with commit %s, this code is %s\n", rec.commit, TEGEL_COMMIT);
	bool same_code = strcmp(rec.commit, TEGEL_COMMIT) == 0 && strchr(TEGEL_COMMIT, '+') == NULL;
	if (strcmp(rec.commit, TEGEL_COMMIT) != 0)
		printf("WARNING: different code. Checksums are expected to differ.\n");
	else if (!same_code)
		printf("note: uncommitted changes, so the code may differ from the recording.\n");

	Game game;
	EventList events = { 0 };
	game_init(&game, rec.level, &rec.settings[0].settings, rec.high_score);

	int next_setting = 0;
	uint32_t checked = 0;
	long first_mismatch = -1;
	GameState last_state = game.state;
	uint32_t last_frame = 0;

	for (uint32_t frame = 0; frame < rec.frame_count; frame++) {
		while (next_setting < rec.settings_count && rec.settings[next_setting].frame == frame) {
			if (next_setting > 0) {
				printf("%6u  menu: ", frame);
				print_settings(&rec.settings[next_setting].settings);
				putchar('\n');
			}
			game_set_menu_settings(&game, &rec.settings[next_setting].settings);
			next_setting++;
		}

		game_step(&game, &rec.frames[frame], &events);
		last_frame = frame;

		if (game.state != last_state) {
			printf("%6u  state %s -> %s\n", frame, state_name(last_state), state_name(game.state));
			last_state = game.state;
		}
		for (int i = 0; i < events.count; i++) {
			const Event* e = &events.items[i];
			printf("%6u  %s at (%.1f, %.1f)", frame, event_name(e->type), (double)e->x, (double)e->y);
			if (e->type == EVENT_CAPSULE_CAUGHT)
				printf(", %s", power_name((uint8_t)e->data));
			if (e->type == EVENT_EXPLOSION)
				printf(", %d bricks", __builtin_popcount(e->data));
			putchar('\n');
		}
		if (events.dropped > 0) {
			printf("%6u  %d events dropped (list full)\n", frame, events.dropped);
			events.dropped = 0;
		}

		uint32_t steps = frame + 1;
		if (steps % REPLAY_CHECKSUM_EVERY == 0 && checked < rec.checksum_count) {
			uint32_t expected = rec.checksums[checked++];
			uint32_t actual = game_checksum(&game);
			if (expected != actual && first_mismatch < 0) {
				first_mismatch = (long)frame;
				printf("%6u  CHECKSUM MISMATCH: recorded %08x, replay %08x "
				       "(the replay drifted somewhere in frames %u-%u)\n",
				       frame, expected, actual, steps - REPLAY_CHECKSUM_EVERY, frame);
			}
		}

		if (stop_frame >= 0 && (long)frame == stop_frame)
			break;
	}

	print_state(&game, last_frame);

	if (first_mismatch >= 0) {
		printf("\nRESULT: checksum mismatch, first at frame %ld\n", first_mismatch);
		return 1;
	}
	printf("\nRESULT: %u of %u checksums match\n", checked, rec.checksum_count);
	return 0;
}
