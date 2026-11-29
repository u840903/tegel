# Tegel

A crank-controlled brick-breaker for [Playdate](https://play.date), written in C.

Turn the crank to move the paddle. Break the bricks. Catch a falling capsule and every ball on screen splits into three, up to nine balls at once.

![Gameplay](docs/images/gameplay.png)

![Title screen](docs/images/title.png)

## How to play

- **Crank:** moves the paddle. The faster you turn, the further it goes.
- **A:** starts a game and launches the ball. With Laser, A fires.
- **Dock the crank:** pauses the game. Undock it to continue.
- **Menu → Sensitivity:** how far the paddle moves per turn of the crank.
- **Sound effects:** a blip when the ball hits the paddle, a ping for each broken brick (higher rows ring higher) and a noise burst for explosions.
- **Menu → Music:** music on or off. Each level has its own song, and the music changes with the game: calm while the ball waits on the paddle, fuller when the ball is fast or there are three or more balls, sparse for the last few bricks. Changes wait for the next bar.
- **Capsules:** a white brick drops a capsule. You see what it holds only when it falls:
  - **M (multiball):** every ball splits into three. With nine balls in play, it gives 100 points instead.
  - **F (Fireball):** the paddle catches fire. Each F adds more fire (up to 3; bigger flames). The next ball to bounce off the paddle takes all of it and burns until it comes back: every brick it hits explodes with the bricks around it, and the more fire, the bigger the explosion (3×3, 5×5, then 7×7 bricks).
  - **U (Unstoppable):** the paddle keeps a charge (up to 3; chevrons rise at its ends). The next ball to bounce off the paddle smashes straight through the bricks without bouncing, until it comes back. Catching U puts out a burning paddle, and catching F replaces Unstoppable: the paddle holds one kind at a time.
  - **L (Laser):** for 10 seconds a small cannon sits at each end of the paddle, and each press of A fires a shot from every cannon, straight up. Each shot breaks the first brick it hits. Catching another L while Laser lasts adds two more cannons (up to six) and starts the 10 seconds again. At most three volleys fly at once. The cannons blink in the last second.
- **The voice:** catching a capsule makes the game say its name: MULTIBALL, FIREBALL, UNSTOPPABLE or LASER, like a pinball announcer. The voice is made by the game's own code, with no recordings.
- Losing a life clears every power-up: charges, Laser and shots in flight.
- **Three levels:** Level 1, Level 2 (Pillars) and Level 3 (Vault). Score, lives and ball speed carry over from level to level. Clear all three to win.
- **Clock:** each level has a countdown in the score bar (3:00, 3:20, 3:40). Every second left when you clear the level scores 10 points. The clock only runs while the ball is in play. At 0:00 nothing bad happens; you just get no time bonus.
- You start with 7 lives and lose one only when the last ball is gone. The best score is saved on the Playdate.

## Build

You need:

- macOS (the Makefile and install script are written for it)
- the [Playdate SDK](https://play.date/dev/) 3.1 or later, with `PLAYDATE_SDK_PATH` set to where it is installed
- the Arm GNU Toolchain (`arm-none-eabi-gcc`), for example with `brew install --cask gcc-arm-embedded`
- `clang` and `make`, which come with the Xcode command line tools

Then, in this folder:

```
make
```

This runs the tests, then builds `Tegel.pdx`.

### Play in the Simulator

```
make sim
```

This builds the game and opens it in the Playdate Simulator.

### Play on a Playdate

1. Connect the Playdate with a USB cable and unlock it.
2. Type `make install`. It builds the game, copies it to the Playdate and starts it.

You can also choose **Device → Upload Game to Device** in the Simulator.

## Debug version

`make DEBUG=1` (or `make DEBUG=1 install`) builds a version with debug tools. It shows the frame rate in the top right corner, and the Playdate menu gets a **Debug** item:

- **Normal:** no overlay.
- **Overlay:** a box in the lower left with fps, play time, dropped frames, the longest frame, frame and work time, ball count, crank change and recording length. Choosing any option other than Normal resets the counters.
- **Stress:** the performance test. Choose it, then press A on the title screen and A again to launch. Nine balls bounce forever at top speed, all 16 capsule slots keep falling (all four kinds), every ball burns and is Unstoppable, and the bricks come back. After 120 seconds, "dropped" should still read 0. Choose Normal to leave.
- **Fast start:** each new game starts at top speed.
- **Voice:** the Voice test screen replaces the game (which waits where it was). Up and down pick a row, left and right change it. **A** plays the chosen word, rendered again if a setting changed; with Word set to `?` it plays a random word without saying which, and **B** then shows which it was. Otherwise **B** plays the last word again. The values are on the screen, and each re-render also logs them as `#define` lines. Stress is silent. Choose another Debug option to leave.

`make speech-wav` writes both words with the default voice to `build/speech/` as WAV files, for listening on the Mac. They are never part of the game.

The two versions are built in separate folders, so you can switch between `make` and `make DEBUG=1` freely.

### Recording a game for debugging

The debug version records every game from the moment A is pressed on the title screen. The game logic is deterministic, so a recording replays exactly on the Mac.

1. Play until the problem happens.
2. Lose all lives, or press the Menu button. Either one saves the recording as `rec.dat`. The next game replaces it.
3. Copy it to the Mac:
   - **Simulator:** it is in `$PLAYDATE_SDK_PATH/Disk/Data/com.u840903.tegel/`.
   - **Playdate:** leave it connected and type `make fetch-rec NAME=my-bug`. This saves it as `recordings/my-bug.dat`.
4. Replay it with `make replay REC=recordings/my-bug.dat`. Add `FRAME=1234` to stop at a given frame. The replay prints what happened and checks the game state against checksums stored in the recording.

## High score

The best score is saved on the Playdate when a game ends with a new high score, and shown as "BEST". If the save file is missing or damaged, it starts at 0.

## Project layout

- `src/core/`: the game rules. Pure C with no Playdate calls, tested on the Mac (`make test`).
- `src/platform/`: everything that talks to the Playdate: drawing, input, effects, saving, debug tools.
- `src/speech/`: the voice synthesizer and the words. Plain C, tested on the Mac.
- `src/levels/`: level layouts as text grids.
- `Source/`: art, font and game metadata packed into `Tegel.pdx`.
- `tools/`: the install, replay and art scripts. `tools/make_art.py` regenerates the game art (needs Python with Pillow).
- `docs/designs/tegel.md`: the design. The voice: `docs/designs/speech.md`.

## Credits

- Font: X-Men from [playdate-arcade-fonts](https://github.com/idleberg/playdate-arcade-fonts) by idleberg, public domain (CC0).
