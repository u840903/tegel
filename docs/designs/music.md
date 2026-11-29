# Music

**Status:** first version, written 2026-11-29 on branch `music`. Not yet heard
by the author in the game. Not yet run on the device.

## What it does

The game plays MIDI music with the Playdate's own synthesizer, no recordings.
The music follows the game:

| Screen or situation | Song | State |
|---|---|---|
| Title, Game over, Win | `truth.mid` | Normal play |
| Level 1 | `rush-point.mid` | (below) |
| Level 2 | `slay-the-evil.mid` | (below) |
| Level 3 | `mechanical-complex.mid` | (below) |

Within a level:

| Situation | State |
|---|---|
| Serve (ball on the paddle), paused, life lost | Waiting to launch |
| Play with `MUSIC_LAST_BRICKS` (6) or fewer bricks left | Last brick |
| Play with ball speed at least `MUSIC_FAST_SPEED` (4.0 px/frame) or at least `MUSIC_FAST_BALLS` (3) balls | Fast ball |
| Other Play | Normal play |
| Level clear | keeps the state it had |

Each state says which parts of the song play and which **section** (a range
of bars) loops. A change of state waits for the next bar line, so the music
never cuts mid-bar. A new level or the title switches song at once.

The system menu has a **Music** checkmark (on by default). The Debug →
Voice screen silences the music while it is open.

## Sound effects

`src/platform/sfx.c`, added so the music's level can be judged against the
game's own sounds. Synth only, on their own channel at `SFX_VOLUME`, from the
frame's events, at most one of each kind per frame:

*   **Paddle hit** (`EVENT_PADDLE_HIT`): a short square blip (C5).
*   **Brick broken** (`EVENT_BRICK_BROKEN`): a triangle ping; the highest
    broken brick of the frame picks the note, higher rows higher, from a C
    major pentatonic scale. Laser shots use it too.
*   **Explosion** (`EVENT_EXPLOSION`): a 0.35 s noise burst; it replaces the
    brick ping in that frame.

Walls, capsules and lost lives have no sound yet. The menu has no sound
effects switch (the menu already holds three items in debug builds).

## Where the music comes from

The songs and their arrangements are made in the Klang Studio
(`../klang/studio`, a browser tool): which sound each part uses, which parts
play in each state, and the sections. The Studio writes
`src/platform/music_data.h`; do not edit that file by hand. To change the
music: change it in the Studio, run `await klangDebug.exportForGame()` in the
browser console, copy the result over `src/platform/music_data.h`, and
rebuild. The MIDI files are in `Source/music/` (CC0, from an 8-bit music pack;
see `../klang/examples/music/8bit-pack/SOURCE.md`).

## How it works

`src/platform/music.c`, platform code only; the core knows nothing about
music.

*   **Start-up** (`music_init`, from `kEventInit`): one `SoundSequence` per
    song (`loadMIDIFile`), and for every part one `PDSynthInstrument` with as
    many voices as the track's polyphony, on a music `SoundChannel` at
    `MUSIC_VOLUME`. The voice keeps the default channel. Drums get a small
    built-in kit (kick: sine; snare, hats and the rest: noise), matching the
    Studio. Everything is allocated here; nothing during play.
*   **Every frame** (`music_frame`, after `speech_frame`): pick the song and
    the state from the game. A new song starts at once. A new state is applied
    `MUSIC_LEAD_FRAMES` (2) frames before the next bar line: it mutes and
    unmutes tracks (`setMuted`; notes already sounding finish), and if the
    section changes it sets the loop (`setLoops`) and jumps to the section's
    first bar (`setCurrentStep`). Applying early matters because the update
    loop sees the sequence at most once per frame: applied after the bar line,
    a note on the downbeat would already have started under the old state
    (found in the Klang Stage 0 test in the Simulator).
*   The sequence loops the current section by itself (`setLoops` with 0 =
    forever), so steady playback costs nothing per frame.

## Known limits

*   A section jump happens up to 2 frames (40 ms) before the bar line, so the
    old bar's last 40 ms are skipped.
*   The kick drum is a plain sine; the Studio's falls in pitch.
*   Tempo changes, volume changes and pitch bend in the MIDI files are not
    used (the Studio ignores them too).
*   **Device Stress, 2026-11-29 (debug build, 120 s):** 0 dropped, longest frame 23.7 ms (author's run; Music setting not stated). Not yet compared with Music off.
*   **Performance compared to Music off is not measured yet.** Synth voices use CPU in
    the audio callback. Run Debug → Stress for 120 s with Music on and with
    Music off, on the device, and compare dropped frames and the longest
    frame.
