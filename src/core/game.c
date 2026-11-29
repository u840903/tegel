#include "core/game.h"

#include <string.h>

#include "core/level.h"
#include "core/physics.h"
#include "levels/level_list.h"

static void enter_state(Game* game, GameState state)
{
	game->state = state;
	game->state_timer = 0;
}

static void place_ball_on_paddle(Game* game)
{
	Ball* ball = &game->balls[0];
	ball->x = game->paddle.x;
	ball->y = PADDLE_Y - PADDLE_H / 2.0f - BALL_R;
	ball->vx = 0.0f;
	ball->vy = 0.0f;
}

// Clear every power-up: charges, Laser and its shots, and each ball's effects.
static void powers_reset(Game* game)
{
	game->powers = (Powers){ 0 };
	for (int i = 0; i < MAX_BALLS; i++) {
		game->balls[i].fire = 0;
		game->balls[i].unstoppable = false;
	}
}

// Clear the last-brick finale.
static void finale_reset(Game* game)
{
	game->slow = 0.0f;
	game->finale_frames = 0;
	game->finale_row = 0;
	game->finale_col = 0;
	game->finale_hit = false;
}

static void enter_serve(Game* game)
{
	finale_reset(game);
	game->settings = game->menu_settings;   // settings snapshot
	game->ball_count = 1;
	capsules_clear(game);
	powers_reset(game);
	place_ball_on_paddle(game);
	enter_state(game, STATE_SERVE);
}

// Change the game speed and rescale every ball's velocity to match.
static void set_speed(Game* game, float speed)
{
	if (speed > BALL_SPEED_MAX)
		speed = BALL_SPEED_MAX;
	if (speed == game->speed)
		return;
	float scale = speed / game->speed;
	for (int i = 0; i < game->ball_count; i++) {
		game->balls[i].vx *= scale;
		game->balls[i].vy *= scale;
	}
	game->speed = speed;
}

static float speed_for_bricks(int bricks_broken)
{
	int steps = bricks_broken / BALL_SPEED_STEP_BRICKS;
	return BALL_SPEED_START + (float)steps * BALL_SPEED_STEP;
}

static void end_game(Game* game, GameState state, EventList* events)
{
	if (game->score > game->high_score) {
		game->high_score = game->score;
		game->new_high_score = true;
	}
	enter_state(game, state);
	events_push(events, EVENT_GAME_ENDED, 0.0f, 0.0f);
}

void game_new(Game* game, const Settings* settings)
{
	// Reset everything except the high score, so the state after this call
	// depends only on the high score and the settings. Replay relies on this.
	Settings menu = *settings;
	int high_score = game->high_score;
	memset(game, 0, sizeof(*game));
	game->high_score = high_score;
	game->menu_settings = menu;
	game->settings = menu;
	game->lives = START_LIVES;
	game->speed = menu.fast_start ? BALL_SPEED_MAX : BALL_SPEED_START;
	game->paddle.x = SCREEN_W / 2.0f;
	level_load(LEVELS[0], game);
	enter_serve(game);
}

void game_init(Game* game, int level, const Settings* settings, int high_score)
{
	memset(game, 0, sizeof(*game));
	game->level = level;
	game->high_score = high_score;
	game->menu_settings = *settings;
	game->settings = *settings;
	game->paddle.x = SCREEN_W / 2.0f;
	game->speed = BALL_SPEED_START;
	level_load(LEVELS[level < LEVEL_COUNT ? level : 0], game);
	enter_state(game, STATE_TITLE);
}

void game_set_menu_settings(Game* game, const Settings* settings)
{
	game->menu_settings = *settings;
}

static void step_balls(Game* game, EventList* events)
{
	int i = 0;
	while (i < game->ball_count) {
		if (ball_step(game, i, events)) {
			i++;
		} else {
			// Remove ball i by moving the last ball into its slot.
			game->balls[i] = game->balls[game->ball_count - 1];
			game->ball_count--;
		}
	}
}

// Stress scene: full grid, MAX_BALLS balls at top speed spread across the bounce
// directions, and every capsule slot falling. The bottom reflects, bricks and
// capsules come back, so it runs forever.
static void start_stress(Game* game)
{
	static const int DIRS[MAX_BALLS] = { 2, 3, 4, 5, 6, 7, 8, 9, 10 };
	for (int r = 0; r < BRICK_ROWS; r++)
		for (int c = 0; c < BRICK_COLS; c++) {
			game->bricks[r][c].alive = true;
			game->bricks[r][c].power = POWER_NONE;
		}
	game->bricks_left = BRICK_ROWS * BRICK_COLS;
	game->speed = BALL_SPEED_MAX;
	game->ball_count = MAX_BALLS;
	for (int i = 0; i < MAX_BALLS; i++) {
		Ball* ball = &game->balls[i];
		ball->x = game->paddle.x;
		ball->y = PADDLE_Y - PADDLE_H / 2.0f - BALL_R;
		ball->vx = BOUNCE_DIRS[DIRS[i]][0] * BALL_SPEED_MAX;
		ball->vy = BOUNCE_DIRS[DIRS[i]][1] * BALL_SPEED_MAX;
	}
}

// One more charge on the paddle, or points at MAX_CHARGES.
static void add_charge(Game* game, int* charges)
{
	if (*charges < MAX_CHARGES)
		(*charges)++;
	else
		game->score += POWER_CAP_POINTS;
}

// Apply each capsule caught this frame, in slot order. Multiball splits every
// ball, or gives points at the ball cap. Fireball and Unstoppable add a charge to the
// paddle, replacing any charges of the other kind, or give points at MAX_CHARGES.
// Laser sets the laser time back to LASER_FRAMES (docs/designs/powerups.md).
static void catch_capsules(Game* game, EventList* events)
{
	uint8_t caught[MAX_CAPSULES];
	int count = capsule_step(game, caught);
	for (int i = 0; i < count; i++) {
		events_push_data(events, EVENT_CAPSULE_CAUGHT, game->paddle.x, PADDLE_Y, caught[i]);
		switch (caught[i]) {
		case POWER_MULTIBALL:
			if (!game_spawn_multiball(game) && game->ball_count >= MAX_BALLS)
				game->score += POWER_CAP_POINTS;   // already at the ball cap
			break;
		// The paddle holds one kind of charge: a new kind replaces the other.
		case POWER_FIRE:
			// Fire stacks: each F raises the level (bigger flames, bigger explosions).
			game->powers.unstoppable_charges = 0;
			if (game->powers.fire_level < FIRE_MAX_LEVEL)
				game->powers.fire_level++;
			else
				game->score += POWER_CAP_POINTS;
			break;
		case POWER_UNSTOPPABLE:
			game->powers.fire_level = 0;
			add_charge(game, &game->powers.unstoppable_charges);
			break;
		case POWER_LASER:
			// During Laser another L adds a pair of cannons (up to LASER_MAX_PAIRS);
			// every catch restarts the time.
			if (game->powers.laser_frames > 0 && game->powers.laser_pairs < LASER_MAX_PAIRS)
				game->powers.laser_pairs++;
			else if (game->powers.laser_frames == 0)
				game->powers.laser_pairs = 1;
			game->powers.laser_frames = LASER_FRAMES;
			break;
		default:
			break;
		}
	}
}

// After the normal Play step, Stress puts every brick back and keeps every
// capsule slot falling, cycling through the kinds by slot.
static void stress_refill(Game* game)
{
	for (int r = 0; r < BRICK_ROWS; r++)
		for (int c = 0; c < BRICK_COLS; c++)
			if (!game->bricks[r][c].alive) {
				game->bricks[r][c].alive = true;
				game->bricks_left++;
			}
	// Keep every capsule slot falling, spread over the columns and heights.
	for (int i = 0; i < MAX_CAPSULES; i++)
		if (!game->capsules[i].active)
			capsule_spawn(game, brick_center_x(i % BRICK_COLS), BRICK_TOP + (float)((i * 37) % 120),
			              (PowerKind)(POWER_MULTIBALL + i % (POWER_KIND_COUNT - POWER_MULTIBALL)));
}

// The finale's look-ahead: a copy of the game, moved ahead at full speed.
static Game lookahead;
static EventList lookahead_events;

// True if, with one brick left, a ball or shot breaks it within
// FINALE_LOOKAHEAD frames (the paddle standing still). Sets *row, *col.
static bool last_brick_coming(const Game* game, int* row, int* col)
{
	if (game->bricks_left != 1)
		return false;
	for (int r = 0; r < BRICK_ROWS; r++)
		for (int c = 0; c < BRICK_COLS; c++)
			if (game->bricks[r][c].alive) {
				*row = r;
				*col = c;
			}
	lookahead = *game;
	lookahead.slow = 0.0f;
	for (int f = 0; f < FINALE_LOOKAHEAD; f++) {
		events_clear(&lookahead_events);
		for (int i = 0; i < lookahead.ball_count; i++)
			ball_step(&lookahead, i, &lookahead_events);
		shots_step(&lookahead, &lookahead_events);
		if (lookahead.bricks_left == 0)
			return true;
	}
	return false;
}

// Start, run or end the finale, and move the slow motion toward its target.
static void finale_step(Game* game)
{
	int row = 0, col = 0;
	if (game->finale_frames == 0 && last_brick_coming(game, &row, &col)) {
		game->finale_frames = 1;
		game->finale_row = row;
		game->finale_col = col;
	} else if (game->finale_frames > 0 && ++game->finale_frames > FINALE_MAX_FRAMES) {
		game->finale_frames = 0;   // it missed: ease back out
	}
	const float step = FINALE_SLOW / (float)FINALE_EASE_FRAMES;
	if (game->finale_frames > 0)
		game->slow = game->slow + step < FINALE_SLOW ? game->slow + step : FINALE_SLOW;
	else
		game->slow = game->slow - step > 0.0f ? game->slow - step : 0.0f;
}

// Stress runs this same step, then refills, and never loses a life or clears
// the level (the bottom reflects its balls, see ball_step).
static void step_play(Game* game, const GameInput* input, EventList* events)
{
	bool stress = game->settings.stress;
	if (stress && !game->menu_settings.stress) {
		// Leaving Stress in the menu ends the scene.
		game->ball_count = 0;
		capsules_clear(game);
		powers_reset(game);
		enter_state(game, STATE_TITLE);
		return;
	}

	if (!stress)
		finale_step(game);
	bool finale = game->finale_frames > 0;

	// The level clock counts Play frames only, and stops at 0 (and holds in a finale).
	if (game->time_frames > 0 && !finale)
		game->time_frames--;

	if (stress) {
		// Stress tops up: every ball burns with Unstoppable, the charges and
		// the laser time are full, and A is pressed (below).
		for (int i = 0; i < game->ball_count; i++) {
			game->balls[i].fire = FIRE_MAX_LEVEL;
			game->balls[i].unstoppable = true;
		}
		game->powers.fire_level = FIRE_MAX_LEVEL;
		game->powers.unstoppable_charges = MAX_CHARGES;
		game->powers.laser_frames = LASER_FRAMES;
		game->powers.laser_pairs = LASER_MAX_PAIRS;
	}

	paddle_apply_crank(&game->paddle, input->crank_hundredths, &game->settings);

	// Laser: A fires a pair while 2 shot slots are free. The time counts Play frames only.
	if ((input->a_pressed || stress) && game->powers.laser_frames > 0)
		shots_fire(game);
	if (game->powers.laser_frames > 0 && !finale && --game->powers.laser_frames == 0)
		game->powers.laser_pairs = 0;   // Laser over: no cannons

	step_balls(game, events);
	shots_step(game, events);

	catch_capsules(game, events);

	// Fast start and Stress stay at top speed.
	if (!game->settings.fast_start && !stress)
		set_speed(game, speed_for_bricks(game->bricks_broken));

	if (stress) {
		stress_refill(game);
		return;
	}

	if (game->bricks_left == 0) {
		// The last brick broke in the finale: LEVEL CLEAR waits for the explosion.
		game->finale_hit = game->finale_frames > 0;
		game->finale_frames = 0;
		game->slow = 0.0f;
		// Time bonus: whole seconds left on the clock.
		game->time_bonus = game->time_frames / FRAMES_PER_SECOND * TIME_BONUS_PER_SECOND;
		game->score += game->time_bonus;
		game->ball_count = 0;
		capsules_clear(game);
		enter_state(game, STATE_LEVEL_CLEAR);
	} else if (game->ball_count == 0) {
		// A life is lost only when the last ball is gone.
		capsules_clear(game);
		game->lives--;
		events_push(events, EVENT_LIFE_LOST, game->paddle.x, PADDLE_Y);
		enter_state(game, STATE_LIFE_LOST);
	}
}

void game_step(Game* game, const GameInput* input, EventList* events)
{
	events_clear(events);
	game->state_timer++;

	// Docking the crank pauses from Serve and Play only.
	if ((game->state == STATE_SERVE || game->state == STATE_PLAY) && input->docked) {
		game->paused_from = game->state;
		enter_state(game, STATE_PAUSED);
		return;
	}

	switch (game->state) {
	case STATE_TITLE:
		if (input->a_pressed)
			game_new(game, &game->menu_settings);
		break;

	case STATE_SERVE:
		// Menu changes apply right away while the ball rests on the paddle.
		// The snapshot is fixed from the launch until the next Serve.
		game->settings = game->menu_settings;
		paddle_apply_crank(&game->paddle, input->crank_hundredths, &game->settings);
		place_ball_on_paddle(game);
		if (input->a_pressed) {
			if (game->settings.stress)
				start_stress(game);
			else
				ball_launch(&game->balls[0], game->paddle.x, game->speed);
			enter_state(game, STATE_PLAY);
		}
		break;

	case STATE_PLAY:
		step_play(game, input, events);
		break;

	case STATE_PAUSED:
		if (!input->docked)
			enter_state(game, game->paused_from);
		break;

	case STATE_LIFE_LOST:
		if (game->state_timer >= LIFE_LOST_FRAMES) {
			if (game->lives > 0)
				enter_serve(game);
			else
				end_game(game, STATE_GAME_OVER, events);
		}
		break;

	case STATE_LEVEL_CLEAR:
		if (game_clear_time(game) >= LEVEL_CLEAR_FRAMES) {
			if (game->level + 1 < LEVEL_COUNT) {
				game->level++;
				level_load(LEVELS[game->level], game);
				enter_serve(game);
			} else {
				game->score += game->lives * LIFE_BONUS;
				end_game(game, STATE_WIN, events);
			}
		}
		break;

	case STATE_GAME_OVER:
	case STATE_WIN:
		if (input->a_pressed)
			enter_state(game, STATE_TITLE);
		break;
	}
}
