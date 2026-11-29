# TEGEL

**A crank-controlled brick-breaker for [Playdate](https://play.date), written in C.**

Turn the crank, break the bricks, and catch what falls: balls that split into nine, fireballs that blow 7×7 holes in the wall, balls that smash straight through, and stacking laser cannons. A pinball-style announcer calls every power-up, the music follows the game, and the last brick of every level breaks in slow motion.

![The last brick: slow motion, zoom, explosion, LEVEL CLEAR](docs/images/finale.gif)

| | |
|:---:|:---:|
| ![Title screen](docs/images/title.png) | ![Multiball](docs/images/multiball.png) |
| **The title** | **Multiball:** every ball splits into three, up to nine |
| ![Fireball](docs/images/fireball.png) | ![Laser](docs/images/laser.png) |
| **Fireball:** stack it for bigger explosions | **Laser:** up to six cannons |
| ![The finale](docs/images/finale.png) | ![Level clear](docs/images/level-clear.png) |
| **The last brick**, in slow motion | **LEVEL CLEAR** and the time bonus |
| ![You win](docs/images/you-win.png) | |
| **YOU WIN** | |

## Features

- **The crank is the paddle.** The faster you turn, the further it goes.
- **Four power-ups,** each announced by a voice made entirely in code (no recordings): MULTIBALL, FIREBALL, UNSTOPPABLE and LASER.
- **The last-brick finale:** when a ball is about to hit the last brick, the game drops to quarter speed, the music slows with it, the camera zooms in, and the brick goes off with a shockwave.
- **Music that follows the game:** each level has its own song, calm while the ball waits on the paddle, fuller with a fast ball or a crowd of balls, sparse for the last bricks.
- **Three levels** and a countdown clock: every second left becomes bonus points.
- **50 fps, always.** The worst case we could build (nine burning balls, six laser cannons, every capsule falling) runs a minute on the device without dropping a frame.

## How to play

- **Crank:** moves the paddle.
- **A:** starts a game and launches the ball. With Laser, A fires.
- **Dock the crank:** pauses the game. Undock it to continue.
- **Menu → Sensitivity:** how far the paddle moves per turn of the crank.
- **Menu → Music:** music on or off.
- You start with **7 lives** and lose one only when the last ball is gone.
- The score bar shows your score, your lives, the level (1/3) and the clock.

### Capsules

A white brick drops a capsule. You see what it holds only when it falls. Catch it with the paddle; a banner and the announcer tell you what you got.

- **M (Multiball):** every ball splits into three, up to nine. At nine balls it gives 100 points instead.
- **F (Fireball):** the paddle catches fire. Each F adds more fire (up to 3, bigger flames). The next ball to bounce off the paddle takes all of it and burns until it comes back: every brick it hits explodes with the bricks around it, 3×3, 5×5 or 7×7 depending on the fire.
- **U (Unstoppable):** the paddle keeps a charge (up to 3; chevrons rise at its ends). The next ball to bounce off the paddle smashes straight through the bricks without bouncing, until it comes back. The paddle holds one kind at a time: catching U puts out the fire, catching F ends Unstoppable.
- **L (Laser):** for 10 seconds the paddle carries a pair of cannons, and each press of A fires a shot from every cannon. Each shot breaks the first brick it hits. Another L while Laser lasts adds a pair (up to six cannons) and restarts the 10 seconds. The cannons blink in the last second.

Losing a life clears every power-up.

### Levels and score

- **Three levels:** Level 1, Pillars and Vault. Score, lives and ball speed carry over. Clear all three to win.
- **The clock:** each level has a countdown (3:00, 3:20, 3:40) that runs only while the ball is in play. Every second left at the end scores 10 points. At 0:00 nothing bad happens; you just get no time bonus.
- **Lives bonus:** each life left when you win scores 500.
- The best score is saved on the Playdate and shown on the title and GAME OVER screens.

## Build

You need:

- macOS (the Makefile and scripts are written for it)
- the [Playdate SDK](https://play.date/dev/) 3.1 or later, with `PLAYDATE_SDK_PATH` set to where it is installed
- the Arm GNU Toolchain (`arm-none-eabi-gcc`), for example with `brew install --cask gcc-arm-embedded`
- `clang` and `make`, which come with the Xcode command line tools

Then, in this folder:

```
make
```

This runs the tests, then builds `Tegel.pdx`.

- **Simulator:** `make sim` builds the game and opens it in the Playdate Simulator.
- **Playdate:** connect it with a USB cable, unlock it, and type `make install`. It builds the game, copies it to the Playdate and starts it. (Or choose **Device → Upload Game to Device** in the Simulator.)

## Debug version and tools

`make DEBUG=1` (or `make DEBUG=1 install`) builds a version with debug tools. It shows the frame rate in the top right corner, and the Playdate menu gets a **Debug** item:

- **Normal:** no overlay.
- **Overlay:** a box in the lower left with fps, play time, dropped frames, the longest frame, frame and work time, ball count, crank change and recording length. Choosing any option other than Normal resets the counters.
- **Stress:** the performance test, the worst case. Choose it, then press A on the title screen and A again to launch. Nine balls bounce forever at top speed, every ball burns at full fire and is Unstoppable, six laser cannons fire constantly, all 16 capsule slots keep falling, and the bricks come back. Choose Normal to leave.
- **Fast start:** each new game starts at top speed.
- **Voice:** the voice test screen. Up and down pick a row, left and right change it. **A** plays the chosen word; with Word set to `?` it plays a random word without saying which, and **B** then shows which it was. Otherwise **B** plays the last word again. Choose another Debug option to leave.

The builds live in separate folders, so you can switch between them freely. More tools:

| Command | What it does |
|---|---|
| `make bench` | Measures frame times on a USB-connected Playdate: installs a version that runs Stress by itself for a minute, copies the timings back to `bench/` and prints them, then reinstalls the normal debug build. |
| `make levelbot` | Plays every level with bots on the Mac and prints how long levels take, how many balls are lost, where the last bricks sit and how far whole games get. |
| `make PROMO=1` | Builds the promo version: it plays a staged Level 3 run by itself, made for recording video. Also `make sim PROMO=1` and `make install PROMO=1`. |
| `make promo-sim` | Ranks promo takes on the Mac; `make promo-sim TAKE=n` prints one take's timeline. |
| `make speech-wav` | Writes every word with the default voice to `build/speech/` as WAV files, for listening on the Mac. |

### Recording a game for debugging

The debug version records every game from the moment A is pressed on the title screen. The game logic is deterministic, so a recording replays exactly on the Mac.

1. Play until the problem happens.
2. Lose all lives, or press the Menu button. Either one saves the recording as `rec.dat`. The next game replaces it.
3. Copy it to the Mac:
   - **Simulator:** it is in `$PLAYDATE_SDK_PATH/Disk/Data/com.u840903.tegel/`.
   - **Playdate:** leave it connected and type `make fetch-rec NAME=my-bug`. This saves it as `recordings/my-bug.dat`.
4. Replay it with `make replay REC=recordings/my-bug.dat`. Add `FRAME=1234` to stop at a given frame. The replay prints what happened and checks the game state against checksums stored in the recording.

## Project layout

- `src/core/`: the game rules. Pure C with no Playdate calls, tested on the Mac (`make test`).
- `src/platform/`: everything that talks to the Playdate: drawing (including a small blitter for speed), input, effects, sound, music, saving, debug tools.
- `src/speech/`: the voice synthesizer and the words. Plain C, tested on the Mac.
- `src/levels/`: level layouts as text grids.
- `src/promo/`: the self-playing promo mode.
- `Source/`: art, font, music and game metadata packed into `Tegel.pdx`.
- `tools/`: install, replay, bench, art and bot scripts. `tools/make_art.py` regenerates the game art (needs Python with Pillow).
- `docs/designs/`: the designs: `tegel.md` (the game), `powerups.md`, `speech.md`, `music.md`, `finale.md`.

## Credits

- Font: X-Men from [playdate-arcade-fonts](https://github.com/idleberg/playdate-arcade-fonts) by idleberg, public domain (CC0).
- Music: songs from the "18 High Quality 8-bit Musics" pack, CC0, arranged for the Playdate synth.
