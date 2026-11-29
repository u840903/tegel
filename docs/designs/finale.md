# Last-brick finale: slow motion, zoom and a big explosion

*   **Author:** u840903
*   **Status:** Approved in conversation (2026-11-29); the author chose quarter speed and up to 3× zoom.
*   **Builds on:** [tegel.md](tegel.md), [powerups.md](powerups.md), [music.md](music.md), [speech.md](speech.md).

## What the player sees

When a ball or a laser shot is about to break the **last brick** of a level:

1.  The game eases into **slow motion**, down to a quarter of normal speed, and the **music slows down** with it.
2.  The **camera zooms in** (up to 3×), keeping the brick and the incoming ball in view, closer as the ball gets near.
3.  The brick breaks with a **big explosion**: a large burst of particles, an expanding shockwave ring, a strong shake, a deep boom, and a short flash. The flash and shake are skipped with Reduce Flashing, as for other effects.
4.  The game cuts straight to LEVEL CLEAR at normal size (the author's choice: no zoom out); the explosion plays out under the banner, and speed and music are back to normal.

If the ball misses after all (it can happen when another ball knocks it, or the prediction runs out), the slow motion eases back out and play goes on.

## Rules (core, tested on the Mac)

*   **The trigger.** While exactly one brick is left (and not in Stress), each Play frame the core copies the game and runs every ball and shot ahead for `FINALE_LOOKAHEAD` frames (25, half a second). If that breaks the last brick, the finale starts and remembers that brick's cell (`finale_row`, `finale_col`).
*   **Slow motion.** `Game.slow` (0 to `FINALE_SLOW`, 0.75) moves toward its target by `FINALE_SLOW / FINALE_EASE_FRAMES` each Play frame: toward `FINALE_SLOW` while the finale runs, back toward 0 otherwise. Balls, shots and capsules move `1 - slow` of their normal distance per frame. The paddle keeps full speed. The level clock and the laser time don't count while the finale runs.
*   **A miss.** If the finale runs `FINALE_MAX_FRAMES` (160) without the brick breaking, it ends and `slow` eases back to 0.
*   **The hit.** When the last brick breaks during the finale, `Game.finale_hit` is set (it starts the explosion). LEVEL CLEAR can wait `FINALE_OUT_FRAMES` longer; it is 0, so the game cuts straight to LEVEL CLEAR (the author's choice after seeing a zoom out). `game_clear_time()` gives LEVEL CLEAR's presentation time (the state time minus that delay), so the banner and tally start after it.
*   **Reset.** A new serve clears every finale field.
*   **Replays.** `slow`, `finale_frames`, `finale_row`, `finale_col` and `finale_hit` are in the checksum.

## Drawing (platform)

*   **Camera mode** runs while `slow > 0` in Play; the hit ends it at once. In it, the brick layer and the paddle sprites are hidden, and the playfield is drawn directly through a camera (centre and zoom): the remaining brick(s), the balls, shots, capsules and the particles. The paddle is not drawn in the zoom, nor in LEVEL CLEAR or YOU WIN (the author's choice). The score bar stays as it is. Only a handful of objects are on screen, so this is cheap: no full-screen scaling.
*   **The camera** keeps the last brick in the centre of the screen (the author's choice: the view may go past the playfield's edges, which show black). Its zoom follows `slow` up to `FINALE_ZOOM_MAX` (3), limited so the nearest ball (or shot) stays in view, and is smoothed each frame. The hit cuts back to normal drawing.
*   **The explosion** (`fx.c`) goes off in the centre of the playfield (the author's choice: the camera had the brick centred, and the cut to LEVEL CLEAR shows the normal view): `FX_FINALE_PARTICLES` particles thrown hard in every direction with a longer life, a shockwave ring growing over `FX_RING_FRAMES`, a shake of `FX_FINALE_SHAKE_PX` and a flash of the screen. The flash and shake are skipped with Reduce Flashing.
*   **Sound:** the music's tempo is scaled by `1 - slow` (`music.c`). A deep, long boom plays at the hit (`sfx.c`).

## Risks

| Risk | Mitigation |
|---|---|
| Frame time | Only the trigger's look-ahead runs in Play, and only while one brick is left: a copy of the game and at most 9 balls × 25 frames. Camera mode draws a handful of objects. Check on the device with the Overlay. |
| A finale that never hits | `FINALE_MAX_FRAMES` ends it; tests cover the ease back. |
| The promo take changes | The take still plays identically everywhere; check it again with `make promo-sim`. |

## Plan

1.  **F1, rules:** the core fields, the trigger, slow motion, the delay, tests.
2.  **F2, camera:** camera mode and drawing in `render.c`.
3.  **F3, explosion and sound:** `fx.c`, `sfx.c`, `music.c`.

**Author's exam (Simulator, then device):** does the slowdown start at the right moment and feel dramatic? Does the zoom keep the ball and brick in view? Is the explosion impressive enough? Does the music slow down and come back? Then a normal game with Overlay on: no dropped frames during a finale.
