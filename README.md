**tegel** [ˈteːɡɛl] *noun* (Swedish): brick; roof tile.

<hr />

Crank-controlled brick-breaker for Playdate, written in C

<p align="center">
  <img src="docs/images/device-title.png" alt="The title screen on a Playdate" width="49%">
  <img src="docs/images/device-play.png" alt="The Vault, ready to serve" width="49%">
</p>

Turn the crank, break the bricks, and catch what falls: balls that split into nine, fireballs that blow 7×7 holes in the wall, balls that smash straight through, and stacking laser cannons. A pinball-style announcer calls every power-up, the music follows the game, and the last brick of every level breaks in slow motion.

- **A voice made in code.** The announcer is a speech synthesizer written for the game, with no recordings ([src/speech](src/speech)).
- **No dropped frames under stress.** The worst case we could build (nine burning balls, six laser cannons, every capsule falling) ran 3,000 frames on the device with 0 frames over 25 ms ([bench log](bench/2026-11-29-2009.txt)).

## Install

There is no release build yet, so you build it yourself. You need:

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

## Features

- The crank is the paddle: the faster you turn, the further it goes.
- Four power-ups, each announced by name: MULTIBALL, FIREBALL, UNSTOPPABLE and LASER.
- The last-brick finale: when a ball is about to hit the last brick, the game drops to quarter speed, the music slows with it, the camera zooms in, and the brick goes off with a shockwave.
- Music that follows the game: each level has its own song, calm while the ball waits on the paddle, fuller with a fast ball or a crowd of balls, sparse for the last bricks.
- Three levels and a countdown clock: every second left becomes bonus points.

## Development

There is no CI. The Makefile has the checks:

```
make test        # Mac unit tests (make also runs them before every build)
make DEBUG=1     # debug version, in a separate build folder
make bench       # frame times on a USB-connected Playdate, written to bench/
```

The debug version shows the frame rate in the top right corner, and the Playdate menu gets a **Debug** item:

- **Normal:** no overlay.
- **Overlay:** fps, play time, dropped frames, longest frame, frame and work time, ball count, crank change and recording length. Choosing any option other than Normal resets the counters.
- **Stress:** the performance test: nine burning, unstoppable balls at top speed, six laser cannons, all 16 capsules falling. Press A twice on the title screen to launch; choose Normal to leave.
- **Fast start:** each new game starts at top speed.
- **Voice:** the voice test screen: up and down pick a row, left and right change it, A plays the word, B plays it again or reveals a random one.

More tools:

| Command | What it does |
|---|---|
| `make levelbot` | Plays every level with bots on the Mac and prints how long levels take, how many balls are lost, where the last bricks sit and how far whole games get. |
| `make PROMO=1` | Builds the promo version: it plays a staged Level 3 run by itself, made for recording video. Also `make sim PROMO=1` and `make install PROMO=1`. |
| `make promo-sim` | Ranks promo takes on the Mac; `make promo-sim TAKE=n` prints one take's timeline. |
| `make speech-wav` | Writes every word with the default voice to `build/speech/` as WAV files, for listening on the Mac. |
| `make fetch-rec NAME=x`, `make replay REC=recordings/x.dat` | Copy a recorded game from the Playdate, and replay it on the Mac. The debug version records every game; the steps for reporting a bug are in [the design](docs/designs/tegel.md). |

## Credits

- Font: X-Men from [playdate-arcade-fonts](https://github.com/idleberg/playdate-arcade-fonts) by idleberg, public domain (CC0).
- Music: songs from the "18 High Quality 8-bit Musics" pack, CC0, arranged for the Playdate synth.

## License

MIT. See [LICENSE](LICENSE).
