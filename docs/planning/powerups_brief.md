# Tegel power-ups

* **Author:** u840903
* **Date:** 2026-11-29
* **Status:** Brainstorm. Reviewed by six independent reviewers (design, codebase details, zoom-out, comprehension, implementation readiness, structure). Key decisions below are still open.

## Overview

Make Tegel more intense by adding power-ups next to the existing multiball. The first set is **Fireball, Thru, Laser, Catch, Expand paddle, Safety net, Slow ball and Extra life**. Until more levels exist, all of them appear on Level 1.

Rules set by the author so far:

* **Fixed per level.** Every capsule brick has a power-up set in the level data, the same for every player.
* **Hidden until it falls.** An unbroken capsule brick shows only that it holds something (it stays solid white). The falling capsules must look different from each other.
* **The paddle collects.** Ball effects (Fireball, Thru) go to the next ball that touches the paddle.
* **Lifetimes.** Some power-ups are one-shot and some are timed. Timers are not shown on screen.
* **Thru is limited** by time or by a number of bricks or bounces.
* **Catch** pauses the game. The crank aims, and A launches.
* **Laser** fires with A.
* **Left out:** power-downs, Warp, audio and visible timers.
* **Success** is judged by playing: if it is fun, it is fun.

## Analysis

### 1. Frame time is the hard limit

The busiest frame today is 20.8 ms against a 20 ms budget. These power-ups add much more work:

* **Fireball.** One explosion breaks up to 9 bricks. At 6–8 particles each, that is more than the whole 64-particle pool.
* **Fireball with Thru on 9 balls.** This can break dozens of bricks in one frame, more than the 96-event list holds.
* **Drawing.** Laser shots, the net and the aim line all add drawing.

The game rules must never react to frame time. Dropping balls or skipping shots when frames run slow would break exact replays. So the only safe limits on gameplay are fixed numbers in `config.h`.

The reviewers agree on this order:

* **Visual effects give way first.** This happens only in the drawing layer:
  1. fewer particles per burst when many bricks break at once
  2. then one burst per explosion
  3. then shake that doesn't restart while it is running
  4. then a shorter trail
* **What never gives way:** 50 fps and the ball count.

The design must also say whether the pass bar is 20 ms or 25 ms; today it says both. Stress must grow with each slice of power-ups, or "0 dropped" proves nothing.

Lost events must never lose game state. The drawing code should read what happened (for example, which power-up was caught) from the game state, and use events only for effects.

### 2. The code assumes one power-up

Some of the needed changes are small. Others touch many places.

* **Bricks and capsules have no "kind".** A kind field on bricks, capsules and events fixes this, and the catch becomes one switch.
* **The paddle width is a constant.** Expand needs it to become part of the game state. It is used in about eight places, including the art and the tests.
* **The speed is reset every frame** from the number of bricks broken. Slow must be a factor inside that calculation. Writing the speed directly would be undone on the next frame.
* **The ball always bounces off bricks.** Thru needs a path that breaks the brick without bouncing.
* **Split balls copy everything.** When a ball splits, the copies are full copies, so a Fireball ball's copies would also be Fireballs, each with a full Thru allowance. That may be wanted, but it should be a decision.
* **Faster speed-up.** Every power-up that breaks more bricks also makes the ball reach top speed sooner.

### 3. Catch is the most expensive item and the least intense

* **It needs its own game state ("Aim").** Today drawing, effects, pausing and trails each handle only the existing states, so all four need changes.
* **Launching changes.** The ball can only launch straight up today, and the catch happens in the middle of a movement step.
* **The aim angle can't be calculated freely.** There are no trigonometry functions in the game rules, so the angle snaps to a fixed table, for example 13 steps of 10°.
* **The aim line can be costly to draw.** A short or dotted line is safer.
* **It works against the goal.** It stops the game, which runs against "intense". The counter-argument is that a pause can build tension and gives the player control.

### 4. Buttons and Steering

* **A is free during play today,** so Laser on a tap needs no change to the recording format. Hold-to-fire would need one.
* **A conflicts between Laser and Catch.** When both apply, one press must not do both.
* **Ergonomics.** A sits under the right thumb while the right hand turns the crank, so firing and steering at once is awkward. B is unused.
* **Steering** would need the crank for a second job and changes the control feel approved in M1. Every reviewer who addressed it recommends leaving it out.

### 5. Readability on a 1-bit screen

* **The capsule is too small for a letter.** At 12×6 pixels it can't hold an 8×8 letter. The options are:
  * a bigger capsule, about 16×10
  * tiny custom symbols
  * one pattern per kind (enough for 2–3 kinds, not for 8)
* **Letters clash.** Slow and Safety net both start with S, and Expand and Extra life both start with E.
* **Hidden state reads as bugs.** "Next ball that touches the paddle" means catching Fireball does nothing visible at first, so the paddle needs an "armed" look. Effect balls need their own look, and the net must be visible.
* **Timed effects ending without warning feel unfair.** For example, Expand ending can pull the paddle out from under a ball. Two fixes:
  * a short blink before the end (a cue, not a timer)
  * limits the player can see, such as "until the ball next touches the paddle"
* **Clutter.** Up to 9 balls, 16 capsules, shots, particles and a net, all white on black. The counter-argument is that clutter is the intensity being asked for. Giving each object its own shape helps.

### 6. Replays and debugging

* **The checksum lists each field by hand.** A new field left out would let replays drift silently. Replays are the main debugging tool, so this matters. Fixes:
  * keep all power-up state in one structure inside the game state, checked by one function
  * add a test proving each field changes the checksum
* **The recording format goes up to version 3.** A new reference recording is needed afterwards.
* **Testing every kind on Level 1** needs at least 8 capsule bricks, or a debug option that gives power-ups. That option would go through the existing Debug menu and stay replayable.

### 7. Structure of the code and the documents

* **The original design ruled this out.** It said "no general power-up system until a second power-up exists" (decision D4). That condition is now met.
* **The smallest workable structure** is:
  * one list of power-up kinds
  * one switch that applies a power-up
  * one counter update per frame, in Play only
  * one clean-up for lost life, level clear and new game
* **No hooks or plug-in frameworks.** They hide how the game works from future sessions.
* **Every effect needs two rules:** what a lost life or level clear removes, and what catching it again does (refresh, extend, stack, or points).
* **Extra life needs a cap.** The score bar shows at most 10 life squares.
* **The design document needs tidying first.** Its "As built" notes already contradict its main text (3 balls vs 9, one capsule vs 16). Adding power-ups on top would create a third layer. The facts should be folded into the main text first.

### 8. Scope and order

* **Eight power-ups at once is too many** to judge by playing, and their frame costs would all land on 0.8 ms of headroom. Every reviewer recommends slices of 2–3.
* **About half the list works against "intense":**
  * Intense: Fireball, Thru, Laser.
  * Neutral: Expand.
  * Calming: Slow, Net, Extra life, and above all Catch.
  * Counter-argument: relief keeps the player alive long enough to see the chaos.
* **Version 1 isn't closed yet** (the M6 art milestone). Finishing it first is recommended.
* **Two slicing proposals:**
  * **Playtest first:** Fireball and Thru, then Laser, then the calming items only if play shows a need.
  * **Rebuild first:** move multiball onto the new system with no change in feel, then the paddle items, then the ball effects, then Catch alone.
  * **Middle path:** build the groundwork together with the first two attacking power-ups. That gives something to play straight away, while the existing multiball replay proves nothing broke.

## Goals vs. Non-Goals

* **In-Scope Goals:**
  * One power-up kind per capsule brick, set by a letter in the level data. Multiball stays `*`. Same for every player and exact in replays.
  * Each falling capsule kind can be named on the device at arm's length (the author judges this).
  * The player can always tell what is active: an armed paddle, a distinct ball look, a visible net, a wider paddle, and possibly an end blink. No numeric timers.
  * All power-up state lives in the game rules, is counted in whole frames, and is part of the checksum. Recording format version 3, with a test that each field changes the checksum.
  * Tests per kind: apply, expire on the exact frame, catch again, clean-up on lost life.
  * Every kind can be tested on Level 1.
  * Stress extended to the worst case of each slice. It runs 120 s on the device with 0 dropped frames.
  * A written order for what gives way under frame pressure, in the drawing layer only.
  * Delivery in slices of 2–3 kinds, each ending with the author playing on the device.
* **Out-of-Scope Non-Goals:**
  * Power-downs, Warp, audio, visible timers.
  * Steering.
  * Random drops, or a random choice within one brick.
  * A plug-in or hook framework for power-ups.
  * Chain explosions, where Fireball's neighbours also explode, unless explicitly chosen.
  * Any change to the game rules based on frame time.
  * Per-level power-up subsets before a second level exists.
  * New levels or a level editor.

## Slice 1: Fireball, Thru, Laser

Decided by the author after the review (2026-11-29):

* **The first slice is three power-ups: Fireball, Thru and Laser.**
* **Catch, Slow, Safety net, Expand and Extra life wait.** They are added only if playing shows the game needs relief.
* **Ball effects are visible on the paddle.** Catching Fireball sets the paddle on fire. The fire moves to the next ball that hits the paddle. Thru works the same way, with its own look.

Proposed rules for the open details. These are Claude's proposals; the author can overrule any of them.

| | Fireball | Thru | Laser |
|---|---|---|---|
| **Level letter** | `F` | `T` | `L` |
| **What it does** | A brick hit by the ball explodes, together with the 8 bricks around it. Explosions don't chain. | The ball breaks bricks without bouncing off them. | Tapping A fires two thin shots, one from each end of the paddle. A shot breaks the first brick it hits. |
| **Where it goes** | Paddle on fire. The next ball to touch the paddle catches fire. | Paddle shows the Thru look. The next ball to touch the paddle gets it. | The paddle itself. |
| **How long** | One trip: the ball burns until it touches the paddle again. | One trip, as for Fireball. | 10 seconds (500 frames). The paddle blinks during the last second as a warning; there is no timer. At most 3 pairs of shots on screen. |
| **Catching it again** | One more charge. Each charge sets one more ball on fire, up to 3 charges. | Same as Fireball. | Restarts the 10 seconds. |

Shared rules:

* **Balls can combine effects.** One ball can be both Fireball and Thru. That is the classic "tunnel of explosions".
* **Splitting copies effects.** When a burning ball splits, all three balls burn.
* **A lost life clears everything:** charges, burning balls and Laser.
* **A level clear** also clears everything.
* **Capsule bricks caught in an explosion** drop their capsules.
* **Speed.** Bricks broken by power-ups count toward the ball's speed-up, so the ball gets faster sooner.
* **Capsule look.** The capsule grows from 12×6 to 16×8 pixels, with one simple symbol per kind. The symbols are 3 dots (multiball), a flame (Fireball), an arrow (Thru) and two bars (Laser). Four kinds can be told apart by shape, so letters aren't needed. The author judges this on the device.
* **Level 1** gets 8 capsule bricks, 2 of each kind, all still solid white.
* **Under load, visual effects give way first:**
  1. fewer particles per explosion
  2. then shake that doesn't restart while it is running
  3. then a shorter trail

  50 fps, the ball count and the game rules never give way. A frame over 25 ms counts as dropped; 20 ms is the target.
* **Stress** grows to 9 balls that are both Fireball and Thru, with Laser firing constantly.
* **Order of work:**
  1. groundwork: power-up kinds, level letters, the bigger capsule with symbols, replay format version 3
  2. Fireball
  3. Thru
  4. Laser

  The author plays each one on the device before the next starts.

## Key Decisions & Staging for Next Steps

Already decided by the author:

* intensity is the goal
* all power-ups on Level 1 for now
* a fixed layout per level, hidden until the capsule falls
* the paddle collects, and ball effects go to the next ball that touches the paddle
* no power-downs, no Warp, no visible timers
* Catch pauses the game, the crank aims and A launches
* Laser fires with A
* Thru is limited

Still open:

1. **Timing.** Finish version 1 (M6) before starting power-ups?
2. **Order.** All eight in one go, or slices starting with Fireball and Thru? Is Catch in at all?
3. **Ball effects.**
   * Next ball only (needs an "armed" look), or all balls at once?
   * Do split balls inherit effects?
   * Does a waiting effect survive a lost life?
   * Can one ball be both Fireball and Thru?
4. **One kind per capsule brick** (recommended), or a set?
5. **Capsule look.** A bigger capsule with a letter, tiny symbols, or patterns? Resolve the S/S and E/E clashes. Judge on the device.
6. **Limits.**
   * Thru: by time, by bricks, or until the ball next touches the paddle?
   * Laser: by time or by shots, and how many shots on screen?
   * Expand and Slow: by time or by paddle hits?
   * Is an end blink allowed?
7. **Catching an active power-up again.** Refresh, extend, stack, or points? And the caps for lives and Expand width.
8. **Fireball.**
   * 4 or 8 neighbours?
   * Do capsule bricks broken by an explosion drop their capsules?
   * Do power-up breaks speed up the ball?
9. **Laser input.**
   * Tap A, hold A, or B?
   * Which wins when Laser and Catch both want A?
10. **Catch.**
    * What freezes while aiming?
    * Aim range and steps.
    * Does the serve also use aiming?
    * Which ball sticks when several touch the paddle at once?
11. **Slow.**
    * A factor on the normal speed (recommended)?
    * Does it apply under Fast start?
    * Does the speed ramp back up or jump when it ends?
12. **Safety net.** Does it save one ball or every ball that falls on that frame? Does it survive a lost life or level clear?
13. **Clean-up.** What a lost life and a level clear remove, for every effect.
14. **Frame budget.**
    * Effects give way first, while 50 fps and the ball count never do?
    * Is the pass bar 20 ms or 25 ms?
15. **Steering.** Confirm it is out.
