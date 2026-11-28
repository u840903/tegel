# Tegel power-ups, slice 1: Fireball, Thru, Laser

*   **Author:** u840903
*   **Status:** Approved (2026-11-29)
*   **Date:** 2026-11-29
*   **Source:** [docs/planning/powerups_brief.md](../planning/powerups_brief.md)
*   **Builds on:** [docs/designs/tegel.md](tegel.md) (the game as built through M6). Where this design and that one disagree, this one wins for power-ups.

--------------------------------------------------------------------------------

## Overview

Tegel has one power-up today: the capsule that splits every ball into three. This design adds three more, each dropped by its own capsule brick:

*   **Fireball.** A brick hit by a burning ball explodes, together with the 8 bricks around it.
*   **Thru.** A ball with Thru breaks bricks without bouncing off them.
*   **Laser.** For 10 seconds, the A button fires two shots from the paddle.

Fireball and Thru are carried by the paddle, which shows them, and handed to the next ball that touches it. They last one trip: until that ball touches the paddle again. Laser belongs to the paddle itself.

Which power-up each capsule brick holds is written in the level data, so every player meets the same power-ups in the same places, and recorded games replay exactly. An unbroken capsule brick shows only that it holds something; the falling capsule shows which one.

All three are on Level 1 for now, two capsule bricks each, next to the existing multiball bricks. Later levels will each use a subset.

## The Problem

The author wants Tegel to be **intense**: lots happening at once, chain reactions, the screen full of action. Multiball gets part of the way. Up to 9 balls is busy, but every ball still does the same thing: hit a brick, bounce, hit a brick. Players learn the whole game within a few minutes, and there is nothing to chase beyond the next multiball capsule.

Brick-breakers that players rank highly (Arkanoid, DX-Ball, Shatter) keep the screen interesting by changing **what the ball does**, not only how many there are. Explosions, a ball that tunnels through a wall, and a paddle that shoots are the effects players most often name.

Three constraints shape the answer:

*   **Frame time.** The busiest frame today takes 20.8 ms against a 20 ms budget at 50 fps. Explosions and shots add work on top of that.
*   **Exact replays.** Recorded games are the main way bugs are found, because the author does not read code. Everything a power-up does must be part of the game state, counted in whole frames, and covered by the replay checksum.
*   **A 1-bit screen.** Up to 9 balls, 16 capsules, shots and particles, all white on black. Each power-up must be readable at a glance: which capsule is falling, which ball is burning, whether the paddle is carrying something.

## Goals

1.  **Three new power-ups: Fireball, Thru and Laser.** They are added next to the existing multiball, with the rules in the Technical Plan.
2.  **Fixed per level.** Each capsule brick holds exactly one power-up kind, written as a letter in the level data. Same for every player, exact in replays.
3.  **Readable at a glance on the device.** The author can tell the four capsule kinds apart while they fall, see when the paddle carries Fireball or Thru, see which balls burn or tunnel, and see when Laser is active and about to end. There are no numeric timers. The author judges this on the device.
4.  **All game rules stay in the core, replay exactly, and are tested.** All power-up state is part of the game state and the checksum, counted in whole frames. A test proves every new field changes the checksum. Each power-up has unit tests for applying, ending on the exact frame, catching it again, and clean-up on a lost life and a level clear.
5.  **50 fps holds in the worst case.** Stress is extended to 9 balls that are both Fireball and Thru, with Laser firing constantly. It runs 120 s on the device with 0 dropped frames (a frame over 25 ms counts as dropped; 20 ms is the target). When frame time runs short, only visual effects give way, in a written order. The game rules never react to frame time.
6.  **Built in steps the author can play.** Groundwork first, then Fireball, then Thru, then Laser. The author plays each on the device before the next one starts.
7.  **It feels more intense.** The author plays Level 1 and judges it. If it is fun, it is fun.

## Non-Goals

*   **The other power-ups:** Catch, Slow ball, Safety net, Expand paddle and Extra life. They are added later, only if playing shows the game needs relief.
*   **Power-downs, Warp (level skip) and Steering.**
*   **Audio.** No sound in this slice.
*   **Visible timers** for any power-up.
*   **Random drops,** or a random choice of power-up within one brick.
*   **Chain explosions.** Bricks destroyed by a Fireball explosion do not explode in turn.
*   **A plug-in or hook framework for power-ups.** One list of kinds and one switch statement are enough for four kinds.
*   **Any change to the game rules based on frame time.** Fewer balls, skipped shots or shorter effects in the core when frames run slow would break exact replays.
*   **New levels, a level editor, or per-level power-up subsets.** There is still one level.
*   **Changes to the control feel** approved in M1: the crank still moves the paddle in every state where it moved before.

## Open Questions

*   **Version 1 first?** M6 (the author's art) is not formally closed. The reviewers recommended finishing and tagging it before power-ups. Not yet decided.
*   **The capsule symbols.** A 16×8 capsule with a symbol per kind is proposed (3 dots, a flame, an arrow, two bars). Whether these read at arm's length is only known on the device.
*   **Thru strength.** A Thru ball goes up through the wall, bounces off the top wall and comes back down through the wall, breaking bricks both ways in one trip. That may clear too much. Playing decides; the limit can change to a number of bricks.

## Critical User Journeys (CUJs)

### CUJ 1: Fireball

*   **Given**: A game is in Play on Level 1.
*   **When**: The ball breaks an `F` capsule brick, the player catches the falling flame capsule with the paddle, and a ball then touches the paddle.
*   **Then**: When the capsule is caught, the paddle shows a flame. When the next ball touches the paddle, the flame moves to that ball, which now looks burning. The first brick that ball hits explodes together with the up to 8 bricks around it: the bricks flash, one large burst of particles flies out, and the screen shakes. The ball keeps bouncing and exploding bricks until it touches the paddle again, then it is a normal ball.

### CUJ 2: Thru, and Fireball with Thru

*   **Given**: A game is in Play, and the paddle carries a Thru charge (caught from a `T` capsule).
*   **When**: The next ball touches the paddle and flies up into the wall.
*   **Then**: The ball has the Thru look and breaks every brick in its path without bouncing, until it reaches the top wall, bounces there, and comes back down. Its Thru ends when it touches the paddle again. If the same ball also burns, every brick it passes explodes with its neighbours, leaving a 3-brick-wide tunnel.

### CUJ 3: Laser

*   **Given**: A game is in Play.
*   **When**: The player catches the two-bar capsule from an `L` brick and presses A.
*   **Then**: The paddle shows small cannons at both ends. Each A press fires two thin shots straight up, one from each cannon. Each shot breaks the first brick it hits. At most 3 pairs are in flight; extra presses do nothing until a pair is gone. After 10 seconds the cannons blink for one second and disappear.

### CUJ 4: Multiball with power-ups

*   **Given**: A ball is burning, and the player catches a multiball capsule.
*   **When**: The ball splits.
*   **Then**: All three balls burn. Each ends its trip separately when it touches the paddle.

### CUJ 5: Losing a life clears everything

*   **Given**: The paddle carries charges, some balls burn, and Laser is active.
*   **When**: The last ball falls off the bottom.
*   **Then**: The charges, burning and Thru balls, Laser and shots in flight are all gone. The next serve starts with a plain paddle and a plain ball.

## Technical Plan (Architecture)

The power-ups follow the structure the game already has: the **core** (`src/core/`, pure C, tested on the Mac) owns every rule and all state, and the **platform** (`src/platform/`) only reads that state and the frame's events to draw. Nothing below changes that split.

```text
  level data ('F' 'T' 'L' '*')
        |
        v
  Brick.power ----break----> Capsule.power ----caught by paddle----+
                                                                   |
                         +-----------------------------------------+
                         |                     |                   |
                    MULTIBALL             FIRE / THRU            LASER
                  split every ball     charge on the paddle    laser_frames = 500
                                        (up to 3 each)               |
                                              |                A press: 2 shots
                               next ball to touch the paddle         |
                               takes one charge: ball.fire /     shots fly up,
                               ball.thru, until its next         each breaks the
                               paddle touch (one trip)           first brick hit
                                              |
                        fire: hit brick + 8 around it break (no chains)
                        thru: bricks break, the ball does not bounce

  core: all of the above is game state, counted in whole frames, in the checksum
  platform: reads the state + events (EXPLOSION, LASER_FIRED, ...) and draws
```

### 1. Power-up kinds and level letters

*   One list of kinds: **none, multiball, fire, thru, laser**.
*   Each brick holds one kind. A plain brick holds "none". This replaces today's yes/no "drops a capsule" flag.
*   Each capsule carries the kind of the brick it fell from.
*   Level letters: `#` plain brick, `*` multiball, `F` Fireball, `T` Thru, `L` Laser, `.` empty. `level_check` rejects any other letter, as it does today. The limit of 16 capsule bricks per level stays, so every capsule brick can always drop its capsule.
*   On screen, every capsule brick looks the same, solid white. The kind shows only on the falling capsule.

### 2. Catching a capsule

When the paddle catches capsules, each one is applied in capsule-slot order (fixed order, so replays match):

*   **Multiball:** as today. Every ball splits into three, up to 9 balls; at 9 balls, 100 points.
*   **Fire:** the paddle gains one fire charge, up to 3. A catch at 3 charges gives 100 points.
*   **Thru:** the same with thru charges, up to 3.
*   **Laser:** the laser time is set to 500 frames (10 seconds), whether or not Laser was already active.

### 3. Handing an effect to a ball

Each ball has two new flags, **fire** and **thru**. When a ball bounces off the paddle:

1.  Its trip ends: fire and thru are cleared.
2.  If the paddle has a fire charge, the ball takes one: fire is set, and the charge count drops by one. The same for thru.

So the same ball can take both, and a ball that keeps returning to the paddle keeps using charges. When several balls touch the paddle in the same frame, they take charges in ball order, which is fixed, so replays match.

When a ball splits (multiball), the copies are exact copies, so they keep fire and thru. This is wanted: three burning balls.

### 4. Fireball

When a burning ball hits a brick:

*   That brick and every living brick among the 8 around it break, in a fixed order (row by row).
*   Each broken brick scores as usual, counts toward the ball's speed-up, and drops its capsule if it holds one.
*   Bricks broken by the explosion do not explode in turn: no chains.
*   The ball still bounces off the brick it hit, unless it also has Thru.
*   The core sends one **explosion** event at the centre brick instead of one "brick broken" event per brick. This keeps a big explosion to one event. It matters with 9 balls, where dozens of bricks can break in one frame and the event list holds 96.

### 5. Thru

When a ball with Thru touches a brick, the brick breaks but the ball is not pushed out and does not change direction. It still bounces off the walls, the top wall and the paddle. With fire as well, every brick it touches explodes as in §4.

The ball only touches each brick once, because the brick is gone after the first touch, so a Thru ball cannot break the same brick twice.

### 6. Laser

*   While the laser time is above zero, it counts down by one every Play frame. It doesn't count during Paused, Serve or any message screen.
*   In Play, an A press with Laser active fires a pair of shots, if at least 2 of the 6 shot slots are free. The shots start at the two ends of the paddle, just above it.
*   A shot moves straight up 6 px per frame. It is checked against the brick grid every frame; at 6 px per frame it cannot skip a 10 px brick. The first living brick it touches breaks (scored, counted and dropping its capsule as usual), and the shot is gone. A shot that reaches the top wall is gone.
*   Shots already in flight keep flying when the laser time runs out.
*   A is not used in Play today, so this needs no change to the input or the recording format. A in Serve still launches the ball and never fires.

### 7. When effects are cleared

*   **Losing a life, clearing the level, and every new serve** clear everything: fire and thru charges, the fire and thru flags of every ball, the laser time and all shots.
*   **Pausing** freezes everything; nothing counts down.
*   **A new game** starts from a cleared state (`game_new` already resets the whole game except the high score).

### 8. Game state and replays

All new state is part of the game state:

| What | Where |
|---|---|
| Kind per brick and per capsule | brick and capsule |
| fire and thru flags | each ball |
| fire charges, thru charges (0–3 each), laser frames (0–500) | one new "powers" group in the game |
| up to 6 shots, each with x and y | the same group |

Every field is added to the replay checksum. Counts are whole numbers of frames. A new test changes each field in turn and checks that the checksum changes, so a forgotten field is caught. The recording format goes from version 2 to 3, and version 2 recordings are refused with a clear message, as today. `tools/replay.c` prints the new state and names the new events.

### 9. What the player sees

The platform draws everything from the game state, through the existing overlay (`render_overlay`), so nothing new becomes a sprite.

*   **Capsules:** 16×8 instead of 12×6, one image per kind: three dots (multiball), a flame (Fireball), an arrow (Thru), two bars (Laser). The catch box in the core grows to 16×8 as well, so what you see is what catches.
*   **The paddle:** a small flame above the paddle per fire charge, and a small arrow per thru charge, so 1–3 marks show how many charges wait. With Laser, a short cannon at each end, blinking during the last 50 frames (one second).
*   **Balls:** four looks: plain, burning, thru, and burning with thru. Same 7×7 size.
*   **Shots:** thin 1×6 white lines.
*   **Explosion:** the up to 9 bricks flash, one burst of 12 particles at the centre instead of one burst per brick, and the screen shakes.
*   **Art:** the new images (capsule table, ball table, paddle marks) are generated by `tools/make_art.py` in the same flat style.

### 10. Frame time: what gives way

The worst case is 9 balls that are all burning and Thru, inside the wall, with Laser firing. The rules in the core never change under load. Only the platform's visual effects give way, by fixed counts rather than measured time, so the effect is the same on the device and in the Simulator:

1.  **At most 4 bursts per frame.** Further explosions and broken bricks in the same frame flash but make no particles.
2.  **Shake does not restart** while it is already running.
3.  **The ball trail is skipped** for balls beyond the first 3 when more than 3 balls are in play.

Stress is extended to this worst case: all balls burning with Thru, the laser time kept full, and a pair of shots fired automatically whenever two slots are free. It must run 120 s on the device with 0 dropped frames. The longest frame is recorded. If it fails, the next step is to measure where the time goes before cutting anything else.

### 11. Documents

*   [docs/designs/tegel.md](tegel.md) §8 Multiball gets a pointer to this design. Decision D4 (no general power-up system until a second power-up exists) is marked as replaced by this design.
*   `CLAUDE.md` gets the power-up milestone status.

## Alternatives Considered

### Effects go to every ball at once

*   **Pros**: Simpler: no charges, no hand-over at the paddle. Arguably more intense, since 9 balls burn at once.
*   **Cons**: Nothing for the player to do with it. It also creates the heaviest frames at the moment a capsule is caught.
*   **Reason for Rejection**: The author chose the visible hand-over: the paddle catches fire, and the fire moves to the next ball. Multiball still spreads it, because split balls keep their effects.

### All eight power-ups in one go

The eight are Fireball, Thru, Laser, Catch, Expand, Safety net, Slow and Extra life.

*   **Pros**: The full set is there at once.
*   **Cons**:
    *   It can't be judged by playing, because you couldn't tell which power-up made it fun or broke it.
    *   All their frame costs would land at once on less than 1 ms of headroom.
    *   About half of them calm the game down (Catch, Slow, Safety net, Extra life), which works against the goal.
*   **Reason for Rejection**: Every reviewer recommended slices. The author chose the three intense ones first, and the rest only if playing shows a need.

### A set of power-ups per brick, or random drops

*   **Pros**: More surprise.
*   **Cons**:
    *   A random choice needs a random-number generator in the core, plus care to keep replays exact.
    *   A set per brick no longer fits one letter per grid cell.
    *   Players would meet different power-ups in the same place, which works against "every player gets exactly the same capsules".
*   **Reason for Rejection**: The author wants the same capsules for every player. One kind per brick, written as a letter, does that with no new machinery.

### Thru limited by time or by a number of bricks

*   **Pros**: The strength can be tuned precisely.
*   **Cons**: An invisible limit ends without warning, which feels like a bug. A brick count also needs one more number per ball.
*   **Reason for Rejection**: "Until the ball touches the paddle again" is a limit the player can see and plan around. If it clears too much in play, a brick count is the fallback (see Open Questions).

### Laser on B, or hold A for automatic fire

*   **Pros**: B is unused, and is not under the thumb that rests near the crank. Holding A is less tiring than tapping.
*   **Cons**: Holding A needs a "held" bit in the input and a change to the recording format. B sits awkwardly too while the right hand turns the crank.
*   **Reason for Rejection**: The author chose A. A tap needs no format change, and the 6-shot cap stops tapping from flooding the screen.

### One "brick broken" event per brick in an explosion

*   **Pros**: Matches how single bricks work today. The flash and particles for each brick come for free.
*   **Cons**:
    *   A burning Thru ball can break dozens of bricks in a frame. With 9 balls, that overflows the 96-slot event list, and the extra effects are lost.
    *   One burst per brick would also need about 70 particles per explosion, more than the whole pool.
*   **Reason for Rejection**: One explosion event, one burst, and a flash on each broken brick read just as well and cost a fraction.

### Chain explosions

*   **Pros**: The biggest spectacle: one hit can clear a whole wall.
*   **Cons**:
    *   Unbounded work in one frame, which needs a queue and a cap.
    *   A single Fireball could end the level in one hit, which removes the game.
*   **Reason for Rejection**: Left out of this slice. It can be added later with a cap if playing asks for more.

### Cutting effects by measured frame time

*   **Pros**: Effects are only cut when they are actually too slow.
*   **Cons**: The Simulator and the device would look different. Problems would be harder to reproduce, and a slow frame cuts effects only after the damage is done.
*   **Reason for Rejection**: Fixed counts (4 bursts per frame, trails for 3 balls) behave the same everywhere, and the Stress test proves they are enough. Changing the game rules by frame time was never an option, because it breaks replays.

### Letters on the capsules

*   **Pros**: The Arkanoid convention, and players read them instantly.
*   **Cons**:
    *   An 8×8 letter does not fit a 12×6 capsule. Even at 16×8 it fills the whole capsule.
    *   The planned later power-ups clash: Slow and Safety net, Expand and Extra life.
*   **Reason for Rejection**: Four kinds can be told apart by simple shapes. Letters can come back with a bigger capsule if more kinds are added.

### Steering (push and pull the ball with the crank)

*   **Pros**: The most Playdate-specific idea.
*   **Cons**: The crank moves the paddle. Steering would take the crank away from the paddle, or share it, which changes the control feel approved in M1. It would also need a new input in the recording format.
*   **Reason for Rejection**: Left out by the author.

--------------------------------------------------------------------------------

## Non-Functional Requirements

*   **Performance.** 50 fps is a hard target. The Stress test in §10 is the pass bar for every milestone that adds load: 120 s on the device, 0 frames over 25 ms, with the longest frame recorded. No new sprites: everything new is drawn by `render_overlay` or painted into the cached brick layer.
*   **No allocation during play** (CONVENTIONS rule 2). All new state uses fixed arrays. New bitmaps are loaded or made in `*_init`.
*   **Exact replays.** Every new field is in the checksum. Recording format version 3.
*   **Rollback.** Each milestone is one commit, so reverting a milestone removes it whole.

--------------------------------------------------------------------------------

### Future Improvements

*   **The calming power-ups** (Catch with crank aiming, Slow, Safety net, Expand, Extra life), if playing shows the game needs relief.
*   **Chain explosions** with a cap.
*   **Per-level power-up subsets** once a second level exists.
*   **Capsule letters** on a bigger capsule, if more kinds make shapes hard to tell apart.

--------------------------------------------------------------------------------

## Detailed Implementation Plan

The work is four milestones, M7 to M10. Each ends with `make` passing, the author playing on the device, a `CLAUDE.md` update and one commit. Item numbers continue from the main design (which ends at 34).

Paths are relative to the project root. New constants live in `src/config.h` (CONVENTIONS rule 7). Names below are the names to use.

### M7: Groundwork (power-up kinds, capsules you can tell apart)

No new gameplay yet: `F`, `T` and `L` capsules fall and can be caught, but give 100 points until their milestone adds the effect. The point is to see the four capsules on the device.

#### 35. `src/config.h` (Modify)

*   `CAPSULE_W` 16, `CAPSULE_H` 8 (were 12 and 6).
*   Rename `CAPSULE_CAP_POINTS` to `POWER_CAP_POINTS` (100). It is used for a multiball catch at 9 balls, a fire or thru catch at 3 charges, and, during M7 only, for `F`, `T` and `L` catches.
*   `MAX_CHARGES` 3.

#### 36. `src/core/types.h` (Modify)

*   `typedef enum { POWER_NONE, POWER_MULTIBALL, POWER_FIRE, POWER_THRU, POWER_LASER } PowerKind;`
*   `Brick`: replace `bool drops_capsule` with `uint8_t power` (a `PowerKind`; `POWER_NONE` for a plain brick).
*   `Capsule`: add `uint8_t power`.
*   `Event`: add `uint8_t power` (the kind, for `EVENT_CAPSULE_CAUGHT`; `POWER_NONE` otherwise). `events_push` sets it to `POWER_NONE`. A new `events_push_power(list, type, x, y, power)` sets it.

#### 37. `src/core/level.c`, `src/core/level.h` (Modify)

*   Symbols: `.` empty, `#` plain, `*` multiball, `F` fire, `T` thru, `L` laser. `level_load` maps each letter to `Brick.power`. `level_check` accepts the new letters, and its capsule-brick count (at most `MAX_CAPSULES`) counts all four.
*   The header comment lists the symbols.

#### 38. `src/core/physics.c`, `src/core/physics.h` (Modify)

*   `capsule_spawn(game, x, y, power)` stores the kind. `break_brick` passes `bricks[r][c].power` and spawns only when it is not `POWER_NONE`.
*   `capsule_step(game, caught_kinds[MAX_CAPSULES])` fills the kinds caught this frame in slot order and returns how many.

#### 39. `src/core/game.c` (Modify)

*   `catch_capsules` loops over the caught kinds and pushes `EVENT_CAPSULE_CAUGHT` with the kind. Multiball as today. `POWER_FIRE`, `POWER_THRU` and `POWER_LASER` add `POWER_CAP_POINTS` for now.
*   `start_stress`: unchanged except for the renamed field (every brick becomes `POWER_NONE`). The Stress capsule refill cycles the four kinds by slot (`slot % 4 + 1`).

#### 40. `src/core/replay_format.c`, `src/core/replay_format.h` (Modify)

*   `REPLAY_VERSION` 3.
*   The checksum hashes `Brick.power` (replacing `drops_capsule`) and `Capsule.power`.

#### 41. `src/levels/level_01.c` (Modify)

Same shape as today (open shafts in columns 2 and 13, empty top row, 70 bricks). 8 capsule bricks, 2 of each kind: one of each in the top row (rewards getting on top) and one of each in the low row (an early power-up).

```text
................
##.*##F##T##L.##
##.##########.##
##.##########.##
##.##########.##
................
##.#F##*L##T#.##
................
```

#### 42. `src/platform/render.c` (Modify)

*   Load `images/capsule` as a 4-frame table (`capsule-table-16-8.png`): frame 0 multiball, 1 fire, 2 thru, 3 laser. Draw each falling capsule with the frame for its kind. If the table is missing, every kind uses the existing placeholder capsule.

#### 43. `src/platform/fx.c` (Modify)

*   `EVENT_CAPSULE_CAUGHT` still squashes the paddle for every kind.

#### 44. `tools/make_art.py`, `Source/images/` (Modify)

*   `make_capsule` writes `capsule-table-16-8.png`: a thin outlined 16×8 box, each frame with one symbol in the middle:
    *   three dots (multiball)
    *   a flame, a small upward triangle on a stem (fire)
    *   an upward arrow (thru)
    *   two vertical bars (laser)
*   Delete `capsule.png`.

#### 45. `tools/replay.c` (Modify)

*   Print each capsule's kind and the kinds in the brick map (`*`, `F`, `T`, `L`). Name the kind on `CapsuleCaught`.

#### 46. Tests (Modify)

*   `tests/test_level.c`: the new letters load to the right kinds. An unknown letter is still rejected. Level 1 has 2 of each kind.
*   `tests/test_game.c`: a caught `F`, `T` or `L` gives `POWER_CAP_POINTS` (M7 behaviour). Two different kinds caught on the same frame both apply, in slot order. Existing capsule tests use `power` instead of `drops_capsule`.
*   `tests/test_replay.c`: **checksum field test**. Change each power-related field in turn (brick power and capsule power now; each new field as M8–M10 add it) and check that `game_checksum` changes.

**M7 exam.** Claude checks: `make` passes, a Simulator run shows the four capsules. Author checks: the four falling capsules can be told apart on the device at arm's length.

### M8: Fireball

#### 47. `src/config.h` (Modify)

*   `FX_EXPLOSION_PARTICLES` 12, `FX_MAX_BURSTS_PER_FRAME` 4, `FX_TRAIL_BALLS` 3.

#### 48. `src/core/types.h` (Modify)

*   `Ball`: add `bool fire`.
*   New `typedef struct { int fire_charges; } Powers;` (0..`MAX_CHARGES`), added to `Game` as `powers`. M9 and M10 add their fields to it.
*   `EventType`: add `EVENT_EXPLOSION` (at the centre brick).

#### 49. `src/core/physics.c`, `src/core/physics.h` (Modify)

*   `bounce_off_paddle(Game* game, Ball* ball, EventList* events)` replaces the current signature, so it can reach the charges. After the bounce: clear `ball->fire`. Then, if `fire_charges > 0`, set `ball->fire` and decrement.
*   New `explode(game, row, col, events)`:
    *   Breaks the centre brick and every living brick in rows `row-1..row+1` and columns `col-1..col+1` that is inside the grid, row by row, left to right.
    *   Each one goes through the same scoring, counting and capsule drop as `break_brick`, but pushes no `EVENT_BRICK_BROKEN`.
    *   Pushes one `EVENT_EXPLOSION` at the centre brick.
    *   No chains: `explode` never calls itself.
*   `collide_bricks`: when the ball has `fire`, call `explode` instead of `break_brick` for each brick it hits. The bounce code after it is unchanged.

#### 50. `src/core/game.c` (Modify)

*   `catch_capsules`: `POWER_FIRE` adds a charge if below `MAX_CHARGES`, otherwise `POWER_CAP_POINTS`.
*   New `powers_reset(game)`: zeroes `Powers` and clears every ball's `fire`. Called in `enter_serve`, on life lost, and on level clear, next to `capsules_clear`.
*   Stress: after each step, every ball has `fire` set and `fire_charges` is 3.

#### 51. `src/core/replay_format.c` (Modify)

*   New `checksum_powers` hashes the `Powers` group (`fire_charges` now; M9 and M10 add theirs). The per-ball hash adds `fire`.

#### 52. `src/platform/render.c` (Modify)

*   **Ball looks:** load `images/ball` as a 4-frame table (`ball-table-7-7.png`): 0 plain, 1 fire, 2 thru, 3 fire and thru. `render_overlay` picks the frame from the ball's flags. The placeholder fallback is the plain ball.
*   **Paddle marks:** in `render_overlay`, draw one 5×4 flame mark (`images/power-marks`, a 2-frame table `power-marks-table-5-4.png`: 0 flame, 1 arrow) per fire charge. The marks sit in a row centred above the paddle, 2 px apart and 2 px above its top edge. They are covered by the paddle area's dirty rect.

#### 53. `src/platform/fx.c`, `src/platform/fx.h` (Modify)

*   `EVENT_EXPLOSION`: flash the centre cell and each of the 8 neighbours that are now empty, start one burst of `FX_EXPLOSION_PARTICLES` at the centre, and start the shake (unless Reduce Flashing).
*   **Bursts per frame:** count bursts started this frame (brick breaks and explosions). After `FX_MAX_BURSTS_PER_FRAME`, further ones only flash.
*   **Shake:** an event starts the shake only if it is not already running.
*   **Trail:** `render_overlay` draws trails only for balls 0..`FX_TRAIL_BALLS`-1 when more than `FX_TRAIL_BALLS` balls are in play.

#### 54. `tools/make_art.py`, `Source/images/` (Modify)

*   `ball-table-7-7.png`:
    *   0: the round ball
    *   1: the round ball with a 1-pixel ring gap and 4 flame pixels on top
    *   2: a ring (hollow) ball
    *   3: a ring ball with the flame pixels
*   `power-marks-table-5-4.png`: a flame and an up arrow.
*   Delete `ball.png`.

#### 55. Tests (Modify)

*   `tests/test_physics.c`:
    *   explosion breaks the 3×3 block
    *   corner and edge bricks only break inside the grid
    *   no chain
    *   score and `bricks_broken` count every brick
    *   capsule bricks in the blast drop capsules
    *   one `EVENT_EXPLOSION` and no `EVENT_BRICK_BROKEN`
*   `tests/test_game.c`:
    *   a charge goes to the next ball touching the paddle
    *   the trip ends at the next paddle touch
    *   charges cap at 3 and a 4th catch gives points
    *   split balls keep `fire`
    *   life lost and level clear clear everything
*   `tests/test_replay.c`: the checksum field test covers `fire_charges` and `Ball.fire`. Stress runs 6000 frames with every ball burning.

**M8 exam.** Author checks: play Level 1 with Fireball (CUJ 1, CUJ 4), and Stress for 120 s with 0 dropped. The longest frame is recorded.

### M9: Thru

#### 56. Core (Modify)

The core files are `src/core/types.h`, `physics.c`, `game.c` and `replay_format.c`:

*   `Ball.thru`; `Powers.thru_charges`.
*   `bounce_off_paddle` ends and hands over `thru` exactly like `fire`.
*   `collide_bricks`: when the ball has `thru`, break (or explode, with `fire`) each overlapped brick, but skip the push-out and the reflection.
*   `catch_capsules`: `POWER_THRU` like `POWER_FIRE`.
*   `powers_reset` clears `thru`.
*   Stress sets `thru` on every ball as well.
*   The checksum adds both fields.

#### 57. `src/platform/render.c` (Modify)

*   The arrow mark per thru charge, in the same row after the flames.
*   Ball frames 2 and 3 are already in the table from M8.

#### 58. Tests (Modify)

*   A thru ball passes through a column of bricks without changing direction.
*   It still bounces off the walls and the paddle.
*   Fire with thru explodes every brick on its path.
*   The trip ends at the paddle.
*   Splitting keeps `thru`.
*   The checksum field test covers both fields.

**M9 exam.** Author: play with Thru and Fireball with Thru (CUJ 2); Stress 120 s with every ball burning and Thru, 0 dropped.

### M10: Laser

#### 59. `src/config.h` (Modify)

*   `LASER_FRAMES` 500, `LASER_WARN_FRAMES` 50, `MAX_SHOTS` 6, `SHOT_SPEED` 6.0f, `SHOT_W` 1, `SHOT_H` 6.

#### 60. Core (Modify)

The core files are `src/core/types.h`, `physics.c`, `game.c` and `replay_format.c`:

*   `typedef struct { bool active; float x, y; } Shot;`
*   `Powers`: `int laser_frames; Shot shots[MAX_SHOTS];`
*   `EventType`: add `EVENT_LASER_FIRED` (at the paddle).
*   `catch_capsules`: `POWER_LASER` sets `laser_frames = LASER_FRAMES`.
*   In `step_play`, after the paddle moves and before the balls move:
    *   if `input->a_pressed && laser_frames > 0` and at least 2 shot slots are free, fill the first two free slots with shots at `x = paddle.x - PADDLE_W/2 + 2` and `x = paddle.x + PADDLE_W/2 - 2`, `y = PADDLE_Y - PADDLE_H/2 - SHOT_H/2`, and push `EVENT_LASER_FIRED`.
    *   Then `laser_frames` counts down by one if above zero.
*   New `shots_step(game, events)`, called after the balls move:
    *   Each active shot moves up `SHOT_SPEED`.
    *   If its top passes `WALL_TOP` it is removed.
    *   Otherwise, the brick cell under its top end is checked. A living brick breaks through `break_brick` (always one brick: shots never explode, even while a ball burns), and the shot is removed.
*   `powers_reset` zeroes `laser_frames` and all shots.
*   Stress keeps `laser_frames` full and fires a pair whenever 2 slots are free.
*   The checksum adds `laser_frames` and each shot.

#### 61. `src/platform/render.c` (Modify)

*   While `laser_frames > 0`, draw a 3×3 cannon at each end of the paddle, on its top edge. During the last `LASER_WARN_FRAMES`, draw them only on every other group of 5 frames, so they blink.
*   Draw each active shot as a `SHOT_W`×`SHOT_H` white line in `render_overlay`, with a dirty rect per shot.

#### 62. Tests (Modify)

*   A press with Laser fires two shots. A press with fewer than 2 free slots does nothing.
*   A shot breaks the first brick in its column and is gone.
*   A shot at the top wall is gone.
*   `laser_frames` counts only in Play and ends on the exact frame.
*   A catch during Laser restarts it at 500.
*   A in Serve launches and never fires.
*   Life lost clears shots and Laser.
*   The checksum field test covers `laser_frames` and the shots.

**M10 exam.** Author: play with Laser (CUJ 3, CUJ 5); Stress 120 s with every ball burning and Thru and Laser firing, 0 dropped.

### Documents (with each milestone)

#### 63. `docs/designs/powerups.md` (Create)

This design, moved from `design_draft.md` when finalized.

#### 64. `docs/designs/tegel.md` (Modify, M7)

*   §8 Multiball: a pointer to `powerups.md` for power-up kinds and capsule catching.
*   D4 marked as replaced by the power-up design.
*   §12 Stress: a pointer to `powerups.md` §10.

#### 65. `CLAUDE.md`, `README.md` (Modify, every milestone)

*   `CLAUDE.md`: the milestone status and results (Stress numbers).
*   `README.md` "How to play": the capsules and what each does.

### Verification Plan

*   **Build:** `make` (runs `make test` first) and `make DEBUG=1`, with no warnings (`-Werror`).
*   **Unit tests:** `make test` with address and undefined-behaviour checks. The new tests are listed per milestone. The checksum field test must cover every new field.
*   **Replay:** after each milestone, a new device recording replays on the Mac with every checksum matching (`make fetch-rec`, `make replay`).
*   **Simulator:** each milestone is checked in the Simulator before a device build (CONVENTIONS rule 10).
*   **Device:** the author's exam per milestone, including the Stress run (120 s, 0 dropped, longest frame recorded).
