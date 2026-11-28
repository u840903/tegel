# Tegel

A crank-controlled brick-breaker for Playdate, written in C. The author plays builds and gives feedback, and does not read or write code. Claude writes all of the code.

@CONVENTIONS.md

## Key documents

- **Design (source of truth):** [docs/designs/tegel.md](docs/designs/tegel.md)
- **Decisions and background:** [concepts_brief.md](concepts_brief.md)
- **Review reports:** the `*_report.md` files in the project root.
- `design_draft.md` is an old working copy. Don't use it.

## Current milestone

M0, M1 and M2 are done (2026-11-28). M1 result: the crank is fun, so it stays the control. High sensitivity is the default, and boost is always on. M2 result: the author played to game over and to a win on the device, and ran the Fast start top-speed test with no pass-through. Next is **M2.5: debug tools**. See "Detailed Implementation Plan" in the design.

## SDK

- **Installed:** SDK 3.1.2 at `/Users/u/Developer/PlaydateSDK`, found through `SDKRoot` in `~/.Playdate/config`.
- **Headers:** `C_API/pd_api/*.h`.
- **Manual:** `Inside Playdate with C.html`.
- **Build file:** `C_API/buildsupport/common.mk`.
- **Simulator:** `/Users/u/Developer/PlaydateSDK/bin/Playdate Simulator.app`.
- **Simulator data folder:** `/Users/u/Developer/PlaydateSDK/Disk/Data/com.u840903.tegel/`.

## Toolchain

- The device compiler is the Arm GNU Toolchain 15.3, installed through Homebrew (`gcc-arm-embedded` cask) at `/opt/homebrew/bin`. The Makefile points to it when it exists.
- The old SDK-installed gcc 9 in `/usr/local/bin` is Intel-only and doesn't run on this Mac.
- The linker warning "LOAD segment with RWX permissions" comes from the SDK's `link_map.ld` with newer binutils. It is harmless.
- The SDK's `setup.c` compiles cleanly under `WARN` on both compilers. This was checked in M0.

## Build commands

- `make` runs `make test`, then builds the Simulator and device versions and packages them into `Tegel.pdx`.
- `make DEBUG=1` does the same with the debug tools, in a separate `build-debug/` folder.
- `make test` runs the Mac unit tests with address and undefined-behaviour checks.
- `make replay REC=recordings/x.dat [FRAME=N]` replays a recording on the Mac. It is available from M2.5.
- `make install` builds, then copies `Tegel.pdx` to a USB-connected Playdate and starts it (`tools/install.sh`: `pdutil datadisk`, copy to `/Volumes/PLAYDATE/Games/`, eject, `pdutil run`).
- `make clean` removes build output.
- `make debug` (lowercase) is `common.mk`'s unoptimised build. It is **not** the same as `make DEBUG=1`.
- **Simulator console:** `print`/`logToConsole` output shows in the Simulator's console window (Window → Console).

## Facts still to confirm on the device

- [ ] `update()` stops being called while the system menu is open.
- [x] Data-disk mode works from the Mac with `pdutil <port> datadisk`; the device mounts at `/Volumes/PLAYDATE` with `Games/` at its root (confirmed 2026-11-28 by `make install`). The data folder for recordings is expected at `/Volumes/PLAYDATE/Data/com.u840903.tegel/`. Check this the first time a recording is copied.
