# Tegel power-ups, slice 1: Fireball, Unstoppable, Laser

*   **Author:** u840903
*   **Status:** Approved (2026-11-29), after an EGM review (Stages 5–9). The review reports and their resolution are in [docs/planning/powerups-review/](../planning/powerups-review/).
*   **Date:** 2026-11-29
*   **Source:** [docs/planning/powerups_brief.md](../planning/powerups_brief.md)
*   **Builds on:** [docs/designs/tegel.md](tegel.md), the game as built through M6. M7 (item 64) brings tegel.md's §8 up to date, so the two documents don't disagree.

--------------------------------------------------------------------------------

## Overview

Tegel has one power-up today: the multiball capsule, which splits every ball into three. This design adds three more, each dropped by its own capsule brick:

*   **Fireball.** A brick hit by a burning ball explodes, together with up to 8 bricks around it.
*   **Unstoppable.** A ball with Unstoppable breaks bricks without bouncing off them.
*   **Laser.** For 10 seconds, the A button fires two shots from the paddle.

**How Fireball and Unstoppable reach a ball:**

*   Each caught Fireball or Unstoppable capsule gives the paddle one **charge** (up to 3 of each). The paddle shows its charges as small marks.
*   Each ball that bounces off the paddle takes one charge of each kind waiting.
*   The effect lasts **one trip**: until that ball bounces off the paddle again.

Laser belongs to the paddle itself.

**Where the power-ups come from:**

*   Which power-up each capsule brick holds is written in the level data. Every player meets the same power-ups in the same places, and recorded games replay exactly.
*   An unbroken capsule brick looks the same whatever it holds; the falling capsule shows which power-up it is.

**Level 1 changes:**

*   It now has 2 capsule bricks of each kind: multiball, Fireball, Unstoppable and Laser.
*   **Multiball drops from 6 capsule bricks to 2.** The author decided this on purpose, so the four kinds are equally common.
*   Later levels will each use a subset of the kinds.

## The Problem

The author wants Tegel to be **intense**: lots happening at once, chain reactions, the screen full of action.

Multiball gets part of the way. Up to 9 balls is busy, but every ball still does the same thing: hit a brick, bounce, hit a brick. In the author's playtesting, the whole game is learned within a few minutes, and there is nothing to chase beyond the next multiball capsule.

The author collected reviews and player FAQs of well-regarded brick-breakers (Arkanoid, DX-Ball, Shatter). In them, the effects most often named are the ones that change **what the ball does**, not how many balls there are:

*   explosions
*   a ball that tunnels through the bricks
*   a paddle that shoots

Three constraints shape the answer:

*   **Frame time.** At 50 fps a frame has 20 ms. Today the busiest Stress frame takes 20.8 ms. That is 0.8 ms over the 20 ms target, and 4.2 ms under the 25 ms at which a frame counts as dropped. Explosions and shots add work on top of that.
*   **Exact replays.** Recorded games are the main way bugs are found, because the author does not read code. Everything a power-up does must be part of the game state, counted in whole frames, and covered by the replay checksum.
*   **A 1-bit screen.** Up to 9 balls, 16 capsules, shots and particles, all white on black. Each power-up must be readable at a glance: which capsule is falling, which ball burns, whether the paddle carries a charge.

## Goals

1.  **Three new power-ups: Fireball, Unstoppable and Laser.** They are added next to the existing multiball, with the rules in the Technical Plan.
2.  **Fixed per level.** Each capsule brick holds exactly one power-up kind, written as a letter in the level data. It is the same for every player and exact in replays.
3.  **Readable at a glance on the device.** The author can:
    *   tell the four capsule kinds apart while they fall
    *   see when the paddle carries Fireball or Unstoppable charges
    *   see which balls burn or tunnel
    *   see when Laser is active and about to end

    There are no numeric timers.
4.  **All game rules stay in the core, replay exactly, and are tested.** All power-up state is part of the game state and the checksum, counted in whole frames. A test proves that every field it lists is in the checksum. Each power-up has unit tests for:
    *   applying it
    *   ending it on the exact frame
    *   catching it again
    *   the clean-up on a new serve
5.  **50 fps holds under Stress.** Stress is the debug performance test (tegel.md §12, "Debug tools"). It is extended to the worst case: 9 balls that are both Fireball and Unstoppable, with Laser firing constantly.
    *   **Pass:** 120 s on the device with 0 frames over 25 ms.
    *   **Recorded:** the longest frame, at every milestone, against the 20 ms target.
    *   Under heavy load, only visual effects are reduced, by the fixed per-frame rule in §10. The game rules never react to frame time.
6.  **Built in steps the author can play.** Groundwork first, then Fireball, then Unstoppable, then Laser. The author plays each on the device before the next one starts.
7.  **It feels more intense.** The author plays Level 1 on the device and judges whether it is more intense than before.

## Non-Goals

*   **The other power-ups:** Catch, Slow, Safety net, Expand and Extra life. They are added later, only if playing shows the game is too hard to stay alive in.
*   **Power-downs, Warp (level skip) and Steering.**
*   **Audio.** No sound in this slice.
*   **Visible timers** for any power-up.
*   **Random drops,** or a random choice of power-up within one brick.
*   **Chain explosions.** Bricks destroyed by a Fireball explosion do not explode in turn.
*   **A plug-in or hook framework for power-ups.** One list of kinds and one switch statement are enough for four kinds.
*   **Any change to the game rules based on frame time.** Fewer balls, skipped shots or shorter effects in the core when frames run slow would break exact replays.
*   **New levels, a level editor, or per-level power-up subsets.** There is still one level.
*   **Changes to the control feel** approved in M1. The crank still moves the paddle in every state where it moved before.
*   **Closing version 1 first.** The author decided to start M7 directly, without tagging M6 as version 1.

## Open Questions

*   **The capsule letters.** A 16×8 capsule with a letter per kind (§9). Whether the four read apart at arm's length is only known on the device, at the M7 exam.
*   **Unstoppable strength.** A Unstoppable ball goes up through the bricks, bounces off the top wall and comes back down through them, breaking bricks both ways in one trip. Split copies don't inherit Unstoppable (§3), so at most a few balls tunnel at once. If it still clears too much, the fallback is a fixed number of bricks per trip.

## Critical User Journeys (CUJs)

### CUJ 1: Fireball

*   **Given**: A game is in Play on Level 1.
*   **When**: The ball breaks an `F` capsule brick, the player catches the falling F capsule with the paddle, and a ball then bounces off the paddle.
*   **Then**:
    *   When the capsule is caught, an F mark appears above the paddle.
    *   When the next ball bounces off the paddle, the mark disappears and that ball looks like it is burning.
    *   The first brick that ball hits explodes, together with up to 8 neighbouring bricks: the broken bricks flash, one large burst of particles flies out, and the screen shakes.
    *   The ball keeps bouncing and exploding bricks until it bounces off the paddle again. Then it is a plain ball.

### CUJ 2: Unstoppable, and Fireball with Unstoppable

*   **Given**: A game is in Play, and the paddle carries an Unstoppable charge (caught from a `U` capsule).
*   **When**: The next ball bounces off the paddle and flies up into the bricks.
*   **Then**:
    *   The ball has the Unstoppable look and breaks every brick in its path without bouncing.
    *   It reaches the top wall, bounces there, and breaks bricks on its way back down.
    *   Its Unstoppable ends when it bounces off the paddle again.
    *   If the same ball also burns, every brick it passes explodes with its neighbours, leaving a path of explosions about 3 bricks wide.

### CUJ 3: Laser

*   **Given**: A game is in Play.
*   **When**: The player catches the two-bar capsule from an `L` brick and presses A.
*   **Then**:
    *   For 10 seconds the paddle shows a small cannon at each end.
    *   Each A press fires two thin shots straight up, one from each cannon. Each shot breaks the first brick it hits.
    *   At most 3 pairs are in flight. Extra presses do nothing until a pair is gone.
    *   During the last second the cannons blink, then disappear.

### CUJ 4: Multiball with power-ups

*   **Given**: A ball is burning, and the player catches a multiball capsule.
*   **When**: The ball splits into three.
*   **Then**: The original ball keeps burning. The two new balls are plain. This keeps a burning or Unstoppable ball from multiplying into nine.

### CUJ 5: A new serve clears everything

*   **Given**: The paddle carries charges, some balls burn, and Laser is active.
*   **When**: The last ball falls off the bottom.
*   **Then**: The charges, the burning and Unstoppable balls, Laser and the shots in flight are all gone. The next serve starts with a plain paddle and a plain ball.

--------------------------------------------------------------------------------

## Technical Plan (Architecture)

The power-ups follow the structure the game already has:

*   The **core** (`src/core/`, pure C, tested on the Mac) owns every rule and all state.
*   The **platform** (`src/platform/`) only reads that state and the frame's events to draw.

Nothing below changes that split. In this document, "the bricks" means the brick grid and "walls" means the screen edges.

```text
  level data ('*' 'F' 'U' 'L')
        |
        v
  Brick.power ---broken---> Capsule.power ---caught by the paddle---+
                                                                    |
                      +---------------------------------------------+
                      |                     |                       |
                 MULTIBALL            FIRE / UNSTOPPABLE                 LASER
              every ball splits;   one charge on the paddle   laser time = 10 s
              copies are plain     (up to 3 of each)                |
                                          |                   A press: 2 shots
                           the next ball to bounce off the            |
                           paddle takes one charge, for one     each shot breaks
                           trip (until its next paddle bounce)  the first brick hit
                                          |
                     fire: the hit brick + up to 8 around it break (no chains)
                     unstoppable: bricks break, the ball does not bounce off them

  core: all of the above is game state, counted in whole frames, in the checksum
  platform: reads the state and the events (EXPLOSION with its broken cells) and draws
```

### 1. Power-up kinds and level letters

*   One list of kinds: `POWER_NONE`, `POWER_MULTIBALL`, `POWER_FIRE`, `POWER_UNSTOPPABLE`, `POWER_LASER`.
*   Each brick holds one kind. A plain brick holds `POWER_NONE`. This replaces today's yes/no "drops a capsule" flag.
*   Each capsule carries the kind of the brick it fell from. A capsule is never created with `POWER_NONE`. If one ever exists (for example, built by hand in a test), it is ignored: catching it does nothing and it is not drawn.
*   Level letters:
    *   `.` empty
    *   `#` plain brick
    *   `*` multiball
    *   `F` Fireball
    *   `U` Unstoppable
    *   `L` Laser

    Every letter except `.` is a living brick. `level_check` rejects any other letter, as it does today. The limit of 16 capsule bricks per level stays, so every capsule brick can always drop its capsule.
*   On screen, capsule bricks of every kind keep today's capsule-brick image (solid white, unlike the grey plain bricks). The kind shows only on the falling capsule.

### 2. Catching a capsule

When the paddle catches capsules, each one is applied in capsule-slot order. The order is fixed, so replays match.

*   **Multiball:** as today, except for the copies' effects (§3). Every ball splits into three, up to 9 balls. At 9 balls, a catch gives 100 points.
*   **Fire:** the paddle gains one fire charge, up to 3. At 3 charges a catch gives 100 points. Level 1 has only 2 `F` bricks, so 3 is a safety limit for later levels.
*   **Unstoppable:** the same, with Unstoppable charges.
*   **One kind on the paddle.** Catching Unstoppable removes any waiting fire charges, and catching Fire removes any waiting Unstoppable charges (the author's change after M9, 2026-11-29). So in normal play a ball no longer gets both; burning with Unstoppable remains only in Stress, as its worst case.
*   **Laser:** the laser time is set to 10 seconds, whether or not Laser was already active.

### 3. Handing an effect to a ball

Each ball has two new flags, `fire` and `unstoppable`. When a ball bounces off the paddle:

1.  Its trip ends: `fire` and `unstoppable` are cleared.
2.  If the paddle has a fire charge, the ball takes one: `fire` is set and the fire charges drop by one. The same applies to Unstoppable.

So one ball can carry both, and a ball that keeps returning to the paddle keeps using charges. When several balls bounce off the paddle in the same frame, they take charges in ball order, which is fixed, so replays match.

**When a ball splits (multiball), only the original keeps `fire` and `unstoppable`; the two copies are plain.** The author chose this so that a burning Unstoppable ball cannot multiply into nine and clear the level in moments.

### 4. Fireball

When a burning ball hits a brick:

*   That brick and every living brick among the 8 around it break, row by row and left to right.
*   Each broken brick scores as usual, counts toward the ball's speed-up, and drops its capsule if it holds one.
*   Bricks broken by the explosion do not explode in turn: no chains.
*   The ball still bounces off the brick it hit, unless it also has Unstoppable.
*   The core sends one **explosion** event at the centre brick, instead of one "brick broken" event per brick. The event lists exactly which of the 9 cells broke. Without that list the platform would have to guess from the grid, and could not tell a brick that just broke from a cell that was already empty.

One event per explosion keeps the 96-slot event list from overflowing. If it still overflows, only effects are lost, never game state, because the platform reads game state, not events, for everything except effects.

### 5. Unstoppable

When a ball with Unstoppable touches a brick, the brick breaks, but the ball is not pushed out and does not change direction. It still bounces off the walls and the paddle. If the ball also burns, every brick it touches explodes as in §4. A broken brick is gone, so an Unstoppable ball cannot break the same brick twice.

### 6. Laser

*   **Countdown.** While the laser time is above zero, it counts down by one every Play frame. It does not count in Serve, Paused or any message screen.
*   **Firing.** In Play, an A press while Laser is active fires a pair of shots, if at least 2 of the 6 shot slots are free. The shots start at the two ends of the paddle, just above it.
*   **Movement.** A shot moves straight up 6 px per frame. Every frame it is checked against the bricks. At 6 px per frame it cannot skip a 10 px brick.
    *   The first living brick it touches breaks (scored, counted and dropping its capsule as usual), and the shot is gone.
    *   A shot that reaches the top wall is gone.
    *   A shot outside the brick grid, for example fired from the paddle's end near a side wall, hits nothing and flies on to the top wall.
*   **Shots and other objects.** Shots pass through balls and falling capsules. A shot always breaks exactly one brick; shots never explode.
*   **When Laser ends.** Shots already in flight keep flying.
*   **The A button.** A is not used in Play today, so this needs no change to the input or the recording format. A in Serve still launches the ball and never fires.

### 7. When effects are cleared

*   **Every new serve** clears everything: fire and Unstoppable charges, the `fire` and `unstoppable` flags of every ball, the laser time and all shots.

    A lost life and a cleared level always lead to a new serve, or to the end of the game. Nothing counts down in between, and the marks, cannons and shots are drawn only in Serve and Play, so one clean-up at the serve is enough.
*   **Pausing** freezes everything; nothing counts down.
*   **A new game** starts from a cleared state (`game_new` already resets the whole game except the high score).

### 8. Game state and replays

All new state is part of the game state:

| What | Where |
|---|---|
| Kind per brick and per capsule | brick and capsule |
| `fire` and `unstoppable` flags | each ball |
| fire charges and Unstoppable charges (0–3 each), laser time (0–500 frames) | one new group, `Powers`, in the game |
| up to 6 shots, each with an active flag, x and y | the same group |

**Checksum:**

*   Every field is added to the replay checksum. Counts are whole numbers of frames.
*   A test changes each listed field in turn and checks that the checksum changes. The test's list of fields sits next to the `Powers` definition, with a note to update both together. This proves that every listed field is in the checksum. It does not catch a field that is missing from both the checksum and the list, which is why the list sits next to the definition.

**Recordings:**

*   The recording format goes from version 2 to 3, and version 2 recordings are refused with an error message, as today.
*   A recording replays only on the build that made it; the replay tool reports a commit mismatch otherwise. The reference recording is made again at each milestone.
*   `tools/replay.c` prints the power-up state and the shots, and names the explosion event.

### 9. What the player sees

The platform draws everything from the game state, through the existing overlay (`render_overlay`), so nothing new becomes a sprite. `render_overlay` already draws nothing while a message box or full-screen art is up, so marks, cannons and shots show only in Serve and Play.

*   **Capsules.** 16×8 instead of 12×6: a solid white capsule with rounded corners and a black letter, **M** multiball, **F** Fireball, **U** Unstoppable, **L** Laser. (The author chose letters over symbols after seeing the first M7 build, and renamed Thru to Unstoppable during M9, 2026-11-29; its letter is U.)

    The catch area in the core grows to 16×8 as well, so what you see is what catches. This also makes every capsule, multiball included, a little easier to catch than today.
*   **The paddle.** While fire charges wait, flames rise from the paddle, taller with more charges (1–3), animated. (First built as small F marks; the author found them boring, 2026-11-29.) Unstoppable's look is decided in M9.
*   **Banner.** Catching a capsule shows its name (MULTIBALL, FIREBALL, UNSTOPPABLE, LASER) in large black letters, like a pinball machine: a white glow with edges slanted like "/", faded at its edges with a Bayer dither, sweeps the screen from the left edge to the right edge in about 0.3 s; letters under it are black, and once it has passed they glow white and fade out over about 0.25 s (an afterglow). Unlit parts are transparent. Balls and capsules are drawn over it. The catch event carries the caught kind for this (`Event.data`; for an explosion, `data` is the cell mask). The game says MULTIBALL and FIREBALL out loud with the banner (see [speech.md](speech.md)); UNSTOPPABLE and LASER come later as data. 1–3 marks show how many charges wait. With Laser, a short cannon sits at each end and blinks during the last second.
*   **Balls.** Four looks, all 7×7: plain, burning, Unstoppable, and burning with Unstoppable.
*   **Shots.** Thin 1×6 white lines.
*   **Explosion.** Each broken cell flashes, one burst of 12 particles flies out from the centre (instead of one burst per brick), and the screen shakes as it does today for a broken brick. The shake respects Reduce Flashing, the Playdate's accessibility setting, as today.
*   **Art.** The new images (the capsule table, the ball table and the paddle marks) are generated by `tools/make_art.py`, matching the existing ball and capsule art.

### 10. Frame time

The worst case is 9 balls that are all burning and Unstoppable, inside the bricks, with Laser firing. The rules in the core never change under load.

**Stress runs the normal Play step.** It no longer keeps its own copy of the game step. Each frame it:

*   feeds the normal input, with A pressed while Laser is active
*   tops up the state: every ball has `fire` and `unstoppable`, both charge counts are full, and the laser time is full
*   after the step, refills bricks and capsules and skips the lost-life and level-clear checks

So Stress measures the same code the player runs, and later power-ups need no Stress copy.

**Plan:**

1.  M8, M9 and M10 are built without any cuts to effects. Each runs Stress on the device and records the longest frame.
2.  If a milestone's Stress run fails (a frame over 25 ms), one fallback is already approved: **under load, an explosion flashes only its centre cell.** The likely new cost is redrawing up to 9 brick cells per explosion, many times per frame. "Under load" means more than a fixed number of explosions in one frame, a count rather than a measured time, so the Simulator and the device behave the same.
3.  If Stress still fails after that, measure where the time goes before cutting anything else.

### 11. Risks

| Risk | Where it is handled | Mitigation |
|---|---|---|
| Frames over 25 ms with explosions | §10 | Stress runs the real game step at every milestone; one pre-approved fallback (centre-only flash); measure before any further cut |
| Clearing the level too fast | §3, Open Questions | split copies are plain; fallback: Unstoppable limited to a number of bricks per trip |
| Event list overflow | §4 | one event per explosion; a lost event loses only an effect, never game state |
| A field forgotten in the checksum | §8 | field-by-field checksum test, with its list next to the `Powers` definition |
| Recordings across milestones | §8 | a recording replays only on its own build; the reference recording is made again each milestone |
| Capsules can't be told apart | §9, Open Questions | distinct shapes; judged at the M7 exam before any effect is built |
| Shake running almost constantly | §9 | uses today's shake (already respects Reduce Flashing); revisited after playing |

### 12. Documents

These are the document updates for every milestone. Items 64 and 65 in the plan carry them out:

*   **[docs/designs/tegel.md](tegel.md), in M7:**
    *   §8 Multiball: update its main text to current facts (9 balls, 16 capsule slots, every ball splits) and point to this design for power-ups.
    *   §12 "Debug tools": Stress points to §10 here.
    *   Mark the rejected "general power-up system" entry (decision D4) as replaced by this design.
*   **[docs/planning/concepts_brief.md](../planning/concepts_brief.md), in M7:** decision D4 is marked as replaced.
*   **At every milestone:**
    *   `CLAUDE.md` gets the milestone status and the Stress result.
    *   `README.md` "How to play" describes the capsules added so far.

## Alternatives Considered

### Effects go to every ball at once

*   **Pros**: Simpler, with no charges and no hand-over at the paddle. 9 balls would burn at once.
*   **Cons**: The player has no decision to make about which ball gets the effect. It also creates the heaviest frames at the moment a capsule is caught.
*   **Reason for Rejection**: The visible hand-over (the paddle carries the charge, and the next ball takes it) gives the player something to watch and plan. The author chose it.

### Split copies keep their effects

*   **Pros**: Three burning balls from one, which is the biggest spectacle.
*   **Cons**: A burning Unstoppable ball that splits twice gives 9 burning Unstoppable balls, each cutting a path of explosions up and down the bricks. That clears a 70-brick level about as fast as chain explosions would, and the speed-up arrives within one or two trips.
*   **Reason for Rejection**: The author chose plain copies. Two other limits were considered: Unstoppable limited to a number of bricks, and copies keeping only Fire. Both were rejected as less simple.

### All eight power-ups in one go

The eight are Fireball, Unstoppable, Laser, Catch, Expand, Safety net, Slow and Extra life.

*   **Pros**: The full set is there at once.
*   **Cons**:
    *   It can't be judged by playing, because it would be impossible to tell which power-up made the game fun or broke it.
    *   All their frame costs would land at once, while the busiest frame is already over the 20 ms target.
    *   Half of them (Catch, Slow, Safety net, Extra life) calm the game down, which works against the goal.
*   **Reason for Rejection**: Slices of 2–3 can be judged by playing. The author chose the three intense ones first.

### A set of power-ups per brick, or random drops

*   **Pros**: More surprise.
*   **Cons**:
    *   A random choice needs a random-number generator in the core, plus care to keep replays exact.
    *   A set per brick no longer fits one letter per grid cell.
    *   Players would meet different power-ups in the same place.
*   **Reason for Rejection**: The author wants every player to get the same capsules. One kind per brick, written as a letter, does that with no new machinery.

### Unstoppable limited by time or by a number of bricks

*   **Pros**: The strength can be tuned precisely.
*   **Cons**: An invisible limit ends without warning, which feels like a bug. A brick count also needs one more number per ball.
*   **Reason for Rejection**: "Until the ball bounces off the paddle again" is a limit the player can see and plan around. A brick count stays the fallback (Open Questions).

### Catching the same kind again: reset, extend or points

*   **Pros**: Each is simple.
*   **Cons**: Resetting or extending one charge wastes the second capsule, and points alone don't feel like a power-up.
*   **Reason for Rejection**: Stacking charges (up to 3) is visible on the paddle, and every capsule matters. Laser has a single timer, so for Laser a second catch restarts the 10 seconds.

### Laser limited by a number of shots

*   **Pros**: A clear limit.
*   **Cons**: A shot count would need a display, and the design has no visible counters.
*   **Reason for Rejection**: A fixed time, with a blink at the end, needs no counter.

### Laser on B, or hold A for automatic fire

*   **Pros**: B is unused. Holding A is less tiring than tapping.
*   **Cons**:
    *   Holding A needs a "held" bit in the input and a change to the recording format.
    *   Neither A nor B is easy to press while the right hand turns the crank.
*   **Reason for Rejection**: The author chose A. A tap needs no format change, and the 6-shot limit stops tapping from flooding the screen.

### Fireball with 4 neighbours instead of 8

*   **Pros**: A smaller blast, so slower clearing and less drawing.
*   **Cons**: A plus-shaped blast reads less like an explosion.
*   **Reason for Rejection**: The 3×3 block is the classic Fireball, and split copies being plain already limits how fast the bricks clear.

### One "brick broken" event per brick in an explosion

*   **Pros**: Matches how single bricks work today.
*   **Cons**:
    *   A burning Unstoppable ball can break up to 9 bricks per brick it touches. With several such balls, that overflows the 96-slot event list.
    *   One burst of 6–8 particles per brick would need up to 72 particles per explosion, more than the whole 64-particle pool.
*   **Reason for Rejection**: One explosion event that lists its broken cells, with one burst, is expected to read just as well at a fraction of the cost.

### Chain explosions

*   **Pros**: The biggest spectacle: one hit could clear the bricks.
*   **Cons**:
    *   Unbounded work in one frame, which needs a queue and a cap.
    *   A single Fireball could end the level in one hit, leaving nothing for the player to do on that level.
*   **Reason for Rejection**: Left out of this slice. It can be added later with a cap if playtesting shows a need.

### Building frame-time cuts before measuring

The cuts were: at most 4 particle bursts per frame, a shake that doesn't restart while running, and trails for the first 3 balls only.

*   **Pros**: Frame time is protected from the start.
*   **Cons**:
    *   The particle pool already limits the particle cost.
    *   The shake costs the same either way.
    *   Trails for 9 balls are already inside the measured 20.8 ms.
    *   "Trails for the first 3 balls" would flicker, because removing a ball moves the last ball into its slot.
    *   The likely new cost, redrawing brick cells for explosion flashes, was not on the list.
*   **Reason for Rejection**: The author chose to measure first, with one pre-approved fallback (§10).

### Cutting effects by measured frame time

*   **Pros**: Effects are cut only when they are actually too slow.
*   **Cons**: The Simulator and the device would look different. Problems would be harder to reproduce, and a frame is cut only after a slow frame has already happened.
*   **Reason for Rejection**: The fallback in §10 uses a fixed count, which behaves the same everywhere. Changing the game rules by frame time was never an option, because it breaks replays.

### Symbols on the capsules

*   **Pros**: Shapes (three dots, a flame, an arrow, two bars) say what the power-up does.
*   **Cons**: At 16×8 the shapes were hard to tell apart, and the arrow and the flame read alike.
*   **Reason for Rejection**: Built first in M7; the author chose letters (M, F, U, L) after seeing it. Later power-ups that share a first letter (Slow and Safety net, Expand and Extra life) will need another letter or a bigger capsule.

### Steering (push and pull the ball with the crank)

*   **Pros**: It uses the crank, the Playdate's own input.
*   **Cons**: The crank moves the paddle. Steering would take the crank away from the paddle, or share it, which changes the control feel approved in M1. It would also need a new input in the recording format.
*   **Reason for Rejection**: It changes the approved controls and the recording format. The author left it out.

--------------------------------------------------------------------------------

## Non-Functional Requirements

*   **Performance.** 50 fps is a hard target. The Stress test (§10) is the pass bar for every milestone that adds load:
    *   120 s on the device
    *   0 frames over 25 ms
    *   the longest frame recorded against 20 ms

    No new sprites: everything new is drawn by `render_overlay` or painted into the cached brick layer (the one screen-sized image that holds every brick).
*   **No allocation during play** ([CONVENTIONS.md](../../CONVENTIONS.md) rule 2). All new state uses fixed arrays. New images are loaded or made in `*_init`.
*   **Exact replays.** Every new field is in the checksum. Recording format version 3.
*   **Rollback.** Each milestone is one commit, so reverting a milestone removes it whole.

## Future Improvements

*   **The calming power-ups** (Catch with crank aiming, Slow, Safety net, Expand, Extra life), if playtesting shows the game is too hard to stay alive in.
*   **Chain explosions** with a cap.
*   **Per-level power-up subsets** once a second level exists.
*   **Capsule letters** on a bigger capsule, if more kinds make shapes hard to tell apart.

--------------------------------------------------------------------------------

## Detailed Implementation Plan

The work is four milestones, M7 to M10. Each ends with `make` passing, the author's exam on the device, the document updates in §12, and one commit. Item numbers continue from the main design, which ends at 34.

**Rules for this plan:**

*   **Paths.** Paths are relative to the project root.
*   **Constants.** New constants live in `src/config.h` ([CONVENTIONS.md](../../CONVENTIONS.md) rule 7). Names given here are the names to use.
*   **What is exact here.** Anything that changes game state or replays is exact: order, rules and values. Pixel art, blink timing, spacing and function signatures are left to the code and the author's device check.

**Exams.** Every milestone exam uses the same three parts:

*   **Claude checks:** the build, the tests and the Simulator.
*   **Author checks on the device:** questions to answer.
*   **Pass:** what must be true.

"Stress passes" always means: 120 s on the device with 0 dropped frames, where a frame counts as dropped above 25 ms, and the longest frame is written down.

### M7: Groundwork (power-up kinds, capsules you can tell apart)

M7's purpose is to see the four capsules on the device before any effect is built. `F`, `U` and `L` capsules fall and can be caught, but catching them only sends the catch event and does nothing else, until their own milestone.

#### 35. `src/config.h` (Modify)

*   `CAPSULE_W` 16, `CAPSULE_H` 8 (were 12 and 6).
*   Update the `MAX_CAPSULES` comment: a level may hold at most this many capsule bricks of any kind.

#### 36. `src/core/types.h` (Modify)

*   `typedef enum { POWER_NONE, POWER_MULTIBALL, POWER_FIRE, POWER_UNSTOPPABLE, POWER_LASER } PowerKind;`
*   `Brick`: replace `bool drops_capsule` with `uint8_t power` (a `PowerKind`; `POWER_NONE` for a plain brick).
*   `Capsule`: add `uint8_t power` as its last field.

#### 37. `src/core/level.c`, `src/core/level.h` (Modify)

*   `level_load`: every letter except `.` makes a living brick, and the letter sets `Brick.power` (`#` → `POWER_NONE`, `*` → multiball, `F`, `U`, `L`).
*   `level_check` accepts the new letters, and its capsule-brick limit (at most `MAX_CAPSULES`) counts all four kinds.
*   The header comment lists the letters.

#### 38. `src/core/physics.c`, `src/core/physics.h` (Modify)

*   `capsule_spawn` takes the kind and stores it.
*   `break_brick` is split in two:
    *   a silent part (`break_brick_silent`: score, count, and capsule drop when the brick's kind is not `POWER_NONE`)
    *   the part that also pushes `EVENT_BRICK_BROKEN`

    Explosions and shots use the silent part later.
*   `capsule_step` also reports the kind of each capsule caught this frame, in slot order. A caught capsule with `POWER_NONE` is ignored.
*   A new helper finds the brick cell at a point, or reports "no brick" outside the grid, rounding down as `collide_bricks` does. `collide_bricks` uses it. `shots_step` (M10) and the platform's `brick_cell` in `src/platform/fx.c` use it too, so there is only one version.

#### 39. `src/core/game.c` (Modify)

*   `catch_capsules` handles each caught kind in slot order and pushes `EVENT_CAPSULE_CAUGHT` for each:
    *   `POWER_MULTIBALL`: as today.
    *   `POWER_FIRE`, `POWER_UNSTOPPABLE`, `POWER_LASER`: nothing else yet.
*   **Stress runs the normal Play step** (§10). `step_stress` stops being a copy of `step_play`. Stress calls the normal step, then refills bricks and capsules, and skips the lost-life and level-clear checks. Its capsule refill cycles through all four kinds by slot.

#### 40. `src/core/replay_format.c`, `src/core/replay_format.h` (Modify)

*   `REPLAY_VERSION` 3, with its comment updated.
*   The checksum hashes `Brick.power` (replacing `drops_capsule`) and `Capsule.power`.

#### 41. `src/levels/level_01.c` (Modify)

Same shape as today: open shafts in columns 2 and 13, an empty row 0, and 70 bricks. It has 8 capsule bricks, 2 of each kind:

*   one of each in the top brick row (row 1), which rewards getting on top of the bricks
*   one of each in the bottom brick row (row 6), for an early power-up

Multiball drops from 6 to 2 by the author's decision. Update the file's comments ("6 capsule bricks", "on top means multiball").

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

*   Load `images/capsule` as a 4-frame table (`capsule-table-16-8.png`) with `art_load_table`, following the existing `brick_table` pattern. The frames are 0 multiball, 1 fire, 2 Unstoppable, 3 laser.
*   Draw each falling capsule with the frame for its kind. A capsule with `POWER_NONE` is not drawn.
*   If the table is missing, every kind uses the existing placeholder capsule (`make_capsule_bitmap`, drawn in code; it already sizes itself from `CAPSULE_W` and `CAPSULE_H`).
*   `sync_bricks` checks `power != POWER_NONE` where it checked `drops_capsule`.

#### 43. `tools/make_art.py`, `Source/images/` (Modify)

*   `make_capsule` writes `capsule-table-16-8.png` using the existing `table()` and `img_from()` helpers. Each frame is a solid white 16×8 capsule with rounded corners and a black 6 px letter: M, F, U, L.
*   Delete `capsule.png`.

#### 44. `tools/replay.c` (Modify)

*   Print each capsule's kind and show the kinds in the brick map (`*`, `F`, `U`, `L`). The kind of a caught capsule is read from the game state.

#### 45. Tests (Modify)

*   **`tests/test_level.c`:**
    *   the new letters load as living bricks of the right kind
    *   an unknown letter is still rejected
    *   Level 1 has 2 of each kind and 70 bricks
*   **`tests/test_game.c`:**
    *   `drop_capsule_on_paddle` and the two `Capsule` literals in `test_capsules_fall_together` set `power = POWER_MULTIBALL`
    *   existing checks of `drops_capsule` use `power`
    *   a caught `F`, `U` or `L` capsule sends the catch event and changes nothing else
    *   two different kinds caught on the same frame are handled in slot order
    *   a capsule with `POWER_NONE` is ignored
*   **`tests/test_replay.c`:**
    *   **Checksum field test.** Change each power-related field in turn and check that `game_checksum` changes. That is brick power and capsule power now, plus each new field as M8–M10 add it.
    *   The Stress test runs the normal step and asserts that, over 6000 frames, the game stays in Play with 9 balls and `bricks_broken` grows by more than 100.

**M7 exam.**

*   **Claude checks:** `make` passes, and a Simulator run shows all four capsules falling.
*   **Author checks on the device:** play Level 1 and catch capsules.
    *   Can you name each of the four falling capsules at arm's length?
    *   Does multiball still split the balls?
*   **Pass:** the four capsules can be told apart, and Stress passes.

### M8: Fireball

#### 46. `src/config.h` (Modify)

*   `MAX_CHARGES` 3, `FX_EXPLOSION_PARTICLES` 12.
*   Rename `CAPSULE_CAP_POINTS` to `POWER_CAP_POINTS` (100). It is used for a multiball catch at 9 balls and a fire or Unstoppable catch at 3 charges. Rename its use in `tests/test_game.c` too.

#### 47. `src/core/types.h` (Modify)

*   `Ball`: add `bool fire`.
*   New `typedef struct { int fire_charges; } Powers;` (0 to `MAX_CHARGES`), added to `Game` as `powers`. M9 and M10 add their fields to it. Next to it is a comment listing the fields the checksum test covers.
*   `EventType`: add `EVENT_EXPLOSION` at the centre brick. `Event` gains a `uint16_t cells` field, a 9-bit mask of the broken cells (bit `(dr+1)*3 + (dc+1)` for row offset `dr` and column offset `dc`). It is 0 for every other event.

#### 48. `src/core/physics.c`, `src/core/physics.h` (Modify)

*   **Hand-over.** In `ball_step`, after a paddle bounce: clear `ball->fire`, then, if `fire_charges > 0`, set `ball->fire` and decrement.
*   **Split.** `game_spawn_multiball`: the two copies have `fire` cleared.
*   **New `explode`.** Declared in `physics.h` so tests can call it.
    *   It breaks the centre brick and every living brick among the 8 around it that is inside the grid, row by row and left to right, through `break_brick_silent`.
    *   It pushes one `EVENT_EXPLOSION` with the mask of the cells that broke.
    *   No chains: `explode` never calls itself.
*   **`collide_bricks`.** When the ball has `fire`, call `explode` instead of `break_brick` for each brick it hits. The bounce code after it is unchanged.

#### 49. `src/core/game.c` (Modify)

*   `catch_capsules`: `POWER_FIRE` adds a charge if below `MAX_CHARGES`, otherwise `POWER_CAP_POINTS`.
*   New private `powers_reset(game)`: zeroes `powers` and clears every ball's `fire`. It is called in `enter_serve` and when Stress is turned off.
*   Stress tops up: every ball has `fire` set, and `fire_charges` is `MAX_CHARGES`.

#### 50. `src/core/replay_format.c` (Modify)

*   New `mix_powers`, shaped like the existing `mix_settings`, hashes the `Powers` group (`fire_charges` now; M9 and M10 add theirs). The per-ball hash adds `fire`.

#### 51. `src/platform/render.c` (Modify)

*   **Ball looks.** Load `images/ball` as a 4-frame table (`ball-table-7-7.png`): 0 plain, 1 fire, 2 Unstoppable, 3 fire and Unstoppable. `render_overlay` picks the frame from the ball's flags. If the table is missing, all balls use the plain ball.
*   **Paddle marks.** In `render_overlay`, draw the paddle flames (`images/paddle-fire`, `paddle-fire-table-48-12.png`: 3 heights × 3 animation frames) on the paddle top, and the capsule banner (`images/banner`, `banner-table-400-32.png`). Each mark gets its own `addDirtyRect`, so it leaves no trail as the paddle moves. If the table is missing, the marks are small filled squares.

#### 52. `src/platform/fx.c` (Modify)

*   `burst()` takes a particle count. A broken brick uses a random 6–8, as today. An explosion uses `FX_EXPLOSION_PARTICLES`.
*   `EVENT_EXPLOSION`:
    *   flash each cell set in the event's mask
    *   start one burst at the centre
    *   start the shake, unless Reduce Flashing is on, as for a broken brick today
*   `brick_cell` uses the core's brick-at-point helper (item 38).

#### 53. `tools/make_art.py`, `Source/images/` (Modify)

*   `make_ball` writes `ball-table-7-7.png` with `table()`. Frame 0 is the existing `round_ball()`, which stays, because `make_gameover` and `make_win` use it. Frames 1–3 are drawn with `img_from()`.
*   New `make_paddle_fire` and `make_banners` write `paddle-fire-table-48-12.png` and `banner-table-400-32.png`. They are called from `main()`.
*   Delete `ball.png`.

#### 54. `tools/replay.c` (Modify)

*   Name `EVENT_EXPLOSION` "Explosion", with its broken-cell count. Print `powers` and each ball's `fire`.

#### 55. Tests (Modify)

*   **`tests/test_physics.c`:**
    *   `explode` breaks the 3×3 block
    *   bricks at the grid's corners and edges break only inside the grid
    *   no chain
    *   score and `bricks_broken` count every broken brick
    *   capsule bricks in the blast drop their capsules
    *   one `EVENT_EXPLOSION` whose mask matches the broken cells, and no `EVENT_BRICK_BROKEN`
*   **`tests/test_game.c`:**
    *   a charge goes to the next ball that bounces off the paddle
    *   the trip ends at that ball's next paddle bounce
    *   charges stop at 3, and a 4th catch gives `POWER_CAP_POINTS`
    *   split copies are plain while the original keeps `fire`
    *   `enter_serve` clears charges and every ball's `fire`
*   **`tests/test_replay.c`:**
    *   the checksum field test covers `fire_charges` and `Ball.fire`
    *   the Stress test from M7 passes with every ball burning

**M8 exam.**

*   **Claude checks:** `make` passes. In the Simulator, Fireball behaves as in CUJ 1.
*   **Author checks on the device:**
    *   Catch an `F` capsule. Is the paddle on fire, and does the FIREBALL banner show?
    *   Does the next ball look like it is burning, and does it explode bricks until it returns to the paddle?
    *   After a multiball catch, is only one ball burning?
    *   After you lose a life, does the next serve start plain (CUJ 5)?
*   **Pass:** all four questions are yes, and Stress passes with every ball burning. If Stress fails, apply the fallback in §10 and run it again.

### M9: Unstoppable

#### 56. `src/core/types.h`, `src/core/physics.c`, `src/core/game.c`, `src/core/replay_format.c` (Modify)

*   `Ball` gains `bool unstoppable`; `Powers` gains `int unstoppable_charges`.
*   The paddle hand-over and the split handle `unstoppable` exactly like `fire`.
*   `collide_bricks`: when the ball has `unstoppable`, break each overlapped brick (or explode it, if the ball also burns), but skip the push-out and the reflection.
*   `catch_capsules`: `POWER_UNSTOPPABLE` works like `POWER_FIRE`.
*   `powers_reset` clears `unstoppable`.
*   Stress also sets `unstoppable` on every ball, and keeps `unstoppable_charges` full.
*   `mix_powers` and the per-ball hash add both fields. Update the field list next to `Powers`.

#### 57. `src/platform/render.c` (Modify)

*   While Unstoppable charges wait, chevrons (^) rise at both ends of the paddle, one per charge in each column, drawn XOR so they show over the flames.
*   Ball frames 2 and 3 are already in the table from M8.

#### 58. Tests (Modify)

*   **`tests/test_physics.c`:**
    *   an Unstoppable ball passes through a column of bricks without changing direction
    *   it still bounces off the walls and the paddle
    *   a burning Unstoppable ball explodes every brick on its path
*   **`tests/test_game.c`:**
    *   the Unstoppable trip ends at the paddle
    *   split copies don't get `unstoppable`
    *   `enter_serve` clears `unstoppable`
*   **`tests/test_replay.c`:**
    *   the checksum field test covers `unstoppable_charges` and `Ball.unstoppable`
    *   the Stress test passes with every ball burning and Unstoppable

**M9 exam.**

*   **Claude checks:** `make` passes. In the Simulator, Unstoppable behaves as in CUJ 2.
*   **Author checks on the device:**
    *   Catch a `U` capsule. Do you see the chevrons rising at the paddle's ends, and the UNSTOPPABLE banner?
    *   Does the next ball tunnel through the bricks without bouncing, up and back down?
    *   With both Fireball and Unstoppable, do you get a path of explosions?
    *   Does it clear too much? (That is the open question; the fallback is a brick limit.)
*   **Pass:** the marks and looks read clearly, and Stress passes with every ball burning and Unstoppable.

### M10: Laser

#### 59. `src/config.h` (Modify)

*   `LASER_FRAMES` 500, `LASER_WARN_FRAMES` 50, `MAX_SHOTS` 6, `SHOT_SPEED` 6.0f, `SHOT_W` 1, `SHOT_H` 6.
*   As built (later, author's request 2026-11-29): Fireball stacks. `Powers.fire_charges` became `fire_level` (0..`FIRE_MAX_LEVEL` 3): each F raises it (at the top, `POWER_CAP_POINTS`), the paddle's flames grow with it, and the next ball to bounce takes the whole level as `Ball.fire` (now a level, not a flag). `explode` takes a reach (the level): 3x3, 5x5 or 7x7. `EVENT_EXPLOSION`'s data is a 7x7 cell map (`EXPLOSION_BIT`, `Event.data` is 64-bit); a bigger explosion throws more particles. Stress: every ball at level 3. Unstoppable is unchanged (charges, one per ball).
*   As built (later, author's request 2026-11-29): Laser stacks. An L caught during Laser adds a pair of cannons (`laser_pairs`, up to `LASER_MAX_PAIRS` 3: 2, 4, then 6 cannons) and restarts the time; at 3 pairs a catch only restarts it. One press fires a shot from every cannon (`laser_cannons` gives their spots); at most `LASER_VOLLEYS` (3) volleys are in flight, so `MAX_SHOTS` is 18. When Laser ends, `laser_pairs` goes to 0. Stress keeps 3 pairs.
*   As built: also `LASER_INSET` 3.0f (shots start 3 px in from each paddle end, under the cannon barrels) and `CANNON_H` 4 (shots start just above the cannons). The pair is fired by `shots_fire` in `physics.c`.

#### 60. `src/core/types.h`, `src/core/physics.c`, `src/core/physics.h`, `src/core/game.c`, `src/core/replay_format.c` (Modify)

*   `typedef struct { bool active; float x, y; } Shot;`
*   `Powers` gains `int laser_frames` and `Shot shots[MAX_SHOTS]`.
*   `catch_capsules`: `POWER_LASER` sets `laser_frames` to `LASER_FRAMES`.
*   **Order in `step_play`:**
    1.  The paddle moves.
    2.  If `a_pressed`, `laser_frames > 0`, and at least 2 shot slots are free: fill the first two free slots with shots at the two ends of the paddle, just above it.
    3.  `laser_frames` counts down by one if above zero.
    4.  The balls move (`step_balls`).
    5.  `shots_step` runs.
    6.  `catch_capsules` runs.
    7.  The speed update and the level-clear and life-lost checks run, as today.
*   **New `shots_step`** in `src/core/physics.c`, declared in `physics.h`. Each active shot:
    *   moves up `SHOT_SPEED`
    *   is removed if its top is above `WALL_TOP`
    *   otherwise checks the brick at its top end, using the brick-at-point helper from item 38. A living brick breaks through `break_brick` (it pushes `EVENT_BRICK_BROKEN`, so it flashes and bursts like any broken brick), and the shot is removed. Outside the grid it hits nothing.
*   `powers_reset` zeroes `laser_frames` and all shots.
*   Stress tops up `laser_frames` and presses A every frame. Because it runs the normal step, it fires whenever 2 slots are free.
*   `mix_powers` adds `laser_frames` and, for each active shot, its x and y. Update the field list next to `Powers`.

#### 61. `src/platform/render.c` (Modify)

*   While `laser_frames > 0`, draw a small cannon at each end of the paddle in `render_overlay`, each with its own `addDirtyRect`. They blink during the last `LASER_WARN_FRAMES`.
*   Draw each active shot as a `SHOT_W` × `SHOT_H` white line in `render_overlay`, with its own `addDirtyRect`.

#### 62. Tests (Modify)

*   **`tests/test_game.c`:**
    *   an A press with Laser active fires two shots
    *   with fewer than 2 free slots, a press does nothing
    *   `laser_frames` counts only in Play and ends on the exact frame
    *   a catch during Laser sets it back to `LASER_FRAMES`
    *   A in Serve launches and never fires
    *   `enter_serve` clears shots and Laser
*   **`tests/test_physics.c`:**
    *   a shot breaks the first brick in its column and is gone
    *   a shot at the top wall is gone
    *   a shot outside the grid hits nothing
    *   shots pass through balls and capsules
*   **`tests/test_replay.c`:**
    *   the checksum field test covers `laser_frames` and the shots
    *   the Stress test passes with Laser firing

**M10 exam.**

*   **Claude checks:** `make` passes. In the Simulator, Laser behaves as in CUJ 3.
*   **Author checks on the device:**
    *   Catch an `L` capsule. Do the cannons appear?
    *   Does A fire two shots that each break one brick?
    *   Do the cannons blink in the last second and then disappear, 10 seconds after the catch?
    *   After you lose a life, is everything cleared (CUJ 5)?
*   **Pass:** all four questions are yes, and Stress passes with every ball burning and Unstoppable, and Laser firing.

### Documents (with each milestone)

#### 63. This design (Done)

`docs/designs/powerups.md` exists and is approved.

#### 64. `docs/designs/tegel.md`, `docs/planning/concepts_brief.md` (Modify, M7)

The tegel.md and D4 updates listed in §12.

#### 65. `CLAUDE.md`, `README.md` (Modify, every milestone)

The milestone status, the Stress result, and "How to play" for the capsules added so far (§12).

### Verification Plan

*   **Build:** `make` (it runs `make test` first) and `make DEBUG=1`, with no warnings (`-Werror`).
*   **Unit tests:** `make test`, with address and undefined-behaviour checks. The tests are listed per milestone. The checksum field test must cover every listed field.
*   **Replay:** after each milestone, a new device recording replays on the Mac with every checksum matching:
    *   `make fetch-rec NAME=m7-device` copies the recording from the device.
    *   `make replay REC=recordings/m7-device.dat` replays it.

    Use the milestone's name for each.
*   **Simulator:** each milestone is checked in the Simulator before a device build ([CONVENTIONS.md](../../CONVENTIONS.md) rule 10).
*   **Device:** the author's exam for each milestone, including Stress.
