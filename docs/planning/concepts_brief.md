# Tegel: a crank-controlled brick-breaker for Playdate

* **Author:** Jan Griffioen-Jarfalk
* **Date:** 2026-11-28
* **Status:** Brainstorm, after one Goldfish review round (6 lenses) and one round of author decisions (relative crank, audio deferred, multiball rule)

## Overview

Tegel is an original brick-breaker for the Panic Playdate. It uses the genre's mechanics: a paddle, a ball and bricks. It does not use Atari Breakout's name, art or level layouts. The player moves the paddle with the crank. The game is a personal project, built for fun by one person with little game-development experience and real Playdate hardware, with no deadline. An AI coding assistant will write most of the code.

The goal is not new mechanics. It is a version that feels better than the brick-breakers already on Playdate, by the author's own judgement:

- steady frame rate on the device
- responsive paddle control
- hand-drawn art on every element instead of plain shapes
- visual and sound effects on every brick hit
- music that speeds up as the game gets more intense

Version 1 contains one level, one power-up (the ball splits into three), lives, score, and a high score that is saved between sessions. The code is laid out so levels and power-ups can be added later.

**Update after the first review:** the paddle uses relative crank control. All audio, both music and sound effects, is deferred until after version 1's visuals are done. The game still reports events (brick hit, ball lost, and so on), so sound can be added later without touching game logic.

## Analysis

### What the review agreed on

No reviewer argued against building this. The genre is well understood, and the version 1 content is small. The scope risk is elsewhere: two of the quality goals, "flair on everything" and "music that follows the pace", have no clear end point. Goals like these are the usual way a hobby project stalls before it is finished. For someone who has one half-finished game, **finishing a playable game matters more than any single quality goal**. Every quality goal that delays a complete, playable loop works against that.

### 1. Crank mapping (decided: relative)

> **Decision (D2):** the paddle moves by `getCrankChange()` × sensitivity, clamped at the walls. This removes the 360°→0° jump. The cost: crank angle no longer equals paddle position, so the paddle's position does not match where the crank handle is. Still open for M1:
> - the sensitivity value (pixels per degree)
> - whether fast cranking should move the paddle more than slow cranking, using the SDK's accelerated change value
> - docked-crank behaviour
> - paddle along the bottom or along the side
>
> D-pad control stays as a fallback for the Simulator and for a docked crank. The review notes below are kept for the record.

`playdate.getCrankPosition()` returns an angle from 0 up to just under 360, with 0 pointing straight up. If the full circle maps to the screen width, the paddle jumps from one wall to the other each time the crank passes 359°→0°. There are three ways to deal with that:

- **Arc and clamp:** only an arc (for example 180°) moves the paddle, and outside it the paddle stays at the last edge it reached. A naive "snap to the nearest end" rule makes the paddle jump across the screen halfway through the dead zone.
- **Relative:** `getCrankChange()` × sensitivity moves the paddle. There is no wrap problem, but crank angle no longer equals paddle position, which drops part of the original idea.
- **Circular arena:** the paddle orbits a ring, so crank angle is paddle angle with no wrap. The bounce math is harder. Worth knowing about, but not recommended for a first project.

The Simulator cannot reproduce how the crank feels. The review recommends writing the mapping as one small function. In the first prototype, offer arc-clamp, relative and D-pad side by side, switchable from the system menu, and choose by playing on the device. The prototype also has to settle:

- what happens when the crank is docked (pause with the "use the crank" prompt, or fall back to the D-pad)
- whether the paddle runs horizontally along the bottom or vertically along the side

**Strongest counter-argument:** the crank may be worse than the D-pad for a paddle game. It has no physical stops, and a long session can tire the hand. Decide now: if the crank test disappoints, does the game switch to the D-pad, or does the project end?

### 2. Frame rate and timing (must decide before writing code)

The Playdate runs Lua games at 30 fps unless the game calls `playdate.display.setRefreshRate(50)`. 50 is the hardware cap. The review recommends:

- **One fixed simulation step per frame.** If the device falls behind, the game slows down instead of skipping. Mixing frame-based and time-based movement is a common bug in AI-written code, so this needs to be written down.
- **A number for "steady".** The proposal: in a stress scene, zero frames over 20 ms. The stress scene is a full brick grid, three balls at top speed, the maximum number of particles, sound effects and music. It runs on the device for 120 seconds, with a small frame-time logger printing min, average and max frame time over USB. The built-in FPS counter is an average and hides single-frame stutters.
- **Decide whether a locked 30 fps is an acceptable fallback.** A steady 30 feels better than a rate that wavers between 40 and 50.

The main performance risk in Lua at this scale is garbage collection, not raw speed. Creating new tables every frame (vectors, strings, particle objects) causes short pauses whenever the garbage collector runs. Rules for the AI:

- no new tables during gameplay
- reuse balls, particles and power-up capsules from fixed pools
- rebuild the score text only when the score changes

Plan to move code to C only if the stress scene fails on the device and the profiler shows one function taking more than about 30% of the frame.

### 3. Ball physics and collision

The known failure cases:

- A fast ball passes through a thin brick without hitting it.
- A ball reverses twice when it hits the corner between two bricks.
- A fast-moving paddle swallows the ball.
- Bounces settle into near-horizontal angles and the ball crawls side to side.

The review recommends:

- Write the circle-versus-box collision yourself against a grid lookup. Don't use the SDK's sprite collision system.
- Move the ball in small sub-steps, each no longer than half the smallest brick dimension.
- Reverse direction at most once per axis per sub-step.
- Enforce a minimum vertical speed.
- Set the bounce angle from where the ball hits the paddle (up to about ±60° at the edges). A plain mirror bounce feels lifeless.
- Keep every tuning number (speeds, sizes, crank sensitivity) in one `config.lua`.

### 4. Drawing approach

On the device, only screen rows that changed are sent to the display. Full-screen effects defeat this: whole-screen shake, flashes, clearing and redrawing everything, rotating or scaling images every frame. The Simulator hides that cost. The reviewers split on the approach:

- **Sprites:** use the SDK sprite system, which redraws only changed areas.
- **Manual drawing:** keep the brick field as one cached image, update it only when a brick breaks, and draw the moving objects on top.

They agreed on three things:

- Pick one approach and tell the AI.
- Prepare rotations and animation frames in advance as image tables.
- Keep screen shake and flashes short.

Dithered (grey-pattern) art on fast-moving objects shimmers on the Playdate's reflective screen, so judge art on the device, not the Simulator.

### 5. Music that follows the pace (deferred, D7)

> **Update (2026-11-29):** D7 is partly replaced: the announcer voice (MULTIBALL, FIREBALL) is in, through an event listener as planned here. See [speech.md](../designs/speech.md). Music and sound effects stay deferred.

> **Decision (D7):** no audio in version 1, neither music nor sound effects. The trade-off: sound is a large part of how a hit *feels*, so M4 has to carry the feel with visuals alone. Brick hits and other events still go through the event function, so adding sound later means adding a listener, not editing physics. The notes below are kept for when audio returns.

This goal has two unsolved problems:

- **"Pace" isn't defined.** It could mean bricks destroyed, ball speed, number of balls, or combo length. If ball speed never rises within a level, there is little pace to follow.
- **Downloaded soundpacks almost always contain recorded audio, not MIDI.** Playing a recording faster also raises its pitch. A true tempo change without a pitch change needs `playdate.sound.sequence`, which plays MIDI files. That means arranging MIDI and assigning an instrument to each track in code, because there is no built-in General MIDI instrument set. In practice, you would become a MIDI arranger as well as a game maker. Soundpack samples can be turned into instruments, and tempo is set in steps per second, not BPM.

Cheaper options, from cheapest up:

1. No music in version 1. Brick-hit sounds rise in pitch through a combo, which gives a sense of building intensity.
2. **Layered stems:** several recorded tracks at one tempo, faded in as the game gets more intense. Works with ordinary audio files.
3. Two or three loops at different tempos, switched at the end of a bar.
4. True tempo change with MIDI.

**Counter-argument:** players watching the ball may not notice tempo changes at all. Options 1 and 2 give most of the effect for a fraction of the work. The review places music last, as an optional milestone. If option 4 is chosen, test it on the device first with a real MIDI file, and measure its CPU cost.

The Playdate does not play OGG files. Sound effects should be WAV or AIFF. Limit how often one sound can retrigger (for example once per frame), because audio shares the frame budget. Check the soundpack's licence:

- Is changing the sounds allowed?
- Can they be used as instruments?
- Can they be included in a game file?

CC0 is the simplest licence.

### 6. Multiball does not fit the planned power-up hooks

The plan gave power-ups three hooks: on pickup, every frame, and on expire. Multiball has no timer. It ends when balls are lost. So the only power-up in version 1 doesn't use the structure built for it.

**The choice that's expensive to change later:** the ball has to be a list of balls from the very first prototype, in movement, collision, drawing, life loss and serving. Build multiball directly as "spawn two more balls". Add a general power-up interface when the second power-up exists and shows what it needs.

> **Decision (D8):** multiball has no timer. It lasts as long as balls remain in play. A life is lost only when the last ball is gone; then the game returns to Serve with one ball. Balls lost while others are still in play cost nothing.

Rules still to write down:

- at most 3 balls
- what picking up the power-up does when 3 balls are already in play
- new balls leave at about ±20°
- balls don't collide with each other
- a life is lost only when the last ball is gone
- falling capsules disappear when a life is lost or a level is cleared
- capsules drop from bricks marked in the level file (predictable and testable) or at random (about 10%)

### 7. Game states and rules that are still undefined

The review proposes a fixed set of screens and states, each in its own small module with enter, update, draw and exit functions:

Title → Serve (ball on paddle, A launches) → Play → Life lost → Serve, or Game over → New high score → Title; and Play → Level clear.

Pausing uses the Playdate system menu, which stops the game loop and calls `gameWillPause`. Still undefined:

- What happens after the only level is cleared? The review suggests replaying it slightly faster (about 8% per round) and keeping score and lives. That makes the high score meaningful and gives "pace" something to follow.
- Number of lives (suggested: 3), points per brick, combos or none.
- Ball start speed and top speed, and whether speed rises during a level.
- Brick types in version 1: single-hit only, or also multi-hit or unbreakable.
- What the B button does.

### 8. Polish needs a finish line

"Flair on all elements" has no end, so the review proposes a checklist. An element is done when it has its own art and one effect.

- **Brick hit** (first, because it gives the most feel per hour):
  - a 1–2 frame flash
  - up to 8 particles living at most 0.3 s
  - a 2–3 pixel shake for at most 4 frames
  - (deferred with audio) a hit sound whose pitch rises through a combo
- **Paddle:** squashes when the ball hits it.
- **Ball:** a short trail.
- **Each of these:** power-up capsule, score display, title screen, game over, life lost, power-up pickup and level clear, with one visual and one sound each.

Do this after the game is playable from start to finish. Your own art is a separate milestone, so drawing never blocks gameplay. Use placeholder shapes until then.

To keep effects code out of the physics code, the game should report events (brick hit, paddle hit, ball lost, power-up collected, level cleared) through one small function. The effects and audio code listens for those events. Then tuning effects never means editing collision code.

### 9. Working with an AI on a codebase you need to understand

AI assistants often invent Playdate functions that don't exist, or carry over habits from other Lua game frameworks such as LÖVE. Before any generated code:

- Put the project in git (`git init`, ignore `*.pdx` build output), and commit after every build that works on the device.
- Pin the Playdate SDK version and add Lua type definitions for the SDK, so the editor flags invented functions.
- Write a short `CONVENTIONS.md` that every AI session reads. It should state:
  - the drawing approach and the fixed step
  - that balls are a list
  - no new tables during gameplay
  - the state module shape and the file layout
  - no globals
  - never use the name "Breakout" in files or text
- Choose the game title and bundle ID now. The saved high score is stored under the bundle ID, so changing it later loses the score.
- Start with a single `main.lua` and split it into files once it passes about 300–400 lines. Ask the AI to explain each change. If you can't read the code, you can't debug it, and that is a likely point to give up.

Small pure-logic parts can be tested with a short plain-Lua script on your computer: crank mapping, bounce angle, scoring, level parsing, save-file handling. Everything else is tested by a checklist on the device.

### 10. Saving the high score

Use `playdate.datastore` to store `{ version = 1, highScore = n }`. If the save is missing, damaged or from an unknown version, treat the score as 0 and never crash. Write at game over and when the device sleeps or the game closes, never every frame. Simulator and device saves are separate.

## Goals vs. Non-Goals

* **In-Scope Goals:**
  * Original crank-controlled brick-breaker in C on the Playdate C API, running on real hardware.
  * Steady frame rate, measured by the stress scene and frame-time logger on the device.
  * One level, defined in a hand-editable data file (for example an ASCII grid with a legend of brick types).
  * One power-up: multiball (ball splits into 3).
  * Lives, score, saved high score.
  * Code structure that allows more levels and power-ups: balls as a list, levels as data, game states as modules, events for effects and audio.
  * Visual hit effects per the polish checklist; the author's own pixel art.
* **Out-of-Scope Non-Goals:**
  * All audio (sound effects and music) in version 1. The event function keeps a place ready for it.
  * Absolute crank mapping (angle equals position).
  * Release on Catalog or itch.io, or tuning for other players.
  * More than one level, or more than one power-up, in version 1.
  * Lua code (superseded: the game is C only, see D1).
  * Level editor, online scores, top-10 score lists.
  * Atari Breakout's name, art or level layouts.
  * A general power-up framework before the second power-up exists.

## Key Decisions & Staging for Next Steps

**Decided:**

| # | Decision | Reason |
|---|---|---|
| D1 | C, not Lua (changed during /egm-draft, 2026-11-28) | Author's choice: full control of memory and timing, no garbage collector, step-through debugging in the Simulator. Accepted costs: cross-compiler toolchain, no CoreLibs, more code, memory bugs can freeze the device. Lua-specific advice in sections 2 and 9 is replaced by: fixed-size arrays, no allocation during gameplay, warnings as errors, debug builds with address checking. |
| D2 | Crank is the primary control, with relative mapping (`getCrankChange()` × sensitivity) | No 360°→0° jump. Gives up angle equals position. D-pad is the fallback. |
| D3 | Balls are a list from the first prototype | Multiball needs it, and it is the costliest choice to change later. |
| D4 | Multiball built directly, no hook system yet | One power-up cannot show what a general interface needs. **Replaced** by [docs/designs/powerups.md](../designs/powerups.md). |
| D5 | (replaced by D7) | |
| D6 | The author draws the art | The AI cannot produce good pixel art. |
| D7 | No audio in version 1; game events still reported through one function | Cuts the riskiest, least defined goal. Sound can be added later without changing the physics code. |
| D8 | Multiball lasts until balls are lost; a life is lost only when the last ball is gone | No timer, so no "on expire" hook is needed. |
| D10 | M1 passed: crank control kept, default sensitivity High, crank boost always on (2026-11-28) | Author tested on the device. |
| D9 | If the crank fails the M1 fun test, switch to D-pad control (decided 2026-11-28) | Keeps the project going; the crank is the point, but not worth abandoning the game over. |

**Open, with the milestone each must be decided by:**

| # | Question | Decide by |
|---|---|---|
| Q1 | ~~Game title and bundle ID~~ Resolved: title **Tegel**, bundle ID **`com.u840903.tegel`** (reverse of the owned domain u840903.com) (fixed from M0, never change) | M0 |
| Q2 | Crank sensitivity, whether fast cranking moves the paddle more than slow cranking, and docked-crank behaviour | End of M1 |
| Q3 | Paddle along the bottom or along the side | M1 |
| Q4 | 50 fps hard target, or locked 30 acceptable | M1 |
| Q5 | Sprites or manual drawing | M1 |
| Q6 | What clearing the only level does (replay faster, or "you win") | M2 |
| Q7 | Lives, points, ball speeds, brick types in version 1 | M2 |
| Q8 | Multiball drop rule and behaviour at the 3-ball cap | M5 |
| Q9 | Meaning of "pace", and music option 1–4 | When audio returns (after v1) |
| Q10 | Soundpack licence terms | When audio returns (after v1) |

**Proposed milestones.** Each ends with a build run on the device, the frame-rate check, and a git commit.

* **M0 Toolchain:** SDK and ARM cross-compiler installed, CMake or Make build working for both Simulator and device, "hello world" on the device at 50 fps with FPS counter, git, `pdxinfo`, bundle ID fixed, one build-and-run command.
* **M1 Toy:** paddle, ball and walls only, with relative crank control and a sensitivity setting in the system menu. *Go/no-go:* is moving the paddle fun with nothing else on screen?
* **M2 Minimum complete game:** bricks, lives, score, game over, restart, level clear. No ball passes through a brick in 5 minutes at top speed. *This is the main motivation checkpoint.*
* **M3 High score:** survives a reboot; missing or damaged save gives 0.
* **M4 Brick-hit feel:** the visual polish checklist with placeholder art (no sound).
* **M5 Multiball:** stress scene passes on the device.
* **M6 Your own pixel art.**
* **After version 1 (optional):** sound effects, then music. Simplest option first.

**Suggested definition of "version 1 done":** M0–M6 complete, and ten rounds played on the device without a dropped frame in the logger.
