#include "levels/level_list.h"

// Pillars. Four pillars, 3 bricks wide and 6 tall, with three channels
// between them (1, 2 and 1 columns wide). Level 1 taught "get on top through a
// shaft"; here every channel leads to the top, but they are narrow, so a ball
// that slips in rattles from side to side and chews the pillars from inside.
// - The capsules sit in the core of the pillars (row 1, middle column): you
//   have to dig for them, unlike Level 1's exposed top row.
// - The low row is wider and lower than Level 1's, and closes the centre
//   channel at first, so a straight serve doesn't bounce up and down the empty
//   channel forever. Lasers at its two ends, for clearing the last bricks.
// - 84 bricks (Level 1: 70), 6 capsule bricks (Level 1: 8).
const Level LEVEL_02 = {
	"Level 2",
	{
		"###.###..###.###",
		"#*#.#F#..#U#.#*#",
		"###.###..###.###",
		"###.###..###.###",
		"###.###..###.###",
		"###.###..###.###",
		"................",
		"L#.##.####.##.#L",
	},
	200,   // clock seconds
};
