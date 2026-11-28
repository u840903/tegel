// Game state machine. Pure C, tested on the Mac.
#ifndef TEGEL_GAME_H
#define TEGEL_GAME_H

#include "core/types.h"

// Set up a game. M1 starts directly in Serve.
void game_init(Game* game, int level, const Settings* settings, int high_score);

// Start a new game: reset score, lives, speed and level; keep the high score.
void game_new(Game* game, const Settings* settings);

// Tell the game what the menu currently says. Takes effect at the next Serve.
void game_set_menu_settings(Game* game, const Settings* settings);

// One fixed simulation step. Clears and fills the event list.
void game_step(Game* game, const GameInput* input, EventList* events);

#endif
