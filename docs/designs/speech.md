# Tegel speech: MULTIBALL and FIREBALL

*   **Author:** u840903
*   **Status:** Approved
*   **Date:** 2026-11-29
*   **Brief:** [docs/planning/speech_brief.md](../planning/speech_brief.md)
*   **Main design:** [docs/designs/tegel.md](tegel.md); power-ups: [docs/designs/powerups.md](powerups.md)

--------------------------------------------------------------------------------

## Overview

When the paddle catches a multiball or Fireball capsule, Tegel says the name out loud, at the same moment as the banner. It sounds like a pinball machine's announcer: "MULTI-BAAALL", low and booming, with a falling pitch and an echo. The voice is clearly a machine, like early-1980s arcade speech.

The voice is made entirely by code in the game, with no recordings:

*   **A small formant synthesizer.** A buzzing tone, like vocal cords, passes through resonant filters that shape it into vowels, the same way the mouth and throat do. Noise makes the hissing consonants.
*   **Each word is data:** a hand-written list of speech sounds (phonemes) with their lengths and pitch. Adding a word later means adding data, not code.
*   **Rendered once at start-up.** At start-up the synthesizer writes each word into memory, and the Playdate's built-in sample player plays it when a capsule is caught. The game pays nothing for speech during play.

A Voice test screen in the debug build plays either word and changes the voice live. The author tunes it by ear in the Simulator, then checks it on the device.

This is the game's first sound. Sound effects and music come later.

## The Problem

*   **Big moments are silent.** A multiball or Fireball catch is the most exciting moment in the game, and today only the banner marks it. Pinball machines made "MULTIBALL!" a spoken event, and the author wants that feeling.
*   **The design ruled sound out.** The main design says version 1 has no sound (decision D7), and the power-ups design planned "a voice call-out per kind once the game has sound". This design brings in the voice only, and leaves the rest of D7 standing.
*   **Recorded speech is not wanted.** The author wants the voice made in code: no samples, no recordings, no text-to-speech service. Synthesized speech is hard to understand, so clarity is the main risk.
*   **The speaker is tiny.** The Playdate's speaker plays little below about 300–400 Hz. Low sounds like the "M" at the start of MULTIBALL can vanish, and words that sound clear on Mac speakers can blur on the device.
*   **Frame time is tight.** The busiest frame is 20.8 ms against a 20 ms budget. Speech must not add work during play.

## Goals

1.  **Both words are clear.** MULTIBALL and FIREBALL are understood from the device speaker at arm's length. Measured by a blind quiz on the Voice test screen: the screen plays a random word with no banner, and the author names it. Pass: at least 9 of 10 right for each word, on the device.
2.  **It sounds like a pinball announcer from the 80s.** Low, booming, a long falling "BAAALL", an echo, and clearly a machine. Measured by the author: "Does it sound like a pinball machine's announcer robot?" Yes or no, on the device.
3.  **It speaks at the right time.** The word starts on the same frame as the banner (within one audio buffer, about 12 ms). Measured by playing: catch an M and an F capsule, and the word comes with the banner.
4.  **Close catches don't stutter.** A catch of the word that is already playing doesn't restart it. A catch of the other word cuts over to it without a click. Unstoppable and Laser catches say nothing and cut nothing. Measured by Mac tests of the rule, and by the author listening during a multiball chain.
5.  **No cost during play.** Speech adds no work to the game's frame beyond a few calls. Measured on the device in two runs: Stress (silent) with 0 dropped frames and the longest frame no more than 0.5 ms above the last recorded value (20.8 ms); and a normal game with the debug overlay while words play, with no dropped frames.
6.  **Start-up stays quick.** Rendering both words at start-up takes under 1 second on the device. Measured with a timer in the debug build's log.
7.  **The voice can be tuned without code.** The author changes the voice on the Voice test screen with plain controls (Pitch, Speed, Echo and similar, never "F2"), hears the result at once, and the screen prints the values so Claude can store them in the code. Measured by the author tuning one word in the Simulator.
8.  **Adding a word is data only.** A new word needs only a new entry in the word list and, if needed, new phoneme entries. Measured by the Mac tests, which check every word's data (unknown phonemes, values out of range).

## Non-Goals

*   **Sound effects and music.** They come later. The audio balance (how loud speech is next to them) is set then.
*   **UNSTOPPABLE and LASER as words.** They are added later, as data. Until then those catches are silent.
*   **General text-to-speech.** There is no engine that turns any text into speech. Words are written by hand as phoneme lists.
*   **Synthesizing during play.** Words are rendered at start-up; nothing is synthesized while the game runs. (Rejected alternatives are listed later.)
*   **The SDK's own synthesizer and filters.** They don't fit (see Alternatives).
*   **Recorded or shipped audio files.** No WAV or other audio file is part of the game. A Mac-only tool that writes a word to a WAV file for quick listening is allowed; its output is never put in the game.
*   **A voice on/off option in the menu.** The Playdate's volume buttons are enough. An off switch exists only in `config.h`, for development.
*   **Speech in Stress, replays or recordings.** Stress is silent, and speech never touches the game state, so replays and recordings are unchanged.

## Open Questions

*   **Does the speaker carry the low announcer voice?** A low, booming voice and a clear "M" pull against each other on a tiny speaker. The pitch and the "M" may need to go higher than a real announcer's. Only listening on the device can tell.
*   **Does audio keep playing while the system menu is open?** If a word is cut off when the menu opens, that's acceptable. To be checked on the device.

## Critical User Journeys (CUJs)

### CUJ 1: Multiball is announced

*   **Given**: A game is in Play.
*   **When**: The paddle catches a multiball (M) capsule.
*   **Then**: On the same frame, the MULTIBALL banner starts and the voice says "MULTI-BAAALL": low, with a long falling "BAAALL" and an echo. The balls split as before. The game's frame time is unchanged.

### CUJ 2: Fireball is announced

*   **Given**: A game is in Play.
*   **When**: The paddle catches a Fireball (F) capsule.
*   **Then**: The FIREBALL banner and the word "FIRE-BAAALL" start together, and the paddle catches fire.

### CUJ 3: Catches close together

*   **Given**: The voice is saying MULTIBALL.
*   **When**: (a) another M capsule is caught; (b) an F capsule is caught; (c) a U or L capsule is caught.
*   **Then**: (a) The word plays on without restarting, while the banner restarts as today. (b) MULTIBALL fades out within a few hundredths of a second, with no click, and FIREBALL starts. (c) The voice is unaffected, and the UNSTOPPABLE or LASER banner shows as today.

### CUJ 4: Tuning the voice

*   **Given**: A debug build in the Simulator (`make sim DEBUG=1`).
*   **When**: The author picks Voice in the Debug menu, changes Pitch with the d-pad, and presses A.
*   **Then**: The game is replaced by the Voice test screen. The word is rendered again with the new pitch and plays at once. The console shows the full set of voice values in a form Claude can paste into the code. Choosing Normal in the Debug menu returns to the game.

### CUJ 5: The blind quiz

*   **Given**: The Voice test screen, on the device.
*   **When**: The author picks Quiz and presses A.
*   **Then**: A random word plays with nothing on screen saying which. The author answers with left (MULTIBALL) or right (FIREBALL). The screen shows the score, for example "9/10 M, 10/10 F".

## Technical Plan (Architecture)

Speech is a new, separate part of the game. It follows the project's existing split:

*   **`src/speech/`** is plain C with no Playdate calls, tested on the Mac. It knows how to turn a word into sound samples.
*   **`src/platform/speech.c`** connects it to the Playdate. It renders the words at start-up, plays them, and decides when to speak.
*   **The core (`src/core/`) does not change.** Speech never touches the game state, settings, recordings or the save file. Replays stay silent and no version numbers change.

```text
 start-up                                     during play (each frame)
 --------                                     ------------------------
 voice settings (config.h)                    game_step -> events
 phoneme table (src/speech)                         |
 word list     (src/speech)                         v
        |                                     fx_frame (banner, as today)
        v                                     speech_frame:
 speech_render(word, voice) ---> int16 buffer   last M/F catch this frame?
   (src/speech, plain C)          per word        rule table (§5) -> play / fade / ignore
        |                                           |
        v                                           v
 AudioSample from the buffer  ----------------> SamplePlayer A / B  ---> speaker
   (src/platform/speech.c)                      (the SDK mixes it; no game-thread work)
```

### 1. How a word becomes sound

The synthesizer is a small "formant" synthesizer of the kind used in the 1980s (Klatt's design, simplified).

*   **The source.** A buzz at the voice's pitch, like vocal cords. Its shape is set by a "Buzz" control: from a smooth sawtooth to a harsher, thinner pulse, which sounds more robotic. Noise (hiss) is the source for F, the burst of T and the breath in consonants.
*   **The filters.** The buzz passes through 3 resonant filters in a row, set to the 3 formant frequencies of the current sound. A 4th filter sits at a fixed high frequency (about 3.5 kHz) to give "presence" on the small speaker. Each filter is set by a frequency and a width, both in Hz. The hiss passes through its own filters, which put it high (F) or in a burst band (T).
*   **Glides.** Real mouths never jump between sounds. At the start of each phoneme, every value (formant frequencies and widths, loudness of buzz and hiss) glides from the previous phoneme's value to the new one over a set time. The filters are recalculated every 64 samples (about 3 ms) from the gliding values. Pitch and loudness change smoothly on every sample.
*   **Pitch melody.** Each phoneme in a word gives a target pitch as a percentage of the voice's base pitch. The pitch glides between targets. The announcer melody rises a little on "MUL", then falls slowly through a long "BAAALL".
*   **Stops (B, T).** A short silence, then the sound starts abruptly: a hard attack for B, a burst of hiss for T. Without the silence, the words lose their consonants ("MULTI-ALL").
*   **The echo.** After the word, an echo is added: the sound repeats a few times, each repeat quieter, at a set delay (about 120 ms). It is calculated into the same buffer, so it costs nothing at play time.
*   **Finishing.** The word fades in and out over 5 ms so it never clicks. Then the whole buffer is scaled so its loudest point is a little under full volume (−1 dB). Every word therefore plays at the same loudness, whatever the settings.

**Sample rate:** 22,050 samples per second, half the Playdate's output rate. The SDK converts it while playing. Speech needs nothing above 11 kHz, the tiny speaker plays little up there, and it halves the memory and the rendering time.

**Math:** the synthesizer needs `cosf` and `expf` to set up its filters. That is allowed outside `src/core/`; the no-trig rule (CONVENTIONS rule 12) applies to the core only, where results must be identical on every machine. Speech has no such need: it is not part of replays.

### 2. Data: phonemes, words and the voice

All three are plain tables, so a new word is data only:

*   **Phoneme table** (`src/speech/phonemes.c`). One row per sound, in whole numbers:
    *   name (for example `AO`, the vowel in BALL)
    *   kind: vowel, nasal (M), liquid (L, R), stop (B, T), fricative (F), or silence
    *   3 formant frequencies and 3 widths (Hz)
    *   buzz loudness and hiss loudness (percent)
    *   hiss band (Hz)
    *   normal length (ms)

    Values start from textbook measurements (Peterson & Barney 1952; Klatt 1980), then are tuned by ear. They are not copied from SAM or any other product.
*   **Word list** (`src/speech/words.c`). Each word is a list of steps. Each step names a phoneme and may override its length (ms), set a pitch target (percent of base pitch) and set a loudness (percent, for stress). A single list of word names produces the word ids, the tables and the names shown on the test screen, so they cannot get out of step.

    MULTIBALL = M · AH · L · T · IY · B · AO · L. FIREBALL = F · AY · ER · B · AO · L. "BALL" is the same in both.

*   **Voice settings** (`src/config.h`, defaults; CONVENTIONS rule 7):
    *   base pitch (Hz)
    *   speed (percent)
    *   head size (percent; moves all formants together; smaller sounds higher and more robotic)
    *   buzz shape (percent)
    *   glide time (ms)
    *   pitch fall (percent)
    *   BALL stretch (percent)
    *   hiss loudness (percent)
    *   gap before BALL (ms)
    *   echo delay (ms), echo level (percent) and echo repeats
    *   volume (percent)

    At run time these live in one `Voice` struct, which the test screen changes.

### 3. Rendering at start-up

*   `speech_init` (from `kEventInit`) renders each word once into its own fixed-size buffer.
*   The buffers are static arrays of 16-bit samples, 2.0 s each at 22,050 Hz (88 KB per word, 176 KB for both). They are never allocated. A word longer than the buffer is cut, with its fade-out applied at the cut, and the test reports it.
*   Each buffer becomes an SDK `AudioSample` once, covering the whole 2 s buffer (`newSampleFromData`, with "don't free" set, because the buffer is static). The player is told to play only the word's part (`setPlayRange`). Re-rendering on the test screen rewrites the buffer and the play range; no sample is ever freed or rebuilt.
*   Expected time: about 30–50 ms per word on the device (an estimate: about 100 processor cycles per sample). Goal 6 allows 1 s.

### 4. Playing

*   Two `SamplePlayer`s, A and B, are created at start-up. They take turns, so a new word can start on one while the other fades out.
*   Both play on the default sound channel. Music and effects later get their own channels, and the balance between them is set then.
*   **Nothing about speech runs on the game's frame except a few calls** (play, set volume, stop). The SDK mixes the sample on the audio side; its cost for one mono 22 kHz sample is expected to be well under 0.2 ms per frame.

### 5. When to speak: the rule table

*   **Mapping.** A table maps each capsule kind to a word. Multiball → MULTIBALL, Fireball → FIREBALL, Unstoppable and Laser → none.
*   **One word per frame.** `speech_frame` runs once per frame, right after `fx_frame`. It looks at this frame's catch events and keeps the **last** one with a word, the same choice the banner makes.
*   **The rule:**

| Now | M or F caught | Same word as the one playing | U or L caught |
|---|---|---|---|
| silent | speak it | – | nothing |
| a word is playing | fade the playing word out, speak the new one on the other player | ignore (the word plays on) | nothing |

*   **The fade.** The old player's volume steps down over 2 frames (`SPEECH_FADE_FRAMES`), then it stops. A short fade is enough to avoid a click when cutting in. If it still clicks on the device, the fade gets longer.
*   **Stress is silent.** `speech_frame` does nothing while `game->settings.stress` is on, the same check `fx_frame` makes.
*   **Pause and the system menu.** On `kEventPause` (the system menu opens) the word stops. Docking the crank (the game's own pause) and losing a life let the word finish: it is under 2 s.
*   **Off switch.** `SPEECH_ENABLED 0` in `config.h` renders nothing, creates no players, and makes every speech call do nothing.

### 6. The Voice test screen (debug builds only)

*   **Opening it.** It is a fifth choice in the existing Debug menu: Normal, Overlay, Stress, Fast start, **Voice**. While Voice is chosen, the game does not run: `main.c` skips reading game input, the game step, the debug tools and recording, and draws the test screen instead. Choosing anything else returns to the game where it was.
*   **The screen.** A list of controls with their values, and which word is selected:
    *   Word (MULTIBALL / FIREBALL)
    *   Preset (Announcer, Robot). A preset sets all the values below at once.
    *   Pitch, Speed, Head size, Buzz, Pitch fall, BALL stretch, Hiss, Gap before BALL, Echo, Echo delay, Volume
    *   Quiz
*   **Controls.**
    *   Up and down pick a row.
    *   Left and right change it in steps; the crank changes it in fine steps.
    *   A renders the word with the current values and plays it (stopping anything playing first).
    *   B plays it again without re-rendering.
*   **The quiz.** On the Quiz row, A plays a random word and nothing on screen shows which. Left answers MULTIBALL, right answers FIREBALL. The screen keeps a score for each word.
*   **Getting values back into the code.** After every change, the screen prints one line to the console with every voice value as whole numbers, in the same form as `config.h` (CONVENTIONS rule 3: whole numbers in logs). The author tells Claude, and Claude copies them in. Nothing is saved on the device.

### 7. A listening tool on the Mac

`make speech-wav` builds a Mac program from the same `src/speech/` code. It writes each word to a WAV file in `build/speech/`, which git ignores. It lets Claude listen while tuning phonemes, and the Mac tests use the same code. The files are never part of `Tegel.pdx`.

### 8. Frame time and memory

*   **During play:** a few SDK calls per word, plus the SDK's own mixing.
    *   Checked with Stress, which is silent: it shows that having speech built in costs nothing.
    *   Checked again with the debug overlay during a normal game while words play: no new dropped frames, and the longest frame within 0.5 ms of the Stress result.
*   **At start-up:** about 0.1 s for both words (estimate), logged in debug builds.
*   **Memory:** 176 KB of sample buffers, plus tables under 2 KB. The Playdate has 16 MB.

### 9. Risks

| Risk | Mitigation |
|---|---|
| The words aren't understood on the device | Blind quiz on the device (Goal 1). Fixes for the hard sounds are planned: a long dark L, a raised M, a loud long F, a gap before B. |
| Low announcer voice vs the tiny speaker | Pitch and head size are controls; tuning ends on the device. |
| A click when one word cuts another | Volume fade over 2 frames on two players; make it longer if needed. |
| Start-up gets slow | Measured; under 1 s allowed. Lower sample rate or shorter echo if needed. |
| Speech costs frame time | Nothing renders during play; checked with the overlay in a normal game. |
| Tuned values lost | Printed to the console after every change; Claude stores them in `config.h` and the tables. |

### 10. Documents

*   **[docs/designs/tegel.md](tegel.md):** the Overview, Non-Goals and Music alternative say "no sound". Add that the voice is now in, and point here.
*   **[docs/planning/concepts_brief.md](../planning/concepts_brief.md):** mark D7 ("no audio") as partly replaced: voice only.
*   **[docs/designs/powerups.md](powerups.md):** the banner bullet in §9 points here for the voice.
*   **CONVENTIONS.md:** rule 2 adds `newSampleFromData` and `newPlayer` to the functions called only from `*_init`; rule 12 says the no-trig rule covers `src/core/` only.
*   **CLAUDE.md:** key documents and the current milestone.
*   **README.md:** "How to play" mentions the voice. The Debug section describes the Voice screen and `make speech-wav`.

## Alternatives Considered

### The SDK's own synthesizer and filters

*   **How it would work:** one SDK synth per formant, each on its own sound channel with a band-pass filter, all playing the same buzz in step, plus a noise synth on another channel. The game would move the filters for each phoneme.
*   **Pros**: uses the SDK as it is; no synthesizer code of our own.
*   **Cons**:
    *   A filter belongs to a channel, and filters on one channel run one after another, so parallel formants need 3–4 synths and channels started in exact step.
    *   The filter's "resonance" has no documented range and is not a width in Hz, so formant widths can only be guessed.
    *   Moving the filters from the game loop changes them only every 20 ms, which gives a stepped "zipper" sound. Smoothing it needs callbacks that run on the audio side anyway.
    *   None of it can be tested on the Mac, and none of it would carry over if it failed.
*   **Reason for Rejection**: It can't give clear consonants or smooth glides without the same audio-side code as our own synthesizer, and it is harder to test. The author approved skipping it.

### Synthesizing in real time while the word plays

*   **How it would work:** our synthesizer runs in an SDK audio callback and fills the sound buffer as the word plays.
*   **Pros**: tweaks could apply mid-word; no sample buffers in memory.
*   **Cons**:
    *   An estimated 1.5–2 ms per frame while speaking, against a busiest frame of 20.8 ms already over the 20 ms budget.
    *   The callback runs on a separate audio thread in the Simulator, which needs careful rules for sharing data with the game.
    *   Stress, which is silent, would never measure its cost.
*   **Reason for Rejection**: Rendering once at start-up gives the same sound with no cost during play and no threading. The author chose it.

### SAM-style synthesis (three sine waves instead of filters)

*   **How it would work:** as the C64's SAM did, three sine waves at the formant frequencies are added together and restarted on every pitch period.
*   **Pros**: cheap, can't become unstable, and exactly the C64 sound.
*   **Cons**: less control over formant width, and generally less clear than filters.
*   **Reason for Rejection**: With rendering at start-up the cost no longer matters, and clarity is Goal 1. The "Robot" preset can still give a harsher, SAM-like sound.

### Recorded speech, or text-to-speech made outside the game

*   **Pros**: the clearest and most natural-sounding option.
*   **Cons**: not made in code; needs a voice or a service; files in the game.
*   **Reason for Rejection**: The author ruled it out: the voice must be made by the game's code.

### LPC speech (the Speak & Spell's chip)

*   **How it would work:** the TMS5100-family chips in the Speak & Spell played frames of filter values taken from analysing real recorded speech.
*   **Pros**: the authentic Speak & Spell sound.
*   **Cons**: the frames come from recordings, which the author ruled out; making them by hand is impractical.
*   **Reason for Rejection**: It depends on recorded speech.

### "Newest catch wins" for close catches

*   **How it would work:** every M or F catch restarts the voice with its word, like the banner restarts.
*   **Pros**: simplest; always matches the banner.
*   **Cons**: multiball often causes more multiball catches within a second, which gives "MUL— MUL— MULTIBALL".
*   **Reason for Rejection**: A repeat of the playing word is ignored instead. A different word still cuts in (§5).

### A lock against stutter (no new word for 0.3 s)

*   **Pros**: prevents any rapid switching.
*   **Cons**: during the lock the banner and the voice can show different kinds.
*   **Reason for Rejection**: Ignoring repeats already removes the stutter. A lock can be added later if the author hears a problem.

### A voice on/off option in the menu

*   **Pros**: players can turn the voice off.
*   **Cons**: uses one of the 3 system menu slots. Saving it would change the save format, which resets the saved high score.
*   **Reason for Rejection**: The Playdate's volume buttons are enough for now.

### Speech in Stress

*   **Pros**: Stress would measure the cost of playing speech too.
*   **Cons**: catches happen almost every frame in Stress, so it would be constant noise; the author wants it silent.
*   **Reason for Rejection**: Nothing renders during play, so the cost to measure is only the SDK mixing one sample. That is checked once in a normal game with the overlay (§8).

## Non-Functional Requirements

*   **Performance:** no synthesis during play (Goal 5); start-up rendering under 1 s on the device (Goal 6).
*   **Memory:** 176 KB of static sample buffers, allocated nowhere at run time (CONVENTIONS rule 2).
*   **Determinism:** speech is outside the game state, so replays and their checksums are unchanged.
*   **Rollback:** `SPEECH_ENABLED 0` in `config.h` removes speech completely.

## Future Improvements

*   **UNSTOPPABLE and LASER** as words, added as data.
*   **Sound effects and music**, with the volume balance between them and speech set then.
*   **More announcer lines**, for example "LEVEL CLEAR" or "GAME OVER", as data.

--------------------------------------------------------------------------------

## Detailed Implementation Plan

The work is three milestones, M11 to M13. They come before Laser (M10 in [powerups.md](powerups.md)). Each milestone ends with `make` passing, the author's exam, the document updates for that milestone, and one commit. Item numbers continue from the power-ups design, which ends at 65.

**Rules for this plan:**

*   **Paths** are relative to the project root.
*   **Constants** live in `src/config.h` (CONVENTIONS rule 7), with the names given here.
*   **What is exact here:** the module boundaries, the API, the data layout, the rule table, the rendering steps and their order, and the tests. Phoneme values, the voice defaults and the presets are starting points; they are tuned by ear and stored in the code.

**Exams.** Every milestone exam has three parts:

*   **Claude checks:** the build, the tests and the Simulator.
*   **Author checks:** questions to answer.
*   **Pass:** what must be true.

### M11: The synthesizer on the Mac

M11 builds the synthesizer as plain C, with tests and a listening tool, but doesn't touch the game. The author listens to both words on the Mac.

#### 66. `src/config.h` (Modify)

*   `SPEECH_ENABLED` 1, the off switch.
*   `SPEECH_RATE` 22050 (samples per second).
*   `SPEECH_MAX_SAMPLES` 44100 (2.0 s per word).
*   `SPEECH_CTRL_BLOCK` 64 (samples between filter updates).
*   `SPEECH_FADE_MS` 5 (fade-in and fade-out of every word).
*   `SPEECH_PEAK` 29200 (the loudest sample after scaling, about −1 dB of 32767).
*   `SPEECH_PRESENCE_HZ` 3500 and `SPEECH_PRESENCE_BW` 300 (the fixed 4th formant).
*   **Voice defaults** (the Announcer preset; starting points, tuned by ear):

| Name | Default | Test-screen range and step | What it does |
|---|---|---|---|
| `VOICE_PITCH_HZ` | 110 | 60–220, step 5 | base pitch |
| `VOICE_SPEED_PCT` | 80 | 50–150, step 5 | speaking speed; lower is slower |
| `VOICE_HEAD_PCT` | 100 | 70–130, step 5 | moves all formants together |
| `VOICE_BUZZ_PCT` | 30 | 0–100, step 10 | 0 smooth sawtooth, 100 thin robotic pulse |
| `VOICE_GLIDE_MS` | 40 | 10–100, step 5 | glide time between sounds |
| `VOICE_FALL_PCT` | 30 | 0–60, step 5 | how far the pitch falls by the end |
| `VOICE_STRETCH_PCT` | 180 | 100–300, step 10 | length of "BAAALL" |
| `VOICE_HISS_PCT` | 100 | 0–200, step 10 | loudness of F and the T burst |
| `VOICE_GAP_MS` | 40 | 0–150, step 10 | silence before "BALL" |
| `VOICE_ECHO_PCT` | 35 | 0–80, step 5 | echo loudness (each repeat this much quieter) |
| `VOICE_ECHO_MS` | 130 | 50–300, step 10 | echo delay |
| `VOICE_VOLUME_PCT` | 100 | 0–100, step 10 | volume |

#### 67. `src/speech/phonemes.h`, `src/speech/phonemes.c` (Create)

*   `typedef enum { PH_SIL, PH_M, PH_AH, PH_L, PH_T, PH_IY, PH_B, PH_AO, PH_F, PH_AY, PH_ER, PH_COUNT } PhonemeId;`
*   `typedef enum { PK_SILENCE, PK_VOWEL, PK_NASAL, PK_LIQUID, PK_STOP, PK_FRICATIVE } PhonemeKind;`
*   `Phoneme` holds whole numbers:
    *   `name`, `kind`
    *   `f1`, `f2`, `f3`, `bw1`, `bw2`, `bw3` (Hz)
    *   `voice` and `hiss` (loudness, percent)
    *   `hiss_hz` and `hiss_bw` (the hiss band, Hz)
    *   `ms` (normal length)
    *   for stops only: `closure_ms` (silence before the release)
*   `extern const Phoneme PHONEMES[PH_COUNT];`
*   **Starting values** are textbook formants for a male voice, adjusted for the small speaker:
    *   **M** is raised to an F1 of about 350 Hz.
    *   **L** is long and dark, with F3 near 2,800 Hz and a dip in loudness.
    *   **F** is loud and long, with its hiss above 2 kHz.
    *   **AY** is one sound that glides inside itself: from AH to IY over its length. It is shown as two targets, a start and an end.

#### 68. `src/speech/words.h`, `src/speech/words.c` (Create)

*   **The word list** is written once:

    ```c
    #define SPEECH_WORDS(X) X(MULTIBALL) X(FIREBALL)
    ```

    It generates `typedef enum { SPEECH_MULTIBALL, SPEECH_FIREBALL, SPEECH_WORD_COUNT } SpeechWord;` and the word names.
*   `WordStep` holds:
    *   `phoneme`
    *   `ms` (0 = the phoneme's normal length)
    *   `pitch_pct` (pitch target at the end of the step, percent of base)
    *   `level_pct` (loudness)
    *   `flags`: `STEP_STRETCH` for the "BALL" vowel and final L (scaled by `VOICE_STRETCH_PCT`), and `STEP_GAP_BEFORE` on the B of "BALL" (silence of `VOICE_GAP_MS` first).
*   `const WordStep* speech_word_steps(SpeechWord w, int* count);`
*   `const char* speech_word_name(SpeechWord w);`
*   `bool speech_word_check(const WordStep* steps, int count, const char** reason);`
    *   It rejects an unknown phoneme, a pitch outside 50–200 %, a loudness outside 0–200 %, or an empty word.
    *   It works like `level_check`, and its reason names the step.
*   **The two words:**
    *   MULTIBALL = M · AH · L · T · IY · B (gap) · AO (stretch) · L (stretch). Its pitch rises a little on AH, then falls through AO and L.
    *   FIREBALL = F · AY · ER · B (gap) · AO (stretch) · L (stretch).

#### 69. `src/speech/synth.h`, `src/speech/synth.c` (Create)

*   **`Voice`** holds one field per voice setting in item 66, as whole numbers.
    *   `void voice_default(Voice* v);` fills it from `config.h`.
    *   `void voice_preset(Voice* v, VoicePreset p);` takes `PRESET_ANNOUNCER` or `PRESET_ROBOT`:
        *   **Announcer:** the defaults.
        *   **Robot:** pitch 120, buzz 100, head 90, fall 0, echo 15.
*   **`int speech_render(SpeechWord w, const Voice* v, int16_t* out, int max, bool* cut);`** writes the word into `out` and returns the number of samples. It sets `*cut` when the word didn't fit. It never allocates. The steps, in order:
    1.  **Build the timeline.** For each step:
        *   its length = (the step's `ms`, or the phoneme's) × 100 / speed, × stretch / 100 if `STEP_STRETCH`
        *   a silence of `VOICE_GAP_MS` × 100 / speed before it, if `STEP_GAP_BEFORE`
        *   its targets: formants × head / 100, widths, voice and hiss loudness × step level, and its pitch target
    2.  **Generate, sample by sample:**
        *   **Glides.** At each step start, every target glides linearly from the previous step's value over `VOICE_GLIDE_MS` (or the whole step, if it is shorter).
        *   **Filters.** Every `SPEECH_CTRL_BLOCK` samples, the 3 formant filters are recalculated from the gliding frequencies and widths. Each is a two-pole resonator:
            *   C = −e^(−2π·BW/fs)
            *   B = 2·e^(−π·BW/fs)·cos(2π·F/fs)
            *   A = 1 − B − C
            *   output = A·in + B·previous + C·the one before
        *   **Frequency limits.** Widths are at least 40 Hz, and frequencies at most 0.45 × `SPEECH_RATE`.
        *   **Pitch** glides between step targets, times a fall from 100 % at the start to (100 − `VOICE_FALL_PCT`) % at the end.
        *   **Buzz:** a sawtooth at the pitch, mixed with a narrow pulse by `VOICE_BUZZ_PCT`.
        *   **Voiced path:** buzz × voice loudness → F1 → F2 → F3 → the fixed presence filter.
        *   **Hiss:** white noise from the synthesizer's own fixed-seed generator (xorshift) × hiss loudness × `VOICE_HISS_PCT` → one resonator at the phoneme's hiss band. It is added to the voiced path.
        *   **Stops.** For the first `closure_ms`, both buzz and hiss are 0. Then:
            *   **B:** the voice rises to full in 20 ms.
            *   **T:** a 15 ms burst of hiss.
        *   **Silence** means both are 0.
    3.  **Echo.** The buffer continues for 3 × `VOICE_ECHO_MS` after the word, then for each sample, `out[i] += out[i − delay] × VOICE_ECHO_PCT / 100` (each repeat is quieter). With echo 0 there is no tail.
    4.  **Fade** the first and last `SPEECH_FADE_MS`.
    5.  **Scale** so the loudest sample is `SPEECH_PEAK` × `VOICE_VOLUME_PCT` / 100. Clamp every value to the int16 range before converting it.
*   **Determinism.** The same word and voice always give exactly the same samples, because the noise has a fixed seed.
*   **Math.** It uses `cosf` and `expf`, and `float` only. Constants like π are written as `3.14159265f`; `M_PI` is a double and `-Wdouble-promotion` rejects it.

#### 70. `tools/speech_wav.c`, `Makefile` (Create, Modify)

*   **`tools/speech_wav.c`** renders every word with the default voice, and with each preset, into `build/speech/<word>-<preset>.wav`. It writes a 16-bit mono WAV at `SPEECH_RATE`. It is a Mac-only tool; `build/` is already ignored by git.
*   **`Makefile`:**
    *   `TEST_SRC` adds `src/speech/*.c`.
    *   A new `speech-wav` target builds and runs the tool (with the Mac warning flags).
    *   The device and Simulator builds already include `src/speech/*.c` through `SRC = $(wildcard src/*/*.c)`.

#### 71. `tests/test_speech.c`, `tests/test_main.c` (Create, Modify)

*   **Word data:** every word passes `speech_word_check`. A made-up bad word, with an unknown phoneme or a pitch of 500 %, fails with a reason.
*   **Same output:** rendering the same word twice gives identical samples.
*   **Length:** each word's length matches its timeline plus the echo tail, to the sample. Both words fit in `SPEECH_MAX_SAMPLES` with the defaults and with every preset.
*   **Loudness:**
    *   the peak equals `SPEECH_PEAK` (± 1) at volume 100
    *   the average loudness (RMS) is above a floor, so the word isn't near-silent
    *   volume 0 gives all zeros
*   **Fades:** the first and last samples are within ± 200 of zero.
*   **Extremes:** every voice setting at its test-screen minimum and maximum, one at a time, renders without a cut and within the int16 range. UBSan catches any out-of-range conversion.
*   **A cut:** a buffer that is too small sets `cut`, and the word still ends with the fade.
*   `test_main.c` calls `test_speech()`.

#### 72. `CONVENTIONS.md` (Modify)

*   **Rule 12:** "No trig in `src/core/`" stays, with a note: `src/speech/` may use `cosf` and `expf`, because speech is not part of replays.
*   **New rule 15:** "`src/speech/` is plain C, like the core: no `pd_api.h` and no `TEGEL_DEBUG`. It never allocates."

**M11 exam.**

*   **Claude checks:** `make` passes. `make speech-wav` writes the WAV files, and Claude plays them to the author on the Mac.
*   **Author checks (on the Mac):**
    *   Can you hear "MULTIBALL" and "FIREBALL" in the Announcer version?
    *   Does it sound like a pinball announcer robot?
    *   Which preset do you like best?
*   **Pass:** both words are recognizable. Tuning continues in M13.

### M12: The voice in the game

#### 73. `src/platform/speech.h`, `src/platform/speech.c` (Create)

*   **The API:**
    *   `void speech_init(void);`
    *   `void speech_frame(const Game* game, const EventList* events);`
    *   `void speech_say(SpeechWord w);`
    *   `void speech_stop(void);`
    *   `bool speech_is_playing(void);`
    *   `void speech_set_voice(const Voice* v);` (debug: re-renders both words)
*   **`speech_init`:**
    *   Renders both words with `voice_default` into static buffers (`int16_t buffers[SPEECH_WORD_COUNT][SPEECH_MAX_SAMPLES]`).
    *   Makes one `AudioSample` per word with `newSampleFromData` over the whole buffer (16-bit mono, `SPEECH_RATE`, `SPEECH_MAX_SAMPLES` long, don't free), and creates players A and B. Before each play, the player gets the sample and `setPlayRange(0, word length)`.
    *   In debug builds it logs the render time in microseconds and any cut.
    *   With `SPEECH_ENABLED` 0 it does nothing, and every other call returns at once.
*   **The capsule-to-word table:** multiball → MULTIBALL, fire → FIREBALL, Unstoppable and Laser → none.
*   **`speech_frame`:**
    *   Returns at once if `game->settings.stress` is on.
    *   Otherwise it takes the last `EVENT_CAPSULE_CAUGHT` this frame whose kind has a word, and applies the rule table in §5.
    *   It keeps which word is playing on which player, and steps the fade: the old player's volume goes 1 → 0.5 → 0 over `SPEECH_FADE_FRAMES` (2), then it stops.
*   **`speech_say`** applies the same rule table: a repeat is ignored, and a different word fades the old one out on its player and starts on the other.
*   **`speech_stop`** stops both players at once.
*   **`speech_is_playing`** asks the players (`isPlaying`).
*   **`speech_set_voice`:**
    *   stops both players
    *   re-renders both words into the same buffers and stores their new lengths

    It is called only from the Voice screen, never during play. It allocates nothing: the samples made at start-up cover the whole buffers.

#### 74. `src/config.h` (Modify)

*   `SPEECH_FADE_FRAMES` 2.

#### 75. `src/platform/main.c` (Modify)

*   `kEventInit`: `speech_init()` after `fx_init()`.
*   `kEventPause`: `speech_stop()`.
*   `update`: `speech_frame(&game, &events)` right after `fx_frame`.

#### 76. Tests (Modify)

*   No Mac test can play sound. The rule table is written as a small pure function in `src/speech/words.c` (`speech_decide(playing_word, new_word) → ignore | start | cut_in`, declared in `words.h`; "nothing playing" and "no word" are `SPEECH_NONE`), and `tests/test_speech.c` checks each cell of the table in §5.

**M12 exam.**

*   **Claude checks:** `make` passes. In the Simulator, catching an M and an F capsule speaks the word with the banner.
*   **Author checks (Simulator):**
    *   Does the word start with the banner?
    *   During a multiball chain, does it play without "MUL— MUL—"?
    *   An F catch during MULTIBALL: does it switch to FIREBALL without a click?
    *   Is Stress silent?
*   **Pass:** all yes.

### M13: The Voice test screen, tuning and the device check

#### 77. `src/platform/voicetest.h`, `src/platform/voicetest.c` (Create)

*   **The API** exists in debug builds only; release builds get empty stubs, as in `debug.h`:
    *   `void voicetest_init(LCDFont* font);`
    *   `bool voicetest_active(void);`
    *   `void voicetest_set_active(bool on);`
    *   `void voicetest_frame(void);`
*   **The screen.** It draws its own screen each frame:
    *   It clears to black and draws white text with the game font, one row per control from §6 with its value, and a marker on the selected row.
    *   It doesn't use sprites. When it closes, it marks the whole screen dirty so the game's sprites are drawn again.
*   **Input.** It reads the buttons itself (`getButtonState`) and the crank (`getCrankChange`): one step per 15° of the crank.
*   **The controls:**
    *   **Word**, **Preset**, then the settings in the order of item 66's table, then **Quiz**.
    *   Changing a value marks the voice changed. A calls `speech_set_voice` if it changed, then `speech_say` for the selected word.
*   **Printing.** After every change, one line goes to the console with every value in `#define` form, for example `VOICE_PITCH_HZ 115, VOICE_SPEED_PCT 80, …`.
*   **The quiz.** The word is picked at random by the screen's own small random generator (xorshift, seeded from the clock when the screen opens). The score for each word is shown on the Quiz row.

#### 78. `src/platform/menu.c` (Modify)

*   The Debug options become Normal, Overlay, Stress, Fast start, **Voice** (5 options).
*   Voice calls `voicetest_set_active(true)`; every other option calls `voicetest_set_active(false)`.
*   Voice doesn't change `Settings`, so recordings are unchanged.

#### 79. `src/platform/main.c` (Modify)

*   `kEventInit`: `voicetest_init(font)`.
*   `update`: if `voicetest_active()`, run `debug_frame_start`, `voicetest_frame` and `debug_frame_end`, and skip input, the game step, recording, effects, speech triggers and `render_sync`. The game stays exactly where it was.

#### 80. Documents (Modify)

The updates listed in §10:

*   `tegel.md`, `concepts_brief.md` (D7) and `powerups.md`
*   `CLAUDE.md`: key documents and the milestone
*   `README.md`: the voice, the Voice screen and `make speech-wav`

**M13 exam.**

*   **Claude checks:** `make` passes. The Voice screen opens in the Simulator, changes a value, plays, and prints the values.
*   **Author checks:**
    *   **In the Simulator:** tune the voice until you like it, then send Claude the printed line. Claude stores it as the defaults.
    *   **On the device** (`make install DEBUG=1`):
        *   the blind quiz, 10 rounds per word
        *   "Does it sound like a pinball announcer robot?"
        *   Stress for 120 s: dropped frames and the longest frame
        *   a normal game with the overlay, catching M and F capsules: any dropped frames?
        *   the start-up render time in the log
*   **Pass:**
    *   at least 9 of 10 per word in the quiz
    *   yes to the style question
    *   Stress at 0 dropped, with the longest frame no more than 0.5 ms above 20.8 ms
    *   no dropped frames while words play
    *   start-up rendering under 1 s


--------------------------------------------------------------------------------

*Drafted with EGM*
