// The ordered list of levels. To add a level: create src/levels/level_NN.c,
// declare it below, and add it to LEVELS in level_list.c.
#ifndef TEGEL_LEVEL_LIST_H
#define TEGEL_LEVEL_LIST_H

#include "core/level.h"

extern const Level LEVEL_01;
extern const Level LEVEL_02;
extern const Level LEVEL_03;

extern const Level* const LEVELS[];
extern const int LEVEL_COUNT;

#endif
