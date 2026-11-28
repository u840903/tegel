#include "levels/level_list.h"

// 8 rows of 16. '.' empty, '#' brick, '*' brick that drops the capsule.
//
// Built to get the ball on top of the wall early:
// - Columns 2 and 13 are open shafts from the bottom to the top.
// - Row 0 is empty, so a ball that goes up a shaft rattles between the top
//   wall and the bricks, breaking bricks from above.
// - The top row holds 4 capsule bricks, so being on top means multiball.
// - Two capsule bricks sit in the lowest row for an early multiball.
// - Row 5 is empty for more room to bounce. 70 bricks, 6 capsule bricks.
const Level LEVEL_01 = {
	"Level 1",
	{
		"................",
		"##.*##*##*##*.##",
		"##.##########.##",
		"##.##########.##",
		"##.##########.##",
		"................",
		"##.####**####.##",
		"................",
	},
};
