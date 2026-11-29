#include "levels/level_list.h"

// Vault. A thick shell around a hollow room that holds the power-ups. The way
// in is one shaft up the middle, closed at the bottom by the low row: break
// the door, then send the ball up the shaft. Inside the room it bounces wild,
// breaking the walls from within; the top row seals it, so it stays in.
// - The densest level: 98 bricks, almost no way around the sides, so most of
//   the work is done from inside the vault.
// - Multiball, Fireball and Unstoppable wait inside the room. Lasers sit low
//   on the outside, for the last stray bricks of the shell.
// - 98 bricks (Level 2: 84), 6 capsule bricks.
const Level LEVEL_03 = {
	"Level 3",
	{
		"################",
		"####........####",
		"####.*F..U*.####",
		"####........####",
		"#######..#######",
		"#######..#######",
		"#######..#######",
		".#L.########.L#.",
	},
	220,   // clock seconds
};
