#include "levels/level_list.h"

// 8 rows of 16. '.' empty, '#' brick, '*' brick that drops the capsule.
// 112 bricks, exactly 3 capsule bricks.
const Level LEVEL_01 = {
	"Level 1",
	{
		"################",
		"##*##########*##",
		"################",
		"####........####",
		"################",
		"#######*########",
		"################",
		"..##..##..##..##",
	},
};
