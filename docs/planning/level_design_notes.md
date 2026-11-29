# Level design notes

*   **Date:** 2026-11-29
*   **Purpose:** what makes a brick-breaker level fun, what that means for Tegel, and how Levels 2 and 3 were made from it.
*   **Status:** Levels 2 and 3 are built and checked by the playtest bot. The author hasn't played them yet.

## What the sources say

The sources are practitioners' articles and forum posts, not research. The most useful is Mark Nelson's 2007 system and level design article on Game Developer ([link](https://www.gamedeveloper.com/design/breaking-down-breakout-system-and-level-design-for-breakout-style-games)). The others: Jake Gordon's notes on gameplay in his own brick-breaker ([link](https://jakesgordon.com/writing/gameplay-in-breakout/)), and Game Developer's piece on Holedown ([link](https://gamedeveloper.com/design/the-ins-and-outs-of-bouncing-balls-in-the-joyful-brick-breaker-i-holedown-i-)).

*   **The best moment is the ball getting behind the bricks** and going wild while you watch (Holedown). A wall needs gaps the ball can pass through to get to the top. Narrow pockets "trap the ball, creating interesting ball dynamics" (Nelson).
*   **Put the rewards deep inside formations or along the top,** so the player works the ball into hard places to get them (Nelson).
*   **Not too dense.** "Cramming too many blocks onto the screen can overly restrict the ball's motion and create a boring start." Leave a clear floor between the bricks and the paddle (Nelson).
*   **Progression is a staircase.** Teach one idea, then make it harder. Easy early levels that end quickly, then denser and lower formations, fewer helpers. Sort levels by measured difficulty (Nelson, Gordon).
*   **Speed-up chains decide difficulty more than the layout does.** "A fairly straightforward-looking level turns out to be one of the hardest" (Gordon). Measure by playing, don't predict.
*   **The last brick.** "A single hard-to-hit block can stretch a level by minutes." Find these by playtesting (Nelson).
*   **Clever isn't always fun.** A twist that looks smart on paper can feel frustrating to play (Rovio, Android Authority).

## What Tegel can vary

Every brick breaks in one hit. There are no hard or unbreakable bricks, and the grid is fixed at 8 rows of 16. So the things a level can change are:

*   how many bricks it has, and how low they reach
*   the channels and pockets: how many there are, how wide, and whether they reach the top
*   where the capsules are (exposed, buried, or sealed in), and which kinds and how many

**Speed carries over between levels.** Speed is set by the total bricks broken in the game: +0.25 px/frame every 10 bricks, up to the top speed of 5.0 after 100 bricks. Level 1 has 70 bricks, so Level 2 starts at 4.25 and Level 3 starts at top speed. The game's 3 lives also carry over, with no extra lives. Both rules already make each level harder than the last, before the layout does anything.

## The three levels

| | Level 1 | Level 2: Pillars | Level 3: Vault |
|---|---|---|---|
| Idea | get on top through a shaft | narrow channels that trap the ball | break in, then wreck the vault from inside |
| Bricks | 70 | 84 | 98 |
| Capsules | 8, exposed (top row and low row) | 6, buried in the pillar cores | 6: 4 sealed in the vault, 2 Lasers outside |
| Way to the top | 2 wide shafts | 3 narrow channels | none; one shaft into a closed room |
| Start speed | 2.50 | 4.25 | 5.00 |

*   **Level 2, Pillars.** There are four pillars, 3 bricks wide and 6 tall. Between them are channels 1, 2 and 1 columns wide, all open to the top. A ball that slips into a narrow channel rattles from side to side and eats the pillars from inside. The capsules sit in the middle of the pillars, so you dig for them. The low row closes the centre channel at first: otherwise a straight serve would fly up the empty channel and fall straight back, forever. Lasers sit at the ends of the low row.
*   **Level 3, Vault.** A thick shell surrounds a hollow room, and the top row seals the room. The only way in is a shaft up the middle, closed by the low row (the door). Once inside, the ball bounces around the room and breaks the shell from within. Multiball, Fireball and Unstoppable wait in the room, and the Lasers sit low on the outside, for the shell's last stray bricks.

## Playtest bot

`make levelbot` plays every level on the Mac with the real game code, 300 runs per bot. Each bot follows the ball, hits it off-centre at random so the angles vary, fires whenever Laser is on, and makes a random aiming error. It never aims at a particular brick. Results (seconds; median / 90th percentile):

| Bot | Level 1 | Level 2 | Level 3 |
|---|---|---|---|
| good: time, balls lost | 102 / 167 s, 0 / 0 | 111 / 175 s, 0 / 0 | 127 / 204 s, 0 / 0 |
| weak: time, balls lost | 105 / 165 s, 0 / 1 | 124 / 183 s, 1 / 3 | 139 / 196 s, 2 / 4 |

Whole games with 3 lives:

| Bot | reached Level 2 | reached Level 3 | won |
|---|---|---|---|
| good | 100% | 100% | 100% |
| weak | 99% | 75% | 35% |
| weaker | 82% | 6% | 0% |

So the steps are even: each level loses the weaker bots about one more ball than the last, and only the good bot wins every time.

**The last bricks take about 30 s in every level,** about a quarter of the level's time. They are almost always in the top corners, against the side walls. I tried side gutters on Level 3 (opening columns 0 and 15), as the sources suggest. The ending got no shorter, so the gutters were not kept. The bot never aims at a brick, so a person will finish faster, and Laser is made for exactly this. Worth asking the author after playing.

## Time bonus (added after)

Each level got a clock: 180, 200 and 220 seconds. Seconds left at the clear score 10 each. With `make levelbot`, the median bonus is 700–870 per level for every bot, and 9 runs in 10 finish with time left. So the clock rewards speed but rarely runs out. If the author wants it to bite, the clocks can be shortened in the level files.

## Open questions for the author

1.  **Is the speed carry-over right?** Level 2 starts almost at top speed and Level 3 at top speed. The other way is to reset the speed at each level's start, and make later levels start a step higher.
2.  **Are the endings too slow?** If the last corner bricks drag, a level could end at 1 or 2 bricks left, or the corners could be left empty in later levels.
3.  **Is 3 lives for 3 levels too few?** A weaker player loses about 3 balls on the way to Level 3 (see above). *Answered:* the author raised it to 7 lives (2026-11-29). With 7, `make levelbot` gives: good bot wins 100%, weak 94%, weaker 7% (reaching Level 3 in 55% of games).
