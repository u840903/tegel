#include "levels/level_list.h"

// 8 rows of 16. '.' empty, '#' brick; capsule bricks: '*' multiball,
// 'F' Fireball, 'U' Unstoppable, 'L' Laser.
//
// Built to get the ball on top of the wall early:
// - Columns 2 and 13 are open shafts from the bottom to the top.
// - Row 0 is empty, so a ball that goes up a shaft rattles between the top
//   wall and the bricks, breaking bricks from above.
// - The top row holds one capsule brick of each kind, a reward for getting on top.
// - The lowest row holds one of each again, for an early power-up.
// - Row 5 is empty for more room to bounce. 70 bricks, 8 capsule bricks
//   (2 of each kind; until more levels exist, Level 1 has them all).
const Level LEVEL_01 = {
	"Level 1",
	{
		"................",
		"##.*##F##U##L.##",
		"##.##########.##",
		"##.##########.##",
		"##.##########.##",
		"................",
		"##.#F##*L##U#.##",
		"................",
	},
	180,   // clock seconds
};
