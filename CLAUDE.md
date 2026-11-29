# Tegel

A crank-controlled brick-breaker for Playdate, written in C. The author plays builds and gives feedback, and does not read or write code. Claude writes all of the code.

@CONVENTIONS.md

## Key documents

- **Design (source of truth):** [docs/designs/tegel.md](docs/designs/tegel.md), and for power-ups [docs/designs/powerups.md](docs/designs/powerups.md), and for the voice [docs/designs/speech.md](docs/designs/speech.md)
- **Decisions and background:** [docs/planning/concepts_brief.md](docs/planning/concepts_brief.md)
- **Review reports:** the `*_report.md` files in `docs/planning/` (speech: `docs/planning/speech_review_round1/` and `round2/`).
- `docs/planning/design_draft.md` is an old working copy. Don't use it.

## Current milestone

M0–M5 are done (2026-11-28). M1 result: the crank is fun, so it stays the control. High sensitivity is the default, and boost is always on. M2 result: the author played to game over and to a win on the device, and ran the Fast start top-speed test with no pass-through. M2.5 result: Stress ran 120 s on the device with 0 dropped frames, longest frame 20 ms (placeholder art). M3 result: the high score survives a restart on the device, a second save replaces the first, and a save with one changed digit gives 0 without a crash. M4 result: every effect visible, Reduce Flashing works, feel approved as is. Stress with all effects: 0 dropped, max 20.8 ms. Rendering as built: bricks are one cached screen-sized bitmap on one opaque sprite (cells redrawn only on change); particles are drawn directly after the sprites with `addDirtyRect`. 128 brick sprites plus 64 particle sprites dropped every frame on the device. M5 result: the author reported the capsule split, losing 2 of 3 balls costing no life, and the stress run all good. After M5 (author's requests): every ball splits in 3 on a catch (`MAX_BALLS` 9), any number of capsules can fall (`MAX_CAPSULES` 16, a level may have at most 16 `*` bricks), and Level 1 is easier with open shafts to get on top. Balls, trail dots and capsules are drawn directly, not as sprites: 9-ball Stress went from 350 dropped to 0 dropped, max 21 ms. With 9 balls plus all 16 capsules falling (current Stress): 0 dropped, max 21.7 ms; after merging particle dirty rects per burst, max 20.8 ms (2026-11-28). Headroom is thin: the budget is 20 ms, and a frame only counts as dropped above 25 ms. **Performance is the top priority and the game will get more intense: new moving objects are drawn directly, never as sprites.** M6 (art) is in progress: minimal flat style on a black playfield, the author's title picture, generated art from `tools/make_art.py`, X-Men font. See the "As built" notes in the design. See "Detailed Implementation Plan" in the design.

**Power-ups** ([docs/designs/powerups.md](docs/designs/powerups.md)): M7 (groundwork) is done (2026-11-29; the author approved it in the Simulator; device Stress with the new capsules not yet run): four capsule kinds (`*` multiball, `F` Fireball, `U` Unstoppable, `L` Laser) shown as letters M F U L on solid white 16×8 capsules, Level 1 with 2 of each, Stress running the normal Play step. `F`, `U` and `L` catches do nothing yet. M8 (Fireball) passed the author's Simulator exam (4/4 yes, 2026-11-29); after it, the F marks became paddle flames plus capsule banners: F capsules give the paddle up to 3 charges (the paddle burns, taller flames per charge; a pinball-style banner names every caught capsule); the next ball to bounce takes one and burns until its next paddle bounce, exploding the 3×3 block around each brick it hits (no chains, one `EVENT_EXPLOSION` with a cell mask). Split copies are plain. Stress: every ball burns. Device Stress (every ball exploding, paddle flames, banners, 120 s): 0 dropped (2026-11-29; longest frame not recorded). M8 done. M9 (Unstoppable; first called Thru, renamed by the author) is done (2026-11-29; author's exam: chevrons, banner and tunnelling seen; fire with Unstoppable not reached in play, covered by tests; Stress in the Simulator 0 dropped, device Stress not yet run): `U` capsules give up to 3 charges (chevrons rise at the paddle's ends); the ball that takes one breaks bricks without bouncing until its next paddle bounce; with fire too, every brick on its path explodes. Split copies are plain. Stress: every ball burns and is Unstoppable. After M9 (author): the paddle holds one kind of charge; catching U clears fire charges and catching F clears Unstoppable charges. M10 (Laser) is written (2026-11-29), waiting for the author's exam: an `L` catch sets `laser_frames` to 500 (a second catch restarts it); it counts down in Play frames only; in Play, A fires a pair of shots from the paddle's ends (3 px in) into the first two free of 6 slots; shots fly up 6 px/frame and break the first brick under their top end (`EVENT_BRICK_BROKEN`, no explosions), passing through balls and capsules; a new serve clears Laser and shots. Drawn in `render_overlay`: a 5×4 cannon at each paddle end (blinks in the last 50 frames) and 1×6 shots, each with its own `addDirtyRect`, no art. Stress also keeps Laser full and fires whenever 2 slots are free. Checked by Claude in the Simulator with a local scripted build (not committed): cannons, pairs of shots breaking bricks, cannons gone after 10 s; Stress with Laser 0 dropped in the Simulator. Device Stress not yet run. **M10 exam (author, on the device, `make install DEBUG=1`):** catch an `L`: do the cannons appear? Does A fire two shots that each break one brick? Do the cannons blink in the last second and disappear 10 s after the catch? After a lost life, is everything cleared? Then Debug → Stress 120 s: dropped frames and longest frame.

**Levels** (2026-11-29, not yet played by the author): Level 2 "Pillars" (84 bricks, narrow channels, capsules buried in pillar cores) and Level 3 "Vault" (98 bricks, a sealed room holding the power-ups, one shaft in) follow Level 1. Research, design reasons, bot results and the author's open questions (speed carry-over, slow endings, 3 lives): [docs/planning/level_design_notes.md](docs/planning/level_design_notes.md). Re-run `make levelbot` after any change to levels or physics. **Level clock** (author's request, 2026-11-29, not yet played): each level has a countdown (`Level.seconds`: 180/200/220) that runs in Play frames only and stops at 0 with no penalty (the author's choice); seconds left at a clear score 10 each (`TIME_BONUS_PER_SECOND`; the author's choice). Shown as M:SS in the score bar; the LEVEL CLEAR box shows the bonus for 2 s. Details: tegel.md §9 "As built".

**Speech, parked on branch `speech`** ([docs/designs/speech.md](docs/designs/speech.md), approved 2026-11-29 after two review rounds; reports in `docs/planning/speech_review_round1/` and `round2/`): the game says MULTIBALL and FIREBALL with a formant synthesizer in `src/speech/`, rendered once at start-up and played with one SDK sample player. All of M11–M13 is written on branch `speech` (commit 533a62e): synthesizer, Mac tests (834 checks pass), `make speech-wav`, the speaking rule, the player, the Debug → Voice test screen, and the document updates. Release and debug builds pass for the device and the Simulator. **Nothing has been heard in the game yet. Waiting for the author's exams:**
- **M11: passed (2026-11-29).** Blind listen on the Mac (files reshuffled as A/B by coin flip; the first phone test was spoiled by Claude): the author named both right. Announcer question: "No... sounds like a bingo announcer after doing 1000 numbers... very tired." (for M13 tuning: more energy, higher and rising pitch, faster).
- **M12, on the device (`make install DEBUG=1`):** word with the banner; tell the words apart without the banner; plays once during a multiball chain; a click when MULTIBALL switches to FIREBALL? Then Stress 120 s silent, and Stress 120 s with words (a local build where `speech_frame` skips its Stress check). Pass: no more dropped frames with words than without. If the switch clicks, write the short fade design first.
- **M13, on the device:** tune on the Voice screen; per-phoneme fixes (M, L dip) in code rounds; hidden-word test 10 per word with echo on and with Echo 0; announcer question; a normal game ≥ 120 s with Overlay: 0 dropped; start-up render time.

`main` (with M10 Laser) was merged into `speech` on 2026-11-29; `make` and `make DEBUG=1` pass on the merged branch. To resume: run the exams on branch `speech`. Commit each milestone on its own after its exam, then merge to `main`.

## SDK

- **Installed:** SDK 3.1.2 at `$PLAYDATE_SDK_PATH` (also found through `SDKRoot` in `~/.Playdate/config`).
- **Headers:** `C_API/pd_api/*.h`.
- **Manual:** `Inside Playdate with C.html`.
- **Build file:** `C_API/buildsupport/common.mk`.
- **Simulator:** `$PLAYDATE_SDK_PATH/bin/Playdate Simulator.app`.
- **Simulator data folder:** `$PLAYDATE_SDK_PATH/Disk/Data/com.u840903.tegel/`.

## Toolchain

- The device compiler is the Arm GNU Toolchain 15.3, installed through Homebrew (`gcc-arm-embedded` cask) at `/opt/homebrew/bin`. The Makefile points to it when it exists.
- The old SDK-installed gcc 9 in `/usr/local/bin` is Intel-only and doesn't run on this Mac.
- The linker warning "LOAD segment with RWX permissions" comes from the SDK's `link_map.ld` with newer binutils. It is harmless.
- The SDK's `setup.c` compiles cleanly under `WARN` on both compilers. This was checked in M0.

## Build commands

- `make` runs `make test`, then builds the Simulator and device versions and packages them into `Tegel.pdx`.
- `make DEBUG=1` does the same with the debug tools, in a separate `build-debug/` folder.
- `make test` runs the Mac unit tests with address and undefined-behaviour checks.
- `make replay REC=recordings/x.dat [FRAME=N]` replays a recording on the Mac: prints state changes, events, menu changes, checksum results and the game state at the end (or at frame N). Exit code 1 on a checksum mismatch.
- **Recordings** (debug builds): start on the Title + A frame, so replay is `game_init` with the header's high score and settings, then `game_step` per frame. Menu changes are stored with their frame. `game_new` must reset everything except the high score, or replays drift. Format: `src/core/replay_format.c`. The commit comes from the generated, git-ignored `src/platform/commit.h` ("+" means uncommitted changes under `src/`).
- `make levelbot` plays every level with bots on the Mac (300 runs each, about 1 s): time per level, balls lost, last-5-bricks time, where the last bricks sit, and how far 3-life games get. The bot never aims at bricks, so endings read slow.
- `make fetch-rec [NAME=x]` copies `rec.dat` from a USB-connected Playdate (`/Volumes/PLAYDATE/Data/com.u840903.tegel/rec.dat` in data-disk mode) to `recordings/<NAME>.dat`, then restarts the game.
- `make sim` builds, then opens the game in the Simulator (restarting it if open). `make sim DEBUG=1` opens the debug build (Debug menu, Stress).
- `make install` builds, then copies `Tegel.pdx` to a USB-connected Playdate and starts it (`tools/install.sh`: `pdutil datadisk`, copy to `/Volumes/PLAYDATE/Games/`, eject, `pdutil run`).
- `make clean` removes build output.
- `make debug` (lowercase) is `common.mk`'s unoptimised build. It is **not** the same as `make DEBUG=1`.
- **Simulator console:** `print`/`logToConsole` output shows in the Simulator's console window (Window → Console).

## Facts still to confirm on the device

- [x] `file->rename` overwrites an existing target on the device (M3: second save replaced the first, no `save.tmp` left). The save is `/Volumes/PLAYDATE/Data/com.u840903.tegel/save.dat` in data-disk mode.

- [ ] `update()` stops being called while the system menu is open. (No longer blocks anything: frame timing skips the first frame after `kEventResume`, and recording only sees frames that run.)
- [x] A device recording replays on the Mac with every checksum matching: `recordings/2026-11-28-m25-device.dat`, 4679 frames, 18/18 (2026-11-28). Device and Mac results are identical, so device recordings can be used for replay. That file was recording version 1 and was deleted once it no longer replayed (version 2 after M5: capsule slots, 9 balls, new Level 1). Record a new one when a reference is needed.
- [x] Data-disk mode works from the Mac with `pdutil <port> datadisk`; the device mounts at `/Volumes/PLAYDATE` with `Games/` at its root (confirmed 2026-11-28 by `make install`). The data folder for recordings is expected at `/Volumes/PLAYDATE/Data/com.u840903.tegel/`. Check this the first time a recording is copied.
