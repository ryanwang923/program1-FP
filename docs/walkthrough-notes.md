# Code walkthrough — speaker notes

A suggested order for the 10-minute code walkthrough video. It follows the
grading items, so each one is clearly shown. Times are a guide.

## 0:00 – 0:40 Intro
- Show the game running in the browser (itch.io).
- "Rhythm Snake: a Snake game where the snake moves on the beat of music that
  the program synthesizes itself. C + raylib, exported to HTML5 with Emscripten."
- Tools: gcc (MSYS2), raylib 6.0, Emscripten, Git/GitHub, Claude for AI assistance.

## 0:40 – 1:40 Architecture and Functions (10 %)
- Open `src/main.c`: `main` only creates the game, runs the loop, destroys it.
  Point out the two loops: `while` on desktop, `emscripten_set_main_loop_arg`
  on the web (a browser cannot run an endless loop).
- Open `src/game.h`: the module overview comment and the `Game` struct —
  *all* state lives here.
- `game.c` → `GameUpdate` / `GameDraw`: a `switch` on `game->screen` sends each
  frame to the right module (map input, playing, paused, round end).

## 1:40 – 2:40 Pointers and dynamic memory (10 %)
- "There are no global variables." `GameCreate` allocates the `Game` with
  `malloc`, and every function takes a `Game *`.
- `map.c` → `MapCreate`: one `malloc` of `width * height` cells,
  index `y * width + x`. `MapDestroy` frees it and sets the pointer to `NULL`.
- `screens.c` → `StartGameWithSize`: old map freed, new map allocated with the
  new size, for every new game.
- `snake.c`: the body is a malloc'd **ring buffer** — a step only writes the new
  head and moves the `head` index (O(1)); `SnakeSegment` uses `%` to wrap.
- `audio.h` comment: raylib's audio callback has no user pointer, so using it
  would need a global — that is why the music is refilled by polling.

## 2:40 – 4:40 Map system (25 %)
Show each rule in code and then in the game:
1. **Size input** — `screens.c` → `ScreensUpdateMapInput` / `ConfirmMapInput`:
   digits only, each side 5..40, error messages. Demo typing 4 → error.
2. **2D grid** — `draw.c` → `DrawComputeLayout` picks a cell size that fits.
3. **rand() for food / obstacles** — `spawn.c` → `SpawnFindFreeCell`:
   `rand() % width`, `rand() % height`, fallback "k-th free cell" when the map
   is nearly full. `SpawnObstacles`: safe distance from the head, head row kept
   free, and `MapIsConnected` (breadth-first search) rejects obstacles that
   would split the map.
4. **WASD** — `gameplay.c` → `HandleDirectionInput`; `snake.c` →
   `SnakeSetDirection` ignores a 180° turn and keeps up to two turns in a
   queue (`turnQueue`), so a quick W-then-A U-turn works.
5. **Grow by one** — `SnakeStep` calls `SnakeAdvance(snake, eating)`.
6. **Collisions** — `CheckCollision` returns what would be hit: wall,
   obstacle, body. Explain the tail rule (the tail moves away, unless the
   snake is eating). Then the collision grace: `SnakeStep` sets
   `crashPending`, `UpdatePendingCrash` either moves (a safe turn arrived) or
   crashes after `COLLISION_GRACE_MS`.
7. **Win** — `ComputeLevelsToWin` and `EatFood`: 3 food per level, win after
   the last level; the snake keeps its length between levels.
8. **New game / quit** — `ScreensUpdateRoundEnd` / `ChooseMenuOption`.

## 4:40 – 6:00 Booster system (20 %)
- `booster.h` top comment explains all three.
- `gameplay.c` → `EatFood`: booster food → `BoosterRandomType()` = `rand() % 3`
  → `BoosterApply`.
- **Speed and the beat:** `OnHalfBeat` is called on every half beat; normally
  the snake steps only when `h` is even (on the beat); with Speed active it
  also steps on odd half beats → two steps per beat, still in time.
- **Size Reducer:** `SnakeShrink` just counts fewer segments (ring buffer).
- **Extra Life:** `HandleCollision` uses a life, cancels the step and sets
  `freezeUntilHalfBeat`.
- Demo tip: set `BOOSTER_FOOD_CHANCE` to 100 for the recording.

## 6:00 – 8:30 Advanced part (15 %)
- **Synthesizer** — `audio.c`: `AudioUpdate` refills the stream when a buffer
  was played; `GenerateMusic` computes samples and counts **beats**.
  `songs.c`: `SongTriggerSixteenth` plays the kick on every beat, then calls
  `NormalSongStep` / `InfiniteSongStep` / `HardcoreSongStep` (chosen by
  `audio->song`, set in `AudioMusicStart`), which read the song's note
  tables. `SongSynthSample` turns the voices into waves (sine, saw,
  triangle, square) and mixes them; `Drive` adds distortion to the boss
  song, the lo-fi song gets an electric-piano tremolo and vinyl crackle.
- **Sound effects** — `BuildSfx` builds one set per song at startup
  (`FillNormalSfx` / `FillInfiniteSfx` / `FillHardcoreSfx`);
  `AudioPlaySfx` plays the set of the current song.
- **Beat clock** — `rhythm.c` → `RhythmUpdateClock`: follows the music position
  and smooths it; falls back to a timer if the browser blocks audio.
- **Scheduler** — `gameplay.c` → `RunStepScheduler`: turns the beat clock into
  half-beat events; `STEP_LATE_GRACE_MS` lets slightly late taps still turn.
- **Judgement** — `RhythmJudge`: PERFECT / GOOD / MISS windows, one judgement
  per beat, combo multiplier.
- **Modes** — `Game.mode` (`GameMode`: Normal / Infinite / Hard Core, set by
  the mode buttons on the start screen, M, or the end menu). For the endless modes
  (`GameIsEndless`) `GameplayStartRound` sets `levelsToWin = 0` ("no target"),
  `EatFood` only wins when there is a target, and `LevelUp` skips the
  `MAX_BPM` limit; Hard Core adds `HARDCORE_BPM_PER_LEVEL` (+35) per level. `SpawnObstacleCount` caps obstacles at
  `OBSTACLE_MAX_PERCENT` so endless levels never fill the map.
- **Levels** — `LevelUp`: +14 BPM (`BPM_PER_LEVEL`), `MapClearObstacles` + `SpawnObstacles`
  with `SpawnObstacleCount(level)` (new random layout, more obstacles),
  `ThemeForLevel` in `theme.c` (a switch, not a global table) picks the
  board colors and obstacle type; `draw.c` fades the colors (`ThemeFade`)
  and pops the obstacles in (`ObstaclePopScale`).
- **Lighting** — `lighting.c` + `BuildLightMap` / `BuildGlowMap` in `draw.c`.
  Two small off-screen pictures (RenderTextures, stored in `Game.light`):
  the light map starts dark grey, gets a soft light at the head, black-ish
  shadow shapes behind objects (`LightingDrawShadow`: the edges that face
  away from the light are stretched away from it) and small lights along
  the body; it is drawn over the board with MULTIPLY blending. The glow map
  (soft spots along the body) is ADDED on top. Then the snake is drawn
  unlit, because it is the light source. `DrawPlayfield` shows the order.
- **Game feel** — `draw.c` → `StepProgress` / `PreviousCell` (smooth movement
  from the ring buffer), `DrawBodyPath` (equal-width body, one piece per
  cell), `sprites.c` (food, obstacles and `SpriteLizardHead`, all built from
  shapes), `effects.c` (particles, sparkle stars `EffectsSparkles`, shake via
  `Camera2D`), beat bar
  `DrawBeatBar`.
- **Font** — `ui_text.c`: TrueType font loaded at two sizes, stored in the
  `Game` struct (no globals).
- **Tests** — run `mingw32-make test`.

## 8:30 – 9:30 Live change (required)
1. Open `src/config.h`.
2. Change one value, e.g. `BASE_BPM` from `100.0f` to `140.0f`
   (or `FOOD_PER_LEVEL` 3 → 1 to level up on every food,
   `SPEED_BOOST_BEATS` 8 → 16, or `SIZE_REDUCER_AMOUNT` 3 → 6;
   very visible: `LIGHT_AMBIENT` 115 → 40 for a much darker arena).
3. Run `mingw32-make run` — the snake (and the music) is now faster.

## 9:30 – 10:00 AI usage
- Every file starts with an *AI disclosure* comment: what was generated and how
  it was checked.
- Checked by: small commits, warnings-free builds, automated tests, play
  testing, a timing log of the beat (0.600 s per beat at 100 BPM).

---

## Questions you should be able to answer
- *Why is the map one block and not `cells[h][w]`?* One `malloc`, one `free`,
  size known only at run time.
- *Why does `SnakeSegment` add `capacity` before `%`?* In C, `%` of a negative
  number is negative; adding `capacity` keeps the index valid.
- *Why `GetKeyPressed()` and not `IsKeyPressed()`?* A key pressed and released
  within one frame is still in the queue.
- *How does the snake stay in sync with the music?* The synthesizer counts
  beats as it generates samples; the game reads that position (minus the
  buffered delay) instead of using its own timer.
- *Why the collision grace?* A turn pressed a little after the step would
  otherwise only count on the next beat, after the snake already crashed.
- *What happens if the map is almost full when spawning?* The random guesses
  fail, so `SpawnFindFreeCell` counts the free cells and picks one with `rand()`.
