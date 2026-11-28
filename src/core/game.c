#include "core/game.h"

#include <string.h>

#include "core/physics.h"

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

static void enter_serve(Game* game)
{
	game->settings = game->menu_settings;   // settings snapshot
	game->ball_count = 1;
	place_ball_on_paddle(game);
	enter_state(game, STATE_SERVE);
}

void game_new(Game* game, const Settings* settings)
{
	game->menu_settings = *settings;
	game->score = 0;
	game->new_high_score = false;
	game->lives = START_LIVES;
	game->speed = BALL_SPEED_START;
	game->bricks_broken = 0;
	game->paddle.x = SCREEN_W / 2.0f;
	enter_serve(game);
}

void game_init(Game* game, int level, const Settings* settings, int high_score)
{
	memset(game, 0, sizeof(*game));
	game->level = level;
	game->high_score = high_score;
	game_new(game, settings);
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

void game_step(Game* game, const GameInput* input, EventList* events)
{
	events_clear(events);
	game->state_timer++;

	switch (game->state) {
	case STATE_SERVE:
		// Menu changes apply right away while the ball rests on the paddle.
		// The snapshot is fixed from the launch until the next Serve.
		game->settings = game->menu_settings;
		paddle_apply_crank(&game->paddle, input->crank_hundredths, &game->settings);
		place_ball_on_paddle(game);
		if (input->a_pressed) {
			ball_launch(&game->balls[0], game->paddle.x, game->speed);
			enter_state(game, STATE_PLAY);
		}
		break;

	case STATE_PLAY:
		paddle_apply_crank(&game->paddle, input->crank_hundredths, &game->settings);
		step_balls(game, events);
		// M1: no lives yet. A lost ball returns to Serve, which also applies
		// any menu change. M2 adds LifeLost and GameOver.
		if (game->ball_count == 0)
			enter_serve(game);
		break;

	default:
		break;
	}
}
