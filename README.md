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

Type `make DEBUG=1` instead of `make`. From milestone M2, the Playdate menu (Menu button) then has a **Debug** item.

If you switch between `make` and `make DEBUG=1`, nothing extra is needed. The two versions are built in separate folders.

## Report a bug to Claude

Available from milestone M2.5.

1. Use the debug version. Play until the bug happens.
2. Lose all lives, or press the Menu button. Either one saves the recording.
3. Copy `rec.dat` into this project's `recordings/` folder under a new name, such as `2026-12-01-ball-stuck.dat`:
   - **Simulator:** copy it from `/Users/u/Developer/PlaydateSDK/Disk/Data/com.u840903.tegel/`.
   - **Device:** the steps are added here once M0 confirms them.
4. Tell Claude what happened and roughly when.
