// Game state machine. Pure C, tested on the Mac.
#ifndef TEGEL_GAME_H
#define TEGEL_GAME_H

#include "core/types.h"

// Set up the game on the title screen.
void game_init(Game* game, int level, const Settings* settings, int high_score);

// Start a new game: reset score, lives, speed and level; keep the high score.
void game_new(Game* game, const Settings* settings);

// Tell the game what the menu currently says. Takes effect at the next Serve.
void game_set_menu_settings(Game* game, const Settings* settings);

// LEVEL CLEAR's presentation time: frames since the banner may start. After a
// finale hit it starts FINALE_OUT_FRAMES late (negative until then).
static inline int game_clear_time(const Game* game)
{
	return game->state_timer - (game->finale_hit ? FINALE_OUT_FRAMES : 0);
}

// One fixed simulation step. Clears and fills the event list.
void game_step(Game* game, const GameInput* input, EventList* events);

#endif
