# Tegel

A crank-controlled brick-breaker for Playdate.

## Build

Open Terminal in this folder and type:

```
make
```

This runs the tests, then builds `Tegel.pdx`.

## Play in the Simulator

Open `Tegel.pdx` with the Playdate Simulator app:

```
open -a "/Users/u/Developer/PlaydateSDK/bin/Playdate Simulator.app" Tegel.pdx
```

## Play on the Playdate

1. Connect the Playdate to the Mac with the USB cable and unlock it.
2. In Terminal, in this folder, type `make install`. It builds the game, copies it to the Playdate and starts it.

You can also choose **Device → Upload Game to Device** in the Simulator instead.

## Debug version

Type `make DEBUG=1` instead of `make` (or `make DEBUG=1 install` for the device). The Playdate menu (Menu button) then has a **Debug** item:

- **Normal:** no overlay.
- **Overlay:** a box in the lower left with fps, play time, dropped frames, the longest frame, frame and work time, ball count, crank change and the recording length. Choosing any option other than Normal resets the counters.
- **Stress:** the performance test. Choose it, then press A on the title screen and A again to launch. Three balls bounce forever at top speed, and the bricks come back. After 120 seconds ("time 120s"), "dropped" should still read 0. Choose Normal to leave.
- **Fast start:** each new game starts at top speed.

If you switch between `make` and `make DEBUG=1`, nothing extra is needed. The two versions are built in separate folders.

## Report a bug to Claude

1. Use the debug version. Every game is recorded from the moment you press A on the title screen.
2. Play until the bug happens.
3. Lose all lives, or press the Menu button. Either one saves the recording as `rec.dat`. The next game replaces it.
4. Tell Claude what happened and roughly when. Claude copies the file:
   - **Simulator:** from `/Users/u/Developer/PlaydateSDK/Disk/Data/com.u840903.tegel/`.
   - **Device:** leave the Playdate plugged in. Claude puts it in data-disk mode and copies the file.

## High score

The best score is saved on the Playdate when a game ends with a new high score, and shown as "Best". If the save file is missing or damaged, Best starts at 0.
