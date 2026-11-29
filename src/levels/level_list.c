#include "levels/level_list.h"

const Level* const LEVELS[] = {
	&LEVEL_01,
	&LEVEL_02,
	&LEVEL_03,
};

const int LEVEL_COUNT = (int)(sizeof(LEVELS) / sizeof(LEVELS[0]));
