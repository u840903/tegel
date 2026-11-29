# Tegel: a crank-controlled brick-breaker for Playdate (version 1)

*   **Author:** Jan Griffioen-Jarfalk
*   **Status:** Reviewed (EGM Stages 5–9, 2026-11-28). Findings applied in one pass afterwards. See [implementation_readiness_report.md](../planning/implementation_readiness_report.md) and [intermediate_zoom_out_report.md](../planning/intermediate_zoom_out_report.md) for what was applied and what was rejected.
*   **Date:** 2026-11-28
*   **Source:** [concepts_brief.md](../planning/concepts_brief.md)

--------------------------------------------------------------------------------

## Overview

Tegel is an original brick-breaker for the Panic Playdate. The player bounces a ball off a paddle to break a field of bricks. The paddle moves when the player turns the crank. It is a personal project: one author, playing on their own Playdate, with no release planned and no deadline. Claude, an AI coding assistant, writes all of the code. Each working conversation with it is a "Claude session". The author draws all the art and plays every build.

Version 1 is a complete, small game:

*   one level
*   one power-up: the ball splits into three
*   lives and score
*   a high score that is kept after the Playdate is switched off

The code is laid out so more levels and power-ups can be added later without rewriting it. Version 1 has no music or sound effects; the only sound is the announcer voice ([speech.md](speech.md)). (Music was added later, on branch `music`; see [music.md](music.md).) The game is written in C against the Playdate C API.

## The Problem

The author wants to play a brick-breaker on their Playdate that feels better than the existing ones. In their view, the existing ones fall short in four ways:

*   plain shapes instead of drawn art
*   little reaction when a brick breaks
*   an uneven frame rate
*   a paddle that doesn't respond well

The mechanics are well known, so building the rules is not the hard part. Three other problems are:

1.  **Finishing.** The author has little game-development experience and one unfinished game. A project whose goals have no end point, like "polish everything", tends to stall before it becomes playable. The design must reach a complete, playable game early, and give each quality goal a clear finish line.
2.  **Feel on real hardware.** The Simulator on a computer does not show how the crank feels or how fast the game runs on the device. Every quality claim must be checked on the Playdate itself.
3.  **All code is AI-written, and the author does not read it.** The author writes no code. They follow progress by playing builds in the Simulator and on the device, and give feedback on how it plays. AI assistants sometimes invent Playdate functions that don't exist, and mix up approaches between sessions. With no human reading the code, the safety net has to be written rules every session follows, automated tests, and logs Claude can read. A bug that no Claude session can reproduce is a likely point for the project to stop.

**Proposed solution:** a small C game built on the Playdate C API, in milestones. C was chosen over Lua for direct control of memory and timing, no garbage-collector pauses, and game logic that can be tested on the Mac with memory checking. The cost is accepted knowingly: a cross-compiler toolchain, more code per feature, no CoreLibs helpers, and memory bugs that can freeze the device. The design limits that risk by using no memory allocation during gameplay (fixed-size arrays only), and by requiring every build to pass the Mac tests before it goes to the device. The build uses the SDK's Makefile setup; there is no Xcode project. Each milestone ends with a build tested on the device and saved in git. Written conventions keep every Claude session on the same approach. Quality goals are turned into measurable checks: a frame-time logger and a stress scene for performance, and a fixed checklist for visual effects.

## Goals

1.  **A complete game loop on the device.** Start a game, serve, play, lose lives, reach game over or clear the level, see the score, return to the title. Measured by: ten full games (title screen to GameOver or Win) played on the device with no crash and no stuck state.
2.  **Responsive relative crank control.** Turning the crank moves the paddle with no lag you can feel and no sudden jumps. The sensitivity is tunable from the system menu. Measured by: the author judges it fun at milestone M1, with only the paddle and ball on screen.
3.  **Steady frame rate.** The game holds its target frame rate on the device under the heaviest load version 1 can produce: full brick grid, three balls at top speed, maximum particles. Target: 50 fps, so 20 ms per frame. A frame counts as dropped when more than 25 ms pass between the starts of two updates. Measured by: zero dropped frames during 120 seconds of the stress scene on the device.
4.  **No missed collisions.** The ball never passes through a brick, wall or paddle. Measured by: 5 minutes of play at top ball speed (5.0 px/frame) on the device with no pass-through seen. The debug option "Fast start" starts play at top speed for this test, and `make test` runs the same check automatically.
5.  **Multiball.** Picking up the power-up splits one ball into three. Multiball lasts until balls are lost. A life is lost only when the last ball is gone. Measured by: the M5 exam.
6.  **Persistent high score.** The best score survives a reboot of the Playdate. A missing or damaged save file gives a high score of 0 instead of a crash. Measured by: the M3 exam.
7.  **Visual polish to a fixed checklist.** Every element has drawn art and one effect, per the polish checklist in Technical Plan §10. Breaking a brick gets a flash, particles and a short screen shake. Measured by: every checklist item done, with the frame-rate goal still met.
8.  **Room to grow.** A new level is added by adding one C source file with a constant level array (a grid of characters) and one line in the level list. No game logic changes. `make test` checks every level and reports the level name, row and column if a level has an unknown brick symbol or the wrong size. Balls are always handled as a list. Game effects listen to game events instead of being called from the physics code.
9.  **Code AI sessions can keep consistent and debug.**
    *   `CONVENTIONS.md` is read by every AI session. The project is in git. Compiler warnings count as errors.
    *   Game logic with no Playdate calls lives in its own files: physics, collision, the level check, scoring and the save-file format. It is compiled and run as automated tests on the Mac with `make test`, with memory checking turned on.
    *   Debug builds print key events and frame times to the Simulator console.
    *   Input is recorded each frame on the device or in the Simulator. Claude replays the recording on the Mac with `make replay`, which prints the event log and the game state, so a bug seen in play can be reproduced without watching the screen. The recording stores the same rounded input the game used, plus the menu settings, and a state checksum every 250 frames, so a replay that drifts from the original reports it.
    *   Measured by: `make test` passes before every device build.
    *   Known gap: memory bugs in drawing code or SDK calls are not covered by Mac tests. They are tracked down from logs, and Goal 10 keeps them rare.
10. **No memory allocation during gameplay.** Game data (balls, bricks, capsule, events) lives in static arrays that need no allocation. Particles and sprites are created once at start-up. This is a coding rule in `CONVENTIONS.md`, checked by `make test`, which fails if `src/core/` contains any allocation call. Measured by: the M5 stress run shows no dropped frames. The C API offers no heap statistics, so allocation inside the SDK can only be seen through its effect on frame time.

## Non-Goals

*   **Music and sound effects** in version 1. (The announcer voice was added later; see [speech.md](speech.md).) The game still reports its events in one place so sound can be added later.
*   **Absolute crank control,** where crank angle equals paddle position.
*   **Release** on Catalog or itch.io, or tuning for players other than the author.
*   **More than one level or more than one power-up** in version 1.
*   **A general power-up system.** It waits until a second power-up exists and shows what it needs. (Replaced by [powerups.md](powerups.md).)
*   **Lua code.** The game is C only. No mixed Lua/C setup.
*   **A level editor,** online scores, or a top-10 score list.
*   **Atari Breakout's name, art or level layouts.**

## Milestones

Each milestone ends with an exam on the device and a git commit. Full details are in the Detailed Implementation Plan.

| Milestone | Content | Exit check (author) |
|---|---|---|
| M0 | Toolchain, project skeleton | "Tegel" and 50 fps on the device |
| M1 | Paddle, ball, walls, crank | Go or no-go: is moving the paddle fun? |
| M2 | Complete game: bricks, lives, score, game over, win | Play to game over and to a win. 5 minutes at top speed with no pass-through |
| M2.5 | Debug tools and replay | Stress scene runs 120 s with 0 dropped frames |
| M3 | High score | Survives a restart. A damaged save gives 0 |
| M4 | Brick-hit effects (placeholder art) | Every §10 effect visible |
| M5 | Multiball | Split works. Stress with all effects: 0 dropped frames |
| M6 | Author's art | Ten full games. No placeholder shapes left. **Version 1 done** |

## Open Questions

**Resolved during drafting** (author decisions, 2026-11-28):

| Topic | Decision |
|---|---|
| Language | C, Playdate C API |
| Frame rate | 50 fps hard target (20 ms per frame) |
| Drawing | C API sprite system; own collision code, sprite collision not used |
| Timing | One fixed physics step per frame; speeds in pixels per frame |
| Paddle | Horizontal, at the bottom |
| Clearing the only level | "You win" screen with lives bonus, then back to title |
| Docked crank | Pause, show a crank prompt drawn by the author |
| Level format | Compiled C arrays (character grids) plus a level list |
| Build | SDK Makefile (`common.mk`), no Xcode project |
| Who writes code | Claude only; the author plays builds and gives feedback |
| If the crank fails the M1 test | Switch to D-pad control; docking stops pausing (author decision, 2026-11-28) |

**Still open** (starting values are set in the Technical Plan and tuned by play; they do not block implementation):

*   **Crank feel:** whether fast cranking moves the paddle further per degree than slow cranking. Debug builds have a "Crank boost" toggle so the author can try both in M1. After M1, the chosen behaviour is fixed in `config.h` and the toggle is removed.
*   **Tuning numbers:** crank sensitivity, ball speeds, points, lives. Starting values are in `config.h` and change after play feedback.

## Critical User Journeys (CUJs)

### CUJ 1: Play a full game

*   **Given**: Tegel is installed on the Playdate, and the crank is undocked.
*   **When**: The player opens Tegel, presses A on the title screen, presses A to launch the ball, and turns the crank to keep the ball in play until all lives are lost.
*   **Then**: The paddle follows the crank, bricks break with a visible effect, the score rises, and each lost ball ends a life. After the last life, a game-over screen shows the score. Pressing A returns to the title.

### CUJ 2: Beat the high score and keep it

*   **Given**: A high score is saved from an earlier session.
*   **When**: The player ends a game with a higher score, then switches the Playdate off and on and opens Tegel again.
*   **Then**: The game-over screen shows "New high score", and the title screen shows it after the restart.

### CUJ 3: Multiball

*   **Given**: A game is in progress with one ball.
*   **When**: The power-up capsule falls and the paddle catches it.
*   **Then**: The ball splits into three. Losing two of them costs nothing. Losing the last one costs a life, and the game returns to serving one ball.

### CUJ 4: Pause and resume

*   **Given**: A game is in progress.
*   **When**: The player presses the Menu button, then closes the menu. Or the player docks the crank.
*   **Then**: The game stops while the menu is open and continues from the same state when it closes. Docking the crank during Serve or Play pauses the game and shows the crank prompt. Undocking resumes from the same state, and the paddle doesn't jump.

### CUJ 5: Add a level later

*   **Given**: Version 1 is done.
*   **When**: Claude adds a level source file with a character-grid array and registers it in the level list.
*   **Then**: The game plays it after level 1 with no other code change. A bad symbol or wrong grid size is caught by `make test`, which reports the level name, row and column.

--------------------------------------------------------------------------------

## Technical Plan (Architecture)

From here on, this document is written for Claude sessions. The author doesn't need to read it: the Goals, Milestones and user journeys above describe what the game does. Where this section and the code disagree on an exact rule, the code and its tests win. This section states the guarantees the code must keep.

API names were checked against the installed SDK, version 3.1.2, at `$PLAYDATE_SDK_PATH/C_API`.

### 1. Two layers: pure game logic and the Playdate layer

The code is split into two layers. The split exists so Claude can test most of the game on the Mac without anyone reading the code (Goal 9).

*   **Core (`src/core/`)** is plain C. It never includes `pd_api.h` and never tests `TEGEL_DEBUG`.
    *   It holds the whole game simulation:
        *   paddle, balls, bricks and capsule
        *   collision, scoring and lives
        *   the state machine
        *   the level check
        *   the save-file format and the recording format
    *   It takes one `GameInput` per frame and produces a new game state plus a list of events.
    *   It compiles for the device, for the Simulator, and for Mac tests and replay, and behaves the same in all of them.
    *   Debug-only behaviour (Fast start, Stress) enters the core only through fields in `Settings`.
*   **Platform (`src/platform/`)** is the only code that calls the Playdate API:
    *   the entry point
    *   input
    *   sprites, drawing and visual effects
    *   the system menu
    *   files
    *   debug tools

    It turns Playdate input into a `GameInput`, calls the core once per frame, and draws the result.

```text
Playdate OS ──events──► main.c ──update() 50×/s──┐
                                                  ▼
  input.c ──GameInput──► core: game_step() ──► Game + EventList
  (crank, A, B, dock)     (pure C, fixed step)        │
                                                      ├──► render.c (sprites)
                                                      ├──► fx.c (flash, particles, shake, squash, trail)
                                                      ├──► save.c (on GameEnded)
                                                      └──► debug.c (record, overlay, frame timing)
```

### 2. Frame loop

One `update()` call per frame, at `setRefreshRate(50)`:

1.  **Frame timing (debug builds).** The time since the start of the previous `update()` is measured with `getElapsedTime()`, then `resetElapsedTime()` is called. A frame counts as **dropped** if that time is over 25 ms (more than 1.25 frame periods). Measuring between update starts includes the display transfer, which the sprite-and-shake risk is about.
2.  **Input.** Read `getCrankChange()`, `isCrankDocked()` and the A and B button presses for this frame.
    *   The crank change is converted to whole hundredths of a degree (`int16`) and kept that way in `GameInput`, so live play and replay use identical numbers.
    *   The first crank change after `kEventResume` or after an undock is discarded. Otherwise everything cranked while paused arrives in one frame and the paddle jumps.
3.  **Step.** `game_step(&game, &input, &events)` runs exactly one fixed simulation step. Speeds are in pixels per frame.
4.  **React.** Effects, saving and recording read the event list.
5.  **Draw.** Sprite positions and images are updated only where they changed, then `updateAndDrawSprites()` is called. `update()` returns 1.

If a frame runs late, the game slows for that moment. Nothing is skipped.

### 3. Data model and memory

*   **Core data** lives in static arrays and needs no allocation.
*   **Platform objects** (sprites, bitmaps, the font, the recording buffer) are created once, in `*_init` functions called from `kEventInit`.
*   Nothing is created or freed during play (Goal 10).
*   `formatString` allocates (pd_api_sys.h:86), so the score text is formatted into a fixed buffer instead.

| Item | Storage | Limit |
|---|---|---|
| Balls | `Ball balls[MAX_BALLS]` + count | 3 (as built after M5: 9) |
| Bricks | grid `[BRICK_ROWS][BRICK_COLS]` | 128 (8 × 16) |
| Capsule | one, with an active flag | 1 falling at a time (as built after M5: `capsules[MAX_CAPSULES]` slots, 16; a level may hold at most 16 `*` bricks) |
| Events per frame | fixed list + count | 32; extras dropped and counted |
| Particles (platform, `fx.c`) | fixed pool, reused oldest-first | 64 |
| Sprites (platform) | created at init, hidden when unused | 209 in total: 128 bricks, 64 particles, 3 balls, 9 trail positions, paddle, capsule, score bar, state screen, debug overlay |
| Recording buffer (platform, debug) | fixed, allocated at init | 10 minutes of frames |

Numbers are `float`, never `double`, because the device's FPU only does single precision.

### 4. Playfield and rules

These are starting values. After tuning, `config.h` is the source of truth. The numbers that shape the architecture are the 20 ms budget, the pool sizes, and the sub-step limit compared with the ball and brick sizes (§6).

All positions are **centres**, which matches the SDK's sprite default. The screen is 400 × 240.

*   The score bar takes the top 16 px. The top wall is at y = 16.
*   Bricks are 24 × 10 px, 16 columns × 8 rows, starting at y = 32 with 8 px side margins.
*   The paddle is 48 × 6 px, centred at y = 224.
*   The ball has radius 3. A ball is lost when its centre goes below y = 240.
*   The capsule is 12 × 6 px. It spawns at the centre of the broken brick, falls 1.2 px/frame, and is caught when its rectangle overlaps the paddle's.
*   **Ball speed** belongs to the game, not to each ball:
    *   It starts at 2.5 px/frame and rises 0.25 every 10 bricks broken, up to the top speed `BALL_SPEED_MAX` = 5.0.
    *   It is not reset when a life is lost. It resets only when a new game starts.
    *   Every ball moves at the current game speed. New balls from a split use it too.
*   3 lives. 10 points per brick, 500 per life left on the "You win" screen (`LIFE_BONUS`).
*   Level design note: a level with about 100 or more bricks lets normal play reach top speed. This is not a rule, because Fast start covers top-speed testing.

### 5. Crank to paddle

*   The paddle moves by `crank change × sensitivity` and is clamped at the walls.
*   **Sensitivity** is a system menu options item: Low, Mid and High (1.0, 1.5 and 2.0 px per degree). The default is Mid.
*   **Crank boost** is always on (author choice after M1, 2026-11-28): each degree beyond 10° in one frame counts as 1.5°. The default sensitivity is High.
*   **Settings snapshot:** `Settings` (sensitivity, boost, fast start, stress) follows the menu while the ball rests on the paddle (Serve). It is fixed from the launch until the next Serve. A change made during play shows in the score bar as pending and takes effect at the next serve. The recording stores the settings in force at each launch, so replay stays exact.
*   **M1 no-go fallback:** if the author judges the crank no fun in M1, the game switches to the D-pad. Left and right move the paddle at a constant speed set in `config.h`. Docking then stops pausing the game (author decision, 2026-11-28).

### 6. Collision and bounce

Collision is hand-written. The SDK's sprite collision functions are never called. Guarantees:

*   **Sub-steps:** each frame, each ball moves in `ceilf(speed / 2.5f)` sub-steps, so it never moves more than 2.5 px per sub-step. That is less than the ball's radius and the paddle and brick thickness. The paddle moves first, then the balls.
*   **Bricks:** in each sub-step, only the grid cells the ball overlaps are checked, in a fixed order. The ball is pushed out of any brick it overlaps. It reverses at most once per axis per sub-step. When the ball overlaps two bricks, both break.
*   **Paddle:**
    *   Only balls moving down bounce off it. An overlap pushes the ball above the paddle. A hit on the paddle's side counts as a hit on its top.
    *   The new direction is looked up in `BOUNCE_DIRS[13]` in `physics.c`: unit vectors from −60° to +60° in 10° steps, written as constants. The hit offset across the paddle (from −half width to +half width) picks the entry. Negative means left.
    *   No `sinf`, `cosf` or `atan2f` in the core.
*   **Minimum vertical speed:** after every bounce and every split, |vy| is at least `MIN_VY_RATIO` (0.3) × speed.
*   **Walls:** left, right and top (y = 16) reflect.
*   **Fast paddle:** the paddle is not sub-stepped. If play in M1 or M2 shows the paddle jumping past the ball, a swept test is added then.

### 7. Game states

There is one `GameState` value and a `switch` in `game_step()`. No flags are scattered across the code.

```text
Title ─A─► Serve ─A─► Play ─last ball lost─► LifeLost ─(N frames)─► Serve, or GameOver if no lives left
                        └─all bricks gone─► LevelClear ─(N frames)─► Serve (next level), or Win if no more levels
GameOver / Win ─A─► Title
Serve or Play ─crank docked─► Paused ─crank undocked─► back to the state it came from
```

*   **Title → Serve** calls `game_new()`. It resets score, lives, speed and level, keeps the high score, and takes the settings snapshot.
*   **Serve:** the ball sits on the paddle and moves with it. A launches it straight up.
*   **A** works only in Title, Serve, GameOver and Win. **B** is unused in version 1.
*   **Docking** pauses only from Serve and Play. In other states, docking does nothing.
*   **LifeLost and LevelClear** last `LIFE_LOST_FRAMES` and `LEVEL_CLEAR_FRAMES` (50 each, 1 s). The state timer counts frames spent in the current state.
*   **GameOver and Win:**
    *   On entry, the game sets `new_high_score` and updates the high score if it was beaten.
    *   It emits `GameEnded` once.
    *   The screen shows the score, and "New high score" when one was set.
*   **System menu:** while it is open, the OS stops calling `update()`. M0 confirms this on the device.

### 8. Multiball

Power-ups beyond multiball (Fireball, Unstoppable, Laser) are designed in [powerups.md](powerups.md).

*   Capsule bricks drop a capsule when broken. A multiball capsule brick is `*` in the level file.
*   **Any number of capsules can fall at once.** There are `MAX_CAPSULES` (16) slots, and `level_check` rejects a level with more than 16 capsule bricks, so a free slot always exists. Several catches on one frame each count, in slot order.
*   **Catching a multiball capsule** splits **every** ball into three: the original, plus copies rotated −20° and +20° from its direction. The rotation uses constant cos/sin values. Then the vertical minimum applies. `MAX_BALLS` is 9 (1 → 3 → 9). If the cap cuts a split short, the highest balls split first (smallest y; on a tie, the lowest index).
*   **Catching at 9 balls** gives 100 points instead.
*   Balls don't collide with each other. A life is lost only when the last ball is gone (decision D8 in concepts_brief.md).
*   Falling capsules are removed on life lost and on level clear.
*   These rules are the author's requests after M5 (2026-11-28). The first version split only the highest ball, with 3 balls and one capsule at a time.

### 9. Levels

*   Each level is a `const` struct in `src/levels/level_NN.c`: a name and `BRICK_ROWS` strings of `BRICK_COLS` characters.
*   Symbols:
    *   `.` empty
    *   `#` brick
    *   `*` brick that drops the capsule

    Every brick breaks in one hit.
*   `src/levels/level_list.c` holds the ordered list. `make test` checks every level and reports the level name, row and column for:
    *   a wrong row count or a missing row
    *   a wrong row length
    *   an unknown symbol

    `level_check` is never called while the game runs.
*   As built (2026-11-29): the symbols now include the power-up letters (see [powerups.md](powerups.md) §1). There are three levels: Level 1, Level 2 (Pillars) and Level 3 (Vault). How they were designed and playtested: [docs/planning/level_design_notes.md](../planning/level_design_notes.md). `make levelbot` plays every level with a bot on the Mac.
*   **Level clock and time bonus** (author's request, 2026-11-29). Each level sets its clock in seconds (`Level.seconds`; Level 1: 180, Level 2: 200, Level 3: 220). `level_check` requires 1 to `LEVEL_SECONDS_MAX` (999).
    *   The clock counts down one per Play frame (`Game.time_frames`). It doesn't run in Serve, Paused, or behind a message box. A lost ball doesn't reset it.
    *   At 0 the clock stops, with no penalty: play goes on and the level just gives no bonus (the author's choice over a "hurry up" speed-up or losing a life).
    *   At a level clear, each whole second left scores `TIME_BONUS_PER_SECOND` (10). The bonus is kept in `Game.time_bonus` for display. The last level gets its time bonus before the lives bonus.
    *   The score bar (author's choices): the score at the left edge, the lives in the middle, and "n/m · M:SS" at the right edge: the level of the levels (the slash is a drawn line, the font has none), a dot, the clock; no best score (it is on the title), rounded down like the bonus, so 0:00 means no bonus. The font has no ':', so the colon is drawn as two small squares. LEVEL CLEAR (author's request, 2026-11-29: the box was too boring) is now a pinball banner: a glow sweeps across and lights the words LEVEL CLEAR, which stay lit (`level-clear-table-400-32.png` from `tools/make_art.py`); the time bonus counts up below it with a tick (from frame `CLEAR_TALLY_START`, over `CLEAR_TALLY_FRAMES`), the score bar rolls up with it, then a ding and a shine of the glow over the letters. It lasts 3 s (`LEVEL_CLEAR_FRAMES` 150). YOU WIN (author's request, same day) replaces its picture with the same kind of banner (`you-win-table-400-32.png`), the lives bonus counted into the score with ticks, a ding and shine, NEW HIGH SCORE blinking, PRESS A, and fireworks (particle bursts in `fx.c` with pops in `sfx.c`) every `WIN_FIREWORK_EVERY` frames. Sounds in `sfx_screens` (`sfx.c`). GAME OVER (author's request) dropped its picture for the same banner (`game-over-table-400-32.png`) in the middle, under the bricks left standing, with the score, the best score or a blinking NEW HIGH SCORE, and PRESS (A) below it; the paddle is hidden; no fireworks. The title (same day) keeps the author's picture and adds, in the overlay: the TEGEL banner (`tegel-table-280-32.png`, revealed, then a shine every `TITLE_SHINE_EVERY` frames), PRESS (A) TO START blinking, and sparks off the comet's impact (`TITLE_IMPACT_X/Y`). Every "PRESS A" draws the A as a round Playdate A button (`draw_press_a`).
    *   Both fields are in the checksum. With these clocks, the playtest bots' median bonus is 700–870 per level, about what the level's bricks are worth.

### 10. Events and effects

*   **Events.** `game_step()` appends four kinds of event: `BrickBroken`, `PaddleHit`, `LifeLost` and `GameEnded`, each with a position.
    *   Effects, saving and recording read them. They never change game state.
    *   Sound in a later version reads the same list.
*   **Effect state** (squash timers, flash timers, the trail) lives in `fx.c`, not in the core.
*   **Reduce Flashing.** When `getReduceFlashing()` is on, the screen inversion and the shake are skipped.

**Polish checklist (Goal 7).** This is the only checklist. Each element has its art (M6) plus the effect listed:

| Element | Effect |
|---|---|
| Brick | Flashes inverted for 2 frames (`kDrawModeInverted`) when broken (placeholder art: a white brick in a black frame, since an inverted solid brick just looks gone). 6–8 particles, alive at most 15 frames. Screen shake of 2 px for 4 frames with `display->setOffset` |
| Paddle | Squash for 3 frames on `PaddleHit` |
| Ball | A 3-position trail |
| Life lost | Screen inverted for 2 frames with `setInverted` |
| Capsule | Art only |
| Score bar | Art only |
| Title, GameOver, Win, Paused crank prompt | Art only |

**As built (M4):** the 128 brick sprites and 64 particle sprites dropped every frame on the device in the stress scene. The §14 fallback is in use: all bricks are one cached screen-sized bitmap on one opaque sprite, and a cell is redrawn only when it changes. Particles are drawn directly after the sprites, and their area is marked dirty with `addDirtyRect`. With that, stress with all effects runs at 0 dropped frames, longest 20.8 ms.

**As built (after M5):** with 9 balls, the 9 ball sprites and 27 trail sprites dropped 350 of ~500 frames on the device (longest 37.8 ms). Balls, trail dots and capsules are now drawn directly after the sprites, like the particles, with `addDirtyRect`. Stress with 9 balls: 0 dropped, longest 21 ms. **Rule for new moving objects: draw them directly, do not add sprites.** The sprites left are the paddle, the brick layer, the score bar and the state screen. All direct drawing goes through one function, `render_overlay` in `render.c`: capsules, then each ball with its trail (one dirty rect per ball and trail), then particles. The overlay is drawn only in Serve and Play, so while a message box or full-screen art is up (including Paused) the balls, capsules, trails and particles are hidden. Stress keeps all 16 capsule slots falling, so it covers the busiest case. Measured on the device: 0 dropped, longest 21.7 ms. Particles then got one dirty rect per burst instead of one each (16 group ids, used in turn), and Stress refills particles in whole bursts: 0 dropped, longest 20.8 ms.

### 11. High score saving

The C API has no ready-made save store, so saving uses the file API.

*   **Format:** `core/save_format.c` writes one text line: prefix, version, high score and checksum. The exact format is defined by that file and its tests.
    *   A missing file, wrong prefix, unknown version, bad checksum, or an out-of-range number all give 0, never a crash.
*   **Write:** `save.c` writes `save.tmp` and closes it. It renames `save.tmp` over `save.dat` only if every byte was written and `close` succeeded. `rename` overwrites the target, so there is no delete first.
    *   On any failure, it logs `geterr()` and keeps the old `save.dat`.
*   **When:** saving happens only on `GameEnded` with `new_high_score` set. A game in progress never holds an unsaved best.
*   Simulator and device keep separate save files.

### 12. Debug tools

These are compiled only in debug builds (`make DEBUG=1`). The Playdate allows **at most three** custom system menu items:

| Item | Builds | Purpose |
|---|---|---|
| Sensitivity | all | Low, Mid or High |
| Crank boost | debug, until M1 decides | |
| Debug | debug | Normal, Overlay, Stress or Fast start. Overlay, Stress and Fast start all show the overlay |

*   **Overlay:** fps (`display->getFPS`), dropped frames, the longest frame, work time inside `update()`, ball and particle counts, and the crank change. Logging and the overlay use whole numbers only (microseconds or hundredths), because `-Wdouble-promotion -Werror` stops floats being passed to `logToConsole`.
*   **Frame log:** every 5 seconds, the longest frame, the average and the dropped-frame count are written to the console.
*   **Recording (always on in debug builds):**
    *   Each game is recorded from its first Serve frame into a fixed buffer that holds 10 minutes.
    *   The recording holds:
        *   a header with the format version, git commit, level index, settings snapshots and frame count
        *   one `GameInput` per frame
        *   a game-state checksum after every 250th step
    *   It is written to `rec.dat` on `GameEnded`, `kEventPause` and `kEventTerminate`. None of these happen during play.
    *   **As built (M2.5):** a recording starts on the frame A is pressed on the title screen, and `game_new` resets everything except the high score, so replay starts from `game_init` with the header's high score and menu settings. Instead of settings snapshots, every menu change is stored with its frame, which also covers the Serve rule (settings follow the menu during Serve).
    *   A hard freeze loses the recording (accepted risk, §14).
    *   If the buffer fills, recording stops and logs it.
*   **Replay on the Mac:**
    *   `make replay REC=recordings/<name>.dat [FRAME=N]` builds a Mac program from the core and the levels.
    *   It runs `game_init` and `game_step` over the recording, and prints each event with its frame number, plus the full game state at the end or at frame N.
    *   **On a checksum mismatch,** it reports the frame. It first compares the git commit in the header with the current one, and reports "different code" if they differ.
    *   **Recordings are valid only for the commit they were made with.** Old recordings are reference material, not tests.
*   **Same results on device and Mac:**
    *   All builds use `-ffp-contract=off`, and the core uses no trig, so results are *expected* to be identical. Checksums detect any drift.
    *   If a device recording doesn't match on the Mac, the claim is limited to "exact on the same platform", and Simulator recordings are used for replay.
*   **Stress (`Settings.stress`, applied by the core):**
    *   Stress runs the normal Play step, then refills: bricks reappear right after breaking, and every capsule slot keeps falling, cycling through the power-up kinds. It skips the lost-life and level-clear checks. See [powerups.md](powerups.md) §10.
    *   Full grid. The bottom reflects.
    *   9 balls at top speed.
    *   The game never changes state, until Normal is chosen in the menu, which returns to the title screen.
    *   It starts on launch from Serve while Stress is chosen.
    *   `fx.c` keeps all 64 particles active and shakes on every brick break.
    *   This is the 120-second test for Goal 3.
*   **Fast start (`Settings.fast_start`):** each new game starts at top speed. Used for the Goal 4 test.

### 13. Build and tests

*   **Makefile.** It includes the SDK's `buildsupport/common.mk`. `make` runs `make test` first, then builds the Simulator and device versions and packages `Tegel.pdx`. `make DEBUG=1` does the same with the debug tools.
*   **`SRC`** lists source files as paths from the project root, collected with `$(wildcard src/*/*.c)`. `common.mk` passes `SRC` straight to clang for the Simulator build (common.mk:167), so file names that rely on `VPATH` don't work. A new level file is picked up without a Makefile edit.
*   **`UINCDIR = src`.** Includes are written from `src`, for example `#include "core/types.h"`.
*   **One warning set, `WARN`:** `-Wall -Wextra -Werror -Wdouble-promotion -Wstrict-prototypes -ffp-contract=off`. It is used for all four builds:
    *   device: through `UDEFS`
    *   Simulator: through `CLANGFLAGS`, added **after** the `include`, because `common.mk` sets `CLANGFLAGS = -g` with a plain `=`
    *   Mac tests and replay: directly
*   **Effect of the warnings:**
    *   Functions without parameters are declared `(void)`.
    *   Unused callback parameters get `(void)param;`.
*   **Debug builds** use a separate object folder, so switching between `make` and `make DEBUG=1` never reuses stale objects.
*   **Header changes:** the Simulator library also depends on every header and the Makefile. Otherwise `common.mk` would not rebuild it after a header-only change (common.mk:166).
*   **`make test`:**
    1.  Fails if `src/core/` contains a call to `malloc`, `calloc`, `realloc`, `free`, `sinf`, `cosf` or `atan2f`. The check is a recursive search that matches calls only.
    2.  Compiles `src/core/`, `src/levels/` and `tests/` with Mac `clang`, `WARN` and `-fsanitize=address,undefined`, then runs them.
*   **Placement.** The `test` and `replay` targets are defined after the `include`, so `all` stays the default.
*   **SDK path.** It is found without `PLAYDATE_SDK_PATH`. The Makefile, copied from the SDK's Hello World example, falls back to `SDKRoot` in `~/.Playdate/config`.

### 14. Risks and checks to run early

| Risk or check | When | If it fails |
|---|---|---|
| The SDK's own `setup.c` compiles under `WARN` (it has an unused `_REENT` parameter) | M0 | Compile `setup.c` without `-Werror`, by giving it its own rule |
| `update()` stops while the system menu is open | M0 | Pause the game on `kEventPause` as well |
| `make test` with memory checking runs on this Mac | M0 | Run plain tests without memory checking and rely more on logs |
| The crank feels right (sensitivity, with and without boost) | M1 | Tune `config.h`. If the author still says no-go: switch to the D-pad (§5) |
| A ball at top speed never passes through anything | M2 (Fast start) and `make test` | Smaller sub-steps. Swept paddle test |
| A device recording replays on the Mac with all checksums matching | M2.5 | Claim exactness for the same platform only, and replay Simulator recordings |
| All 209 sprites plus shake stay under the 25 ms dropped-frame line in the stress scene | M2.5 (placeholders) and M5 (full effects) | First, shake only the bricks near the hit. Then replace the 128 brick sprites with one cached brick image or an `LCDTileMap` sprite, redrawn only when a brick breaks |
| A memory bug freezes the device | any time | Accepted: the recording is lost. Debugging relies on the console frame log and on reproducing the bug in the Simulator |
| An AI session invents an API or breaks a convention | any time | `CONVENTIONS.md` rule: check the SDK header before using a function. Warnings are errors. `make test` runs before every build |


--------------------------------------------------------------------------------

## Alternatives Considered

Each alternative below was raised during the brainstorm or drafting and turned down by the author. The reasons are recorded so later sessions don't reopen them without new information.

### Language: Lua, or Lua with C for slow functions

*   **Pros**:
    *   SDK CoreLibs (timers, animation, crank prompt, 9-slice images).
    *   Error messages with line numbers on the device.
    *   Faster to change and more public Playdate examples.
    *   Enough speed for this game, if allocation rules are followed.
*   **Cons**:
    *   Garbage-collector pauses can break a stable 50 fps.
    *   A misspelled name fails only when that line runs.
    *   Lua plus C means two build setups.
*   **Reason for rejection**: the author chose C for direct control of memory and timing, and no garbage collector. With all code AI-written, C's extra code is not a cost to the author. Its memory-bug risk is handled by fixed arrays and Mac tests.

### Crank: absolute angle as paddle position (full circle, or an arc with clamp)

*   **Pros**: crank angle equals paddle position, like the original rotary paddle knob.
*   **Cons**:
    *   Full circle: the paddle jumps from wall to wall at 360°→0°.
    *   Arc: needs a dead zone, and a naive clamp still jumps.
    *   Neither has physical stops.
*   **Reason for rejection**: relative control has no wrap problem, and its sensitivity is one tunable number.

### Circular arena (the paddle orbits a ring)

*   **Pros**: crank angle equals paddle angle with no wrap problem. Looks distinctive.
*   **Cons**: harder bounce math, an unfamiliar layout, a level format around a circle.
*   **Reason for rejection**: too much risk for a first finished game.

### Frame rate: locked 30 fps, or 50 with a 30 fallback

*   **Pros**:
    *   30 fps gives about 67% more time per frame and less ghosting on the reflective screen.
    *   The fallback keeps a way out.
*   **Cons**:
    *   Choppier fast ball and up to 33 ms of paddle lag.
    *   The fallback must be tested at both rates and needs speeds converted per second.
*   **Reason for rejection**: smooth motion and quick response are the main reasons for the project. 50 fps is a hard target, checked by the stress scene.

### Drawing: full redraw each frame, or own tracking of changed areas

*   **Pros**:
    *   Full redraw: simple, with the same cost every frame.
    *   Own tracking: the cheapest frames when little moves.
*   **Cons**:
    *   Full redraw always pays the full-screen cost.
    *   Own tracking has the most code, and a missed rectangle leaves stray pixels.
*   **Reason for rejection**: the author chose sprites, so the SDK tracks changed areas. Known cost: shake frames redraw the whole screen, and the stress scene measures this. A middle option, one cached brick image (or an `LCDTileMap` sprite) plus sprites for the moving objects, is the named fallback if the stress scene fails (Technical Plan §14).

### Collision: the SDK sprite collision functions

*   **Pros**: already written.
*   **Cons**:
    *   Built for rectangles, not a circle.
    *   No control over sub-steps or corner cases.
    *   Some query functions return arrays the SDK allocates.
    *   Can't be tested on the Mac.
*   **Reason for rejection**: own collision code in the core layer is testable on the Mac.

### Timing: movement scaled by elapsed time, or a fixed step with an accumulator

*   **Pros**: keeps real-time pace when a frame runs late.
*   **Cons**:
    *   Scaled movement makes late frames jump further, which causes missed collisions, and replays are not exact.
    *   An accumulator adds code and makes catch-up frames heavier.
*   **Reason for rejection**: at a stable 50 fps all three behave the same. Fixed steps are the least code and give exact replays.

### Paddle along the side (vertical)

*   **Pros**:
    *   Nearly twice the ball travel, so more reaction time.
    *   Finer crank control over 240 px.
    *   Paddle movement matches the crank's turning direction.
*   **Cons**: unfamiliar, fewer brick rows, the score display must avoid the ball's path.
*   **Reason for rejection**: the author chose the classic layout.

### After the only level: replay faster, or replay with a time bonus

*   **Pros**: the game never ends, so the high score keeps meaning. Difficulty rises without new levels.
*   **Cons**: the same layout gets repetitive, and the speed needs a cap.
*   **Reason for rejection**: the author chose a "You win" screen. Known limit: with one level, the highest possible score is fixed.

### Docked crank: D-pad while docked, or D-pad always

*   **Pros**: playable with the crank docked, and keyboard testing in the Simulator.
*   **Cons**: two inputs to tune, and the D-pad may replace the crank in practice.
*   **Reason for rejection**: the crank is the point of the game. Docking pauses. Exception: if the crank fails the M1 test, the D-pad replaces it (author decision, 2026-11-28).

### Level format: JSON, or a custom text grid in data files

*   **Pros**: adding a level is a data change, not a code change.
*   **Cons**:
    *   JSON needs a lot of callback code in C.
    *   A text grid needs its own parser.
    *   Both are packaged at build time, so adding a level still means a rebuild.
*   **Reason for rejection**: compiled C arrays have the least code and no load errors at run time.

### Build: CMake with an Xcode project

*   **Pros**: step-through debugging in Xcode, and an easy Mac test target.
*   **Cons**: one more tool to install, a harder-to-read build, and the author won't use Xcode.
*   **Reason for rejection**: the author writes and debugs no code. Debugging is done by Claude through Mac tests, logs and input replay.

### Saving: binary struct, or JSON through the SDK decoder

*   **Pros**: binary is the smallest. JSON is a standard format.
*   **Cons**: a binary struct depends on how the compiler lays out memory. JSON needs callback code for a single number.
*   **Reason for rejection**: a one-line text format with a version and checksum is easy to read when debugging, and easy to test on the Mac.

### A general power-up system with hooks

*   **Pros**: ready for more power-ups.
*   **Cons**: multiball has no timer and doesn't use the "on expire" hook. One example can't show what a general interface needs.
*   **Reason for rejection**: deferred until a second power-up exists (decision D4 in concepts_brief.md). **Replaced** by [powerups.md](powerups.md), which adds Fireball, Unstoppable and Laser.

### Music that follows the pace

*   **Pros**: the author's original idea for atmosphere.
*   **Cons**:
    *   Needs MIDI sequences and instruments set up in code, and "pace" has no definition.
    *   The largest cost and uncertainty in the brief.
*   **Reason for rejection**: all audio deferred past version 1 (decision D7 in concepts_brief.md). The event list is ready for it. The voice alone was later added through it ([speech.md](speech.md)).

--------------------------------------------------------------------------------

## Non-Functional Requirements

*   **Performance:** 50 fps, with zero dropped frames (over 25 ms between update starts) in the 120-second stress scene on the author's device. No allocation after start-up. `float` only.
*   **Memory:**
    *   Static arrays in the core. Platform objects created once in `*_init` functions.
    *   No recursion.
    *   No function's local variables over 8 KB. `common.mk` warns at `-Wstack-usage=8192`.
*   **Save safety:**
    *   The save is written to a temporary file, then renamed over the old one, and only after a complete write.
    *   A bad or missing save gives 0.
    *   The bundle ID `com.u840903.tegel` never changes, because the save folder depends on it.
*   **Accessibility:** the screen inversion and the shake are skipped when the system's Reduce Flashing setting is on.
*   **Security and privacy:** no concerns. The game uses no network and stores no personal data.
*   **Rollback:** every milestone ends with a git commit of a build that works on the device. Rolling back means checking out the previous milestone's commit.

--------------------------------------------------------------------------------

## Detailed Implementation Plan

Claude creates every file except the art in `Source/images/`, which the author supplies. Files are listed in the milestone where they first appear. Later changes to a file are listed in the milestone that makes them. Paths are relative to the project root. Item numbers are stable IDs.

Each milestone ends with an exam in two parts:

*   **Claude checks:** builds and tests.
*   **Author checks:** play on the device.

Then comes a git commit.

### M0: Toolchain and project skeleton

#### 1. `.gitignore` (Create)

*   **Proposed Changes**: ignore these build products:
    *   `build/`, `build-debug/`
    *   `*.pdx`
    *   `Source/pdex.elf`, `Source/pdex.dylib`
    *   `tests/run_tests`, `tools/replay`
    *   `*.dSYM`
    *   `.DS_Store`

    Keep `recordings/`.
*   **Why**: `common.mk` copies the compiled game into `Source/`. Build output must not be committed. Recordings reproduce bugs.

#### 2. `CONVENTIONS.md` (Create)

*   **Proposed Changes**: numbered rules every Claude session follows:
    1.  `src/core/` never includes `pd_api.h` and never tests `TEGEL_DEBUG`. Debug behaviour reaches the core only through `Settings`.
    2.  No allocation in `src/core/`. In `src/platform/`, these are called only from `*_init` functions:
        *   `newSprite`, `newBitmap`
        *   `loadBitmap`, `loadBitmapTable`, `loadFont`
        *   `realloc`
        *   `formatString`
    3.  `float` only, with `f` suffixes. No `double`. Logs and overlay numbers are whole numbers.
    4.  One fixed step per frame. Speeds are in px/frame. Game logic never uses elapsed time.
    5.  Balls are always a list (`balls[]` + `ball_count`).
    6.  Game logic never draws. It emits events. Effect state lives in `fx.c`.
    7.  Tuning numbers live in `src/config.h`. When this design and `config.h` disagree, `config.h` wins.
    8.  Use only functions declared in the SDK 3.1.2 headers (`$PLAYDATE_SDK_PATH/C_API/pd_api/`). Check the header first.
    9.  Never use "Breakout" in file names, code or on-screen text.
    10. `make` (which runs `make test`) must pass, and the game must run in the Simulator, before any device build. Commit at the end of each milestone.
    11. At most 3 system menu items: Sensitivity, plus Debug in debug builds, plus Crank boost until M1 is decided.
    12. No `sinf`, `cosf` or `atan2f` in `src/core/`. Use the constant tables.
    13. Functions without parameters are declared `(void)`. Unused callback parameters get `(void)param;`.
    14. Includes are written from `src/`, for example `#include "core/types.h"`.
*   **Why**: Claude sessions don't share memory. These rules keep them consistent.

#### 3. `CLAUDE.md` (Create)

*   **Proposed Changes**: imports `@CONVENTIONS.md`. It points to:
    *   `docs/designs/tegel.md`
    *   the SDK headers and `Inside Playdate with C.html`
    *   the build commands, including that `common.mk`'s own `make debug` (unoptimised build) is not `make DEBUG=1` (debug tools)
    *   how to read the Simulator console
    *   how to replay a recording
    *   the author's role: plays and gives feedback, doesn't read code
    *   the current milestone
*   **Why**: every session starts with the same context, without the author repeating it.

#### 4. `README.md` (Create)

*   **Proposed Changes**: plain steps for the author.
    *   **Build:** type `make` in Terminal in the project folder.
    *   **Simulator:** open `Tegel.pdx` with the Playdate Simulator app in `$PLAYDATE_SDK_PATH/bin`.
    *   **Device:** connect the Playdate with the USB cable. In the Simulator, choose Device → Upload Game to Device.
    *   **Debug version:** `make DEBUG=1`. The Playdate menu (Menu button) then has a Debug item.
    *   **Reporting a bug:**
        1.  Use the debug version. Play until the bug happens.
        2.  Lose all lives, or press Menu. Either saves the recording.
        3.  Copy `rec.dat` into the project's `recordings/` folder under a new name, such as `2026-12-01-ball-stuck.dat`:
            *   **Simulator:** from `$PLAYDATE_SDK_PATH/Disk/Data/com.u840903.tegel/`
            *   **Device:** put it in data-disk mode, then copy from `Data/com.u840903.tegel/`. The exact menu path is confirmed in M0.
        4.  Tell Claude what happened and roughly when.
    *   **Settings and art:** how to set sensitivity, and how to add art (M6).
*   **Why**: the author never needs to read code.

#### 5. `Makefile` (Create)

*   **Proposed Changes**: based on the SDK's Hello World Makefile.
    *   `PRODUCT = Tegel.pdx`.
    *   `SRC = $(wildcard src/*/*.c)`, with no `VPATH`.
    *   `UINCDIR = src`.
    *   `HEAP_SIZE` and `STACK_SIZE` from the example.
    *   `WARN` as in Technical Plan §13. `UDEFS += $(WARN)`.
    *   `DEBUG=1`:
        *   adds `-DTEGEL_DEBUG=1`
        *   sets `OBJDIR = build-debug`
    *   `include $(SDK)/C_API/buildsupport/common.mk`.
    *   **After the include:**
        *   `CLANGFLAGS += $(WARN)`, plus the debug define.
        *   The Simulator library depends on all headers and the Makefile.
        *   `all` depends on `test`.
        *   `.PHONY` targets `test` and `replay`, as described in §13.
        *   `replay` builds `tools/replay` from `src/core/`, `src/levels/` and `tools/replay.c`, then runs it with `$(REC)` and `$(FRAME)`.
        *   If the SDK's `setup.c` fails under `WARN`, it gets its own compile rule without `-Werror` (§14).
*   **Why**: one command per task, and every build gets the same strict checks.

#### 6. `Source/pdxinfo` (Create)

*   **Proposed Changes**:
    *   `name=Tegel`
    *   `author=Jan Griffioen-Jarfalk`
    *   `description=A crank-controlled brick-breaker`
    *   `bundleID=com.u840903.tegel`
    *   `version=0.1`
    *   `buildNumber=1`
*   **Why**: the bundle ID fixes the save folder.

#### 7. `src/platform/main.c` (Create)

*   **Proposed Changes**:
    *   `int eventHandler(PlaydateAPI* pd, PDSystemEvent event, uint32_t arg)`, with the `_WINDLL` export wrapper from the Hello World example.
    *   On `kEventInit`:
        *   store `pd`
        *   `setRefreshRate(50)`
        *   load `/System/Fonts/Asheville-Sans-14-Bold.pft` and `setFont`
        *   register `update` with `setUpdateCallback`
    *   Each later milestone adds its module's `*_init` call here.
    *   `update(void*)` returns 1. In M0 it draws "Tegel" and calls `drawFPS`.
*   **Why**: the single bridge between the OS and the game.

#### 8. `tests/test.h`, `tests/test_main.c` (Create)

*   **Proposed Changes**:
    *   A `CHECK(cond)` macro that prints the file and line on failure.
    *   `main` runs every test group and exits non-zero on any failure.
    *   M0 has one placeholder test.
*   **Why**: no external dependencies, and the M0 exam needs a passing test.

**M0 exam.**

*   **Claude checks:**
    *   `make` and `make DEBUG=1` pass, including `make test`.
    *   The `setup.c` warning check passes.
    *   `git init` and the first commit are done.
*   **Author checks:** in the Simulator and on the device, the screen shows "Tegel" and a frame counter reading 50.
*   **Recorded in `CLAUDE.md`:**
    *   whether `update()` stops while the menu is open
    *   the device data-disk steps

### M1: Toy (paddle, ball, walls, crank)

#### 9. `src/config.h` (Create)

*   **Proposed Changes**: every number from Technical Plan §4–§8, with units in comments:
    *   screen, score bar and wall positions
    *   brick, paddle, ball and capsule sizes
    *   `BALL_SPEED_START` 2.5, `BALL_SPEED_STEP` 0.25 per 10 bricks, `BALL_SPEED_MAX` 5.0 (px/frame)
    *   sub-step 2.5 px
    *   `MIN_VY_RATIO` 0.3
    *   the three sensitivities, and the boost threshold and factor
    *   `CRANK_BOOST_DEFAULT`
    *   `DPAD_SPEED`, used only if the M1 no-go fallback is taken
    *   lives 3, 10 points per brick, `LIFE_BONUS` 500, 100 points for a capsule at the cap
    *   capsule speed 1.2
    *   `LIFE_LOST_FRAMES` and `LEVEL_CLEAR_FRAMES` (50)
    *   `MAX_BALLS` 3, `MAX_PARTICLES` 64, `MAX_EVENTS` 32
    *   `M1_BOTTOM_BOUNCES` (1 in M1, deleted in M2)
*   **Why**: tuning is a change to one file.

#### 10. `src/core/types.h` (Create)

*   **Proposed Changes**:
    *   `GameInput`: crank change as `int16` hundredths of a degree, docked, A pressed, B pressed.
    *   `Settings`: sensitivity index, boost, fast start, stress.
    *   `Ball`: x, y, vx, vy. The speed belongs to `Game`.
    *   `Paddle`: x.
    *   `Brick`: alive, drops capsule.
    *   `Capsule`: active, x, y.
    *   `EventType` (`BrickBroken`, `PaddleHit`, `LifeLost`, `GameEnded`) and `Event`: type, x, y.
    *   `EventList`: fixed array, count, dropped count.
    *   `GameState`: Title, Serve, Play, Paused, LifeLost, LevelClear, GameOver, Win.
    *   `Game`:
        *   state, `paused_from`, state timer
        *   settings snapshot
        *   paddle, balls and count, game speed
        *   bricks, bricks left, bricks broken, capsule
        *   score, `high_score`, `new_high_score`
        *   lives, level index
*   **Why**: one data model with no Playdate types, so it compiles in tests.

#### 11. `src/core/physics.h`, `src/core/physics.c` (Create)

*   **Proposed Changes**:
    *   `BOUNCE_DIRS[13]` and the ±20° cos/sin constants.
    *   `void paddle_apply_crank(Paddle*, int16_t crank_hundredths, const Settings*)`: converts to float here, applies sensitivity and boost, and clamps.
    *   `bool ball_step(Game*, int i, EventList*)`, which returns true while the ball is alive. It covers sub-steps, walls and the paddle rules from §6. Bricks are added in M2.
    *   `void ball_launch(Ball*, float paddle_x)`: launches straight up.
*   **Why**: the collision maths is hard to check by eye, so it sits where tests reach it.

#### 12. `src/core/game.h`, `src/core/game.c` (Create)

*   **Proposed Changes**:
    *   `void game_init(Game*, int level, const Settings*, int high_score)`
    *   `void game_new(Game*, const Settings*)`
    *   `void game_step(Game*, const GameInput*, EventList*)`, which runs the paddle first, then the balls
    *   Settings are copied on each entry to Serve. Menu callbacks write into a `Settings` held by `main.c`, which passes it to the game when Serve begins.
    *   In M1 only Serve and Play exist. The bottom wall bounces while `M1_BOTTOM_BOUNCES` is set.
*   **Why**: one entry point per frame, so replay only has to feed the recorded inputs back in.

#### 13. `src/platform/input.h`, `src/platform/input.c` (Create)

*   **Proposed Changes**: `void input_read(GameInput*)`.
    *   Reads the crank change with `getCrankChange()` and converts it to `int16` hundredths with `lroundf`, clamped to ±32767.
    *   Discards the first change after `kEventResume` or an undock. `main.c` calls `input_discard_next_crank(void)` on resume.
    *   Reads docked with `isCrankDocked()`, and A and B presses with `getButtonState()`.
*   **Why**: keeps the Playdate input API out of the core.

#### 14. `src/platform/render.h`, `src/platform/render.c` (Create)

*   **Proposed Changes**:
    *   **`void render_init(void)`:**
        *   Creates placeholder bitmaps with `newBitmap` and draws into them between `pushContext` and `popContext`: `fillRect` for rectangles, `fillEllipse` from 0 to 360° for the ball.
        *   Creates the paddle, ball, brick, capsule, score bar and state-screen sprites with `newSprite`.
        *   For each one: `setImage`, or `setSize` plus `setDrawFunction` for sprites with no image; then `setZIndex` and `addSprite`.
        *   Unused sprites are hidden.
    *   **`void render_sync(const Game*)`:**
        *   Calls `moveTo`, `setVisible` or `setImage` only when a value changed.
        *   The score bar is redrawn into a fixed text buffer, with `markDirty`, only when the score, lives or high score change.
        *   The state screens are one full-screen sprite with a draw function per state: Title, Paused crank prompt, GameOver, Win, and "New high score".
    *   Brick sprites belong to `render.c`. `fx.c` may change a brick sprite's draw mode during its flash.
*   **Why**: sprites were chosen (Open Questions table). Creating them all at start-up means no allocation during play.

#### 15. `src/platform/menu.h`, `src/platform/menu.c` (Create)

*   **Proposed Changes**: `void menu_init(Settings*)`.
    *   **Sensitivity:** `addOptionsMenuItem` with Low, Mid and High, then `setMenuItemValue(item, 1)` so Mid is the default.
    *   **Crank boost:** debug builds only, `addCheckmarkMenuItem` set from `CRANK_BOOST_DEFAULT`.
    *   The callbacks write `Settings`.
*   **Why**: the 3-item menu limit.

#### 16. `tests/test_physics.c` (Create)

*   **Proposed Changes**:
    *   **Paddle and crank:**
        *   the crank moves the paddle by the expected amount at each sensitivity, with and without boost
        *   the paddle is clamped at both walls
    *   **Bounces:**
        *   walls reflect
        *   every `BOUNCE_DIRS` entry has length 1 (within 0.0001)
        *   the centre of the paddle sends the ball straight up, and the edges send it at ±60°
        *   a ball moving up through the paddle doesn't bounce
        *   the vertical minimum holds
    *   **Speed:** a ball moving straight down at top speed onto the paddle always bounces.
*   **Why**: Goals 2 and 4.

**M1 exam.**

*   **Claude checks:** `make` passes.
*   **Author checks:** on the device:
    *   turning the crank moves the paddle with no visible jumps, at all three sensitivities and with and without boost
    *   the ball bounces off the walls and the paddle
    *   **Go or no-go:** the author decides whether moving the paddle is fun.
*   **After the exam:**
    *   The chosen boost setting goes into `config.h`. The boost menu item, `Settings.boost`, its recording field and its tests are deleted.
    *   On a no-go, the paddle switches to D-pad control (§5). The input changes in items 10, 11 and 13 are made before M2.

### M2: Minimum complete game

#### 17. `src/core/level.h`, `src/core/level.c` (Create)

*   **Proposed Changes**:
    *   `Level`: name and `rows[BRICK_ROWS]`.
    *   `LevelError`: row, column and reason.
    *   `bool level_check(const Level*, LevelError*)` checks for a missing row, a wrong length and an unknown symbol.
    *   `void level_load(const Level*, Game*)`.
*   **Why**: Goal 8.

#### 18. `src/levels/level_list.h`, `src/levels/level_list.c`, `src/levels/level_01.c` (Create)

*   **Proposed Changes**:
    *   `extern const Level* const LEVELS[]` and `extern const int LEVEL_COUNT`.
    *   Level 1 is 8 rows of 16 characters, using `#`, `*` and `.`, with exactly 3 `*` bricks. The layout is the implementer's choice.
*   **Why**: adding a level means one file plus one line in the list.

#### 19. `src/core/game.c`, `src/core/physics.c`, `src/config.h` (Modify)

*   **Proposed Changes**:
    *   **States:**
        *   all states, timings and button rules from §7, including Paused and `game_new`
        *   `GameEnded` with `new_high_score`
    *   **Collision:**
        *   brick collision with the guarantees from §6
        *   `BrickBroken`, `PaddleHit` and `LifeLost` events
    *   **Rules:**
        *   the speed rules from §4
        *   `Settings.fast_start` applied in `game_new`
    *   Delete `M1_BOTTOM_BOUNCES`.
*   **Why**: Goal 1, a complete game.

#### 20. `src/platform/menu.c` (Modify)

*   **Proposed Changes**: in debug builds, add the "Debug" options item: Normal, Overlay, Stress and Fast start. Fast start sets `Settings.fast_start`. Stress and Overlay take effect in M2.5.
*   **Why**: the M2 exam needs Fast start.

#### 21. `tests/test_level.c`, `tests/test_game.c` (Create)

*   **Proposed Changes**:
    *   **`test_level`:**
        *   every entry in `LEVELS` passes `level_check`
        *   a missing row, a wrong length and an unknown symbol each report the exact row and column
    *   **`test_game`** (scripted inputs):
        *   Title → Serve → Play
        *   a lost ball removes a life
        *   0 lives → GameOver, with exactly one `GameEnded`
        *   clearing all bricks → Win, with the life bonus
        *   docking pauses from Serve and Play only, and undocking returns to the state unchanged
        *   speed rises every 10 bricks and isn't reset on a lost life
        *   a ball at top speed for 10000 frames over a full grid never ends up inside a live brick or below the paddle's top while above it
*   **Why**: Goals 1 and 4.

**M2 exam.**

*   **Claude checks:** `make` passes.
*   **Author checks:** on the device:
    *   play to game over, and to a win
    *   in the debug version, set Menu → Debug → Fast start, then play for 5 minutes: the ball never passes through a brick, a wall or the paddle

### M2.5: Debug tools and replay

#### 22. `src/core/replay_format.h`, `src/core/replay_format.c` (Create)

*   **Proposed Changes**:
    *   Encode and decode the recording:
        *   a header: format version, git commit, level index, frame count, and settings snapshots with the frame each was taken on
        *   frames: one `GameInput` each
        *   checksums: one after every 250th step
    *   `uint32_t game_checksum(const Game*)` hashes the game state field by field.
    *   The exact layout is defined by this file and its round-trip test, little-endian.
*   **Why**: Goal 9.

#### 23. `src/platform/debug.h`, `src/platform/debug.c` (Create)

*   **Proposed Changes**: `void debug_init(void)` creates the overlay sprite and the recording buffer. It also covers:
    *   frame timing and the frame log (§2, §12)
    *   the overlay
    *   recording from the first Serve frame
    *   writing `rec.dat` on `GameEnded`, `kEventPause` and `kEventTerminate`
    *   `Settings.stress` handling in the menu callback

    The git commit is passed in by the Makefile as a define.
*   **Why**: Goals 3 and 9.

#### 24. `src/core/game.c` (Modify)

*   **Proposed Changes**: the stress rules from §12 (bricks reappear, the bottom reflects, 3 balls at top speed, no state changes) when `Settings.stress` is set.
*   **Why**: the stress test must hold its load for 120 s.

#### 25. `tools/replay.c` (Create)

*   **Proposed Changes**: the Mac program described in §12:
    *   prints events and state
    *   warns "different code" on a commit mismatch
    *   reports the first frame where a checksum doesn't match
*   **Why**: Claude reproduces bugs without watching the screen.

#### 26. `tests/test_replay.c` (Create)

*   **Proposed Changes**:
    *   encode/decode round trip
    *   two runs of the same scripted input give identical checksums
    *   `-0.29°` and other edge values survive the `int16` conversion exactly
*   **Why**: exact replay.

**M2.5 exam.**

*   **Claude checks:**
    *   `make` passes.
    *   A recording copied from the **device** replays with `make replay` and every checksum matches. This is checked once, and the result is recorded in `CLAUDE.md`.
*   **Author checks:** in the debug version, Menu → Debug → Stress runs for 120 s, and the overlay's "dropped" counter still reads 0 (with placeholder art).

### M3: High score

#### 27. `src/core/save_format.h`, `src/core/save_format.c` (Create)

*   **Proposed Changes**:
    *   `int save_encode(int high_score, char* buf, size_t len)`
    *   `int save_decode(const char* buf, size_t len)`, which returns 0 for every problem in §11
*   **Why**: Goal 6.

#### 28. `src/platform/save.h`, `src/platform/save.c`, `src/platform/main.c` (Create, Modify)

*   **Proposed Changes**:
    *   `int save_read(void)`.
    *   `void save_write(int)`, with the checks from §11.
    *   `main.c` passes `save_read()` into `game_init`, and calls `save_write` on `GameEnded` when `new_high_score` is set.
*   **Why**: Goal 6.

#### 29. `tests/test_save_format.c` (Create)

*   **Proposed Changes**: round trip of several scores, plus every bad case returning 0.

**M3 exam.**

*   **Claude checks:** `make` passes.
*   **Author checks:**
    1.  Set a high score, then restart the Playdate. The title screen shows it.
    2.  In the Simulator, open `$PLAYDATE_SDK_PATH/Disk/Data/com.u840903.tegel/save.dat` in TextEdit, change one digit and save.
    3.  Restart the game. The high score shows 0 and the game doesn't crash.

### M4: Brick-hit feel (visual only, placeholder art)

#### 30. `src/platform/fx.h`, `src/platform/fx.c` (Create)

*   **Proposed Changes**:
    *   `void fx_init(void)` creates the particle and trail sprites.
    *   `void fx_handle(const EventList*)` and `void fx_update(const Game*)`.
    *   Effect state is held here: flash, squash and shake timers, the trail, and the particles.
    *   Implements the §10 checklist, including Reduce Flashing. In stress mode it keeps all particles active.
*   **Why**: Goal 7.

**M4 exam.**

*   **Claude checks:** `make` passes.
*   **Author checks:**
    *   every effect in the §10 checklist is visible on the device
    *   a full level plays without visible slowdown

### M5: Multiball

#### 31. `src/core/game.c`, `src/core/physics.c` (Modify)

*   **Proposed Changes**: everything in §8:
    *   capsule spawn, fall and catch
    *   `game_spawn_multiball`
    *   points at the 3-ball cap
    *   a life lost only at 0 balls
    *   the capsule removed on life lost and level clear
*   **Why**: Goal 5.

#### 32. `tests/test_game.c` (Modify)

*   **Proposed Changes**:
    *   **Splitting:**
        *   a split gives 3 balls
        *   the split balls keep the vertical minimum
        *   the highest ball splits, with the tie-break
    *   **The cap:** catching at the cap gives 100 points.
    *   **Lives:**
        *   losing 2 of 3 balls costs nothing
        *   losing the last ball costs a life
    *   **Capsule:** it is removed on life lost.

**M5 exam.**

*   **Claude checks:** `make` passes.
*   **Author checks:**
    *   catch a capsule, and three balls appear
    *   losing two of them costs no life
    *   in the debug version, Stress with all effects runs for 120 s, and the overlay's "dropped" counter reads 0

### M6: Author's art

#### 33. `Source/images/` (Create, the author supplies the files)

*   **Proposed Changes**: pure black-and-white PNGs, with no grey:

| File | Size |
|---|---|
| `paddle.png` | 48×6 |
| `paddle-squash-table-48-6.png` | 3 frames |
| `ball.png` | 7×7 |
| `brick-table-24-10.png` | 2 frames: normal, capsule brick |
| `capsule.png` | 12×6 |
| `particle-table-4-4.png` | 3 frames |
| `crank-prompt-table-64-64.png` | 4 frames |
| `scorebar.png` | 400×16 |
| `title.png` | 400×240 (YOU WIN and GAME OVER are drawn in the game: `you-win-table-400-32.png` and `game-over-table-400-32.png` banners) |
| `launcher/card.png` | 350×155 |
| `launcher/icon.png` | 32×32 |
| `launcher/launchImage.png` | 400×240 |

*   **Why**: Goal 7. Image tables follow the SDK's `name-table-W-H.png` naming.

#### 34. `src/platform/render.c`, `src/platform/fx.c`, `Source/pdxinfo` (Modify)

*   **Proposed Changes**:
    *   Load the art with `loadBitmap` and `loadBitmapTable`, using the path without suffix or extension (for example `"images/brick"`). If a file is missing, keep the placeholder and log it.
    *   `pdxinfo` gets `imagePath=images/launcher`.
*   **Why**: the art drops in without touching game logic.

**As built (M6 in progress, 2026-11-28):**

*   **Style:** minimal and flat, after the author's reference (Rymdkapsel). One tone per shape: solid white, or "grey" as an even 50% checkerboard. No texture or shading. The playfield is **black**, so all game art and text is white on black.
*   **The title** (`title.png`) is the author's illustration (`art/title-playdate.png`), the one exception to the flat style. Its source picture is `art/title-source.png`.
*   **Everything else is generated** by `tools/make_art.py` (needs Pillow): bricks (flat grey 22×8 with a 2 px gap; the capsule brick is solid white), the round ball, the rounded paddle and its squash frames, the capsule, the particles, the crank prompt, a plain score bar, the GameOver and Win screens, and the launcher images. Rerun it after changing it. `tools/art_1bit.py` converts any picture to 1 bit; `tools/art_clear_border.py` makes the black border of a 1-bit export transparent.
*   **Font:** X-Men (8×8, capitals and digits only, public domain) from idleberg/playdate-arcade-fonts, in `Source/fonts/`. All game text is in capitals with no punctuation. The debug overlay keeps its own font.
*   **Score bar:** score on the left, one small square per life in the middle, "BEST n" on the right.
*   **GameOver and Win** are full-screen art with the text centred below the picture. **Paused** shows the crank animation inside the message box.
*   Loading is in `src/platform/art.c`: a missing file is logged and the placeholder stays.

**M6 exam (version 1 done).**

*   **Claude checks:** `make` passes, and no placeholder bitmaps are in use.
*   **Author checks:**
    *   ten full games (title to GameOver or Win) on the device
    *   Stress passes
    *   no placeholder shapes remain on screen

### Verification Plan

*   **Build:** `make` and `make DEBUG=1`. Both run `make test` first, and warnings are errors on all four builds.
*   **Unit tests:** `make test`: Mac `clang`, `WARN`, `-fsanitize=address,undefined`, covering `src/core/` and `src/levels/`. It also searches `src/core/` for allocation and trig calls.
*   **Coverage:** every public function in `src/core/` is called by at least one test. Claude checks this when adding a function. It isn't measured with a tool.
*   **Replay:** `make replay REC=… [FRAME=N]` reproduces bugs from play. It is not a permanent test, because recordings expire with each code change.
*   **On device:** the author's exam at the end of each milestone. Stress: 120 s, 0 dropped frames.

--------------------------------------------------------------------------------

*Drafted with EGM*
