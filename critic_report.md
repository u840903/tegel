# Stage 7: Critic Review

* **Target:** [docs/designs/tegel.md](docs/designs/tegel.md), FeatureRange lines 1–449.
* **Reviewers:** run in parallel, each with a fresh context:
  * egm-design (feature-spec standard)
  * egm-structural (feature-spec standard)
  * egm-style
* **Context read:**
  * `concepts_brief.md`
  * the SDK 3.1.2 headers
  * `common.mk`
  * the Hello World Makefile
  * *Inside Playdate with C*
* **Date:** 2026-11-28

## Verdicts

| Reviewer | Verdict | Blockers | Major | Nit |
|---|---|---|---|---|
| Design | Strong spec. Gaps are in the debugging and measurement tools | 0 | 8 | 7 |
| Structural | Passes with revisions | 0 | 6 | 9 |
| Style | Mostly clear. Jargon and inconsistent terms for the author | 0 | 8 | 12 |

Deduplicated, this comes to **16 major** and **about 20 minor** items. Many overlap findings still open from Stage 5 (N1–N10) and Stage 6. Those IDs are listed in the "Also" column.

**SDK facts confirmed by all three reviewers:**

* All API names exist in SDK 3.1.2.
* `rename` overwrites the target.
* There is a limit of 3 menu items.
* `CLANGFLAGS = -g` with a late `+=` works.
* The Simulator rule ignores `UDEFS`.
* The FPU is single precision only.
* The arithmetic in the spec checks out: 209 sprites, 400 px width, a 120 000-byte buffer.

## 🟡 Major (deduplicated)

| ID | Finding | Lines | Raised by | Also | Recommendation |
|---|---|---|---|---|---|
| C1 | **No Risks & Mitigations section.** The standard requires one. Risks are scattered across lines 34–38, 56, 57, §14 and the NFRs. Missing: stalling the project, a device freeze losing the recording, AI drift, the stress scene still failing after the shake fix | 126–449 | Design, Structural | | Add a section with a trigger, mitigation and fallback for each risk, and fold §14 into it |
| C2 | **No answer if the crank fails the M1 go/no-go.** The brief asks for this to be decided in advance. The spec rejects the D-pad, and §14 only says "author's call". Brief D2's D-pad fallback was dropped without saying so | 89, 301, 391–395 | Design, Structural | | Write down what a no-go means: switch to the D-pad, change the design, or stop |
| C3 | **Milestones used but not defined in the spec.** M0–M6 appear from line 38 on, but are only defined in the implementation plan | 38, 43, 57, 195, 252, 446 | Design, Structural, Style | Stage 6 N5 | Short milestone table, each milestone with a one-line exit check, plus "version 1 done" |
| C4 | **Debug options exclude each other.** You can't record during Fast start (the pass-through test) or with the overlay on | 273, 277–281 | Design | Stage 5 N1, Stage 6 M10 | Always record in debug builds. Debug only picks the scene and the overlay |
| C5 | **The recording is lost** when quitting to the launcher, on lock or sleep, on a stuck state, or on a freeze | 277–278 | Design | Stage 5 N6, Stage 6 N14 | Also write on `kEventTerminate`, `kEventLock` and `kEventPause`. Say plainly that a freeze loses it. Log frame number and checksum to the console every N frames |
| C6 | **Replay drift from menu changes and code changes.** Settings are stored once, but can change mid-game. There's no code version, so an old recording's mismatch would be blamed on the platform | 54, 277, 279 | Design | Stage 6 M3 | Settings in each frame record (spare bits). Store a core version or git hash in the header. Warn before blaming the platform |
| C7 | **Stress scene not defined.** The grid empties, balls are lost, and shake isn't forced, so the 120 s load collapses | 44, 280 | Design | Stage 6 M9 | Bricks reappear, the bottom reflects, 3 balls stay at top speed, 64 particles, shake at the normal maximum rate, no state change |
| C8 | **"Frames over 20 ms" isn't defined.** Time between updates is about 20.0 ms, so noise causes failures. Work time inside `update()` leaves out the display transfer | 44, 162, 436 | Design | Stage 6 B5 | Time from `update()` start to the next start, with a miss above about 25 ms. Also record work time, with a 16 ms warning |
| C9 | **Fast paddle can jump past the ball.** 30–80 px per frame at fast cranking. Side hits undefined. The brief names this failure | 45, 199–201, 208, 210 | Design | Stage 6 B3 | Sub-step the paddle with the ball, or test against the area the paddle swept. Define what a side hit does |
| C10 | **Pass-through is checked by eye, and the allocation check covers only the core.** `formatString` allocates (pd_api_sys.h:86) and is likely to be used for the score text | 45, 57, 292 | Design | Stage 5 N5, Stage 6 M11 | Automated test: thousands of frames at top speed, check after every sub-step. Number formatting moves to the core. No `formatString` or `*printf` outside debug code. Extend the search to `src/platform/` |
| C11 | **Goal 3 still says "50 or 30 fps"** | 44 | Structural, Style | Stage 6 N3 | "Target: 50 fps (20 ms per frame)" |
| C12 | **User journey 4 points to a resolved question.** The Paused arrow is drawn only from Play | 116, 219–223 | Structural, Style, Design | Stage 5 N8 | State the behaviour directly, and what docking does in each state |
| C13 | **Goal 7 points to the brief's longer checklist,** not §10 | 48, 252–259 | Structural, Style | Stage 6 M13 | §10 becomes the only checklist and covers every element (art only for title, game over, win, capsule, score bar) |
| C14 | **Cached brick image never evaluated** as an alternative to 128 brick sprites. It's the most direct fix for the sprite-and-shake risk | 348–356, 300 | Structural, Design | | Add it to Alternatives and name it as the §14 fallback |
| C15 | **Jargon in the author-facing sections,** and no note on which sections the author can skip | 1–123, 126 | Style | Stage 6 N5 | Explain terms in plain words, or add a short glossary. Add "this section is for Claude sessions" under the Technical Plan |
| C16 | **Overclaims and inconsistent names.** "Identical results" stated as fact. "Full control". "Author" vs "owner". "AI / AI session / Claude". "Most" vs "all" of the code | 12, 36, 38, 54, 72, 279, 321, 366 | Style, Structural | | "Expected to", "direct control". Use "author" and "Claude session" throughout, and "all of the code" |

## 🟢 Nits (deduplicated)

* **Undefined decision codes:** D4, D7 and D8 aren't defined in the spec. Write "decision D8 in concepts_brief.md", or add a D column to the decisions table.
* **"Proposed solution" in the wrong place:** it sits inside The Problem and repeats the Technical Plan. Move it to the Overview.
* **"Open Questions" heading:** it mostly lists resolved decisions. Rename it "Decisions and Open Questions".
* **Goals 5 and 6** have no "Measured by" clause.
* **Level check:** it should also check the row count. A missing row compiles to an empty entry.
* **"Three targets" vs four:** the build is described as having three targets but lists four. Also, `make DEBUG=1` is a different thing from `common.mk`'s own `debug` target.
* **Inconsistent SDK path form:** `~/Developer` in one place, `/Users/u/Developer` in another.
* **Formatting:**
  * the 180-character-wide diagram
  * Pros/Cons formatted inconsistently in Alternatives
  * the §3 brick limit should say 128
* **Speed rules:** whether the speed resets on life lost or a new level. Whether split balls inherit the speed.
* **Crank change on resume:** a large `getCrankChange()` on the first frame after a pause or undock could make the paddle jump (Goal 2). Throw that frame's change away.
* **Split balls can travel almost sideways:** 60° + 20° = 80°. Apply the vertical clamp after a split as well, and store cos/sin 20° as constants.
* **Save crash safety:** the docs don't say `rename` is atomic, so write "intended to". On a `rename` failure, keep `save.tmp` and try it at start-up.
* **Paused `update()`:** the docs don't confirm that `update()` stops while the menu is open. Add this to the M0 checks.
* **SDK `setup.c` and warnings:** `-Werror` also applies to the SDK's `setup.c`. Add this to the M0 checks.
* **Wording:**
  * "Multiball lasts until balls are lost" → "extra balls stay until each falls off the bottom"
  * the boost wording
  * the corner-hit sentence
  * "±20° relative to the original's direction"
  * "hp" → "hit count"
  * "consumer"
  * "go/no-go"
  * "ghosting"
  * "Security and privacy: none"
* **Drafting history to remove:** "(fixed-step decision)", "Goal 8 was revised to match", "each is a one-line change".
* **Arithmetic:** 33.3 vs 20 ms is about 67% more time per frame, not 65%.
* **About 100 vs exactly 100 bricks.** "Level 1 therefore has" should read as a requirement, not a consequence.
* **New high score:** say what "marked" means, for example the text "New high score".
* **One phrase for the M1 crank test:** "judges it fun" vs "feels right".

## Traceability

| Raw finding | Consolidated |
|---|---|
| Design M1, Structural M1 | C1 |
| Design N5, Structural M1 (crank no-go) | C2 |
| Design M1, Structural M5, Style M3 | C3 |
| Design M2 | C4 |
| Design M3 | C5 |
| Design M4 | C6 |
| Design M5 | C7 |
| Design M6 | C8 |
| Design M7 | C9 |
| Design M8 | C10 |
| Structural M2, Style M4 | C11 |
| Structural M3, Style M6, Design N3/N5 | C12 |
| Structural M4, Style M5 | C13 |
| Structural M6, Design N7 | C14 |
| Style M1, M2 | C15 |
| Style M7, M8, Structural N7 | C16 |
| Structural N1–N9, Design N1–N4/N6, Style N1–N12 | Nits |
