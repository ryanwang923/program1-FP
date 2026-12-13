# Rhythm Snake

**Snake that moves to the beat.** The music is synthesized live by the game, the
snake takes one step on every beat, and every W/A/S/D press is judged
*PERFECT / GOOD / MISS* against the beat. Stay on the beat to build a combo and
multiply your score — while the tempo rises level by level.

Written in C with [raylib](https://www.raylib.com/), playable in the browser
(HTML5 / WebAssembly via Emscripten).

> NCKU Program Design (I) 115-1 — Final Project (solo).

## Links

| | |
|---|---|
| Play on itch.io | TBD |
| Code walkthrough video | TBD |
| 1-minute showcase video | TBD |

## How to play

1. Click **Click to start** (browsers need a click before they play sound).
2. On the start screen, **choose a mode** (click a mode button, or press
   **M**; moving the mouse over a mode shows what is special about it), type
   the map **width** and **height** (5 – 40 each) and press **START** or
   **ENTER**.
3. After the count-in (*READY, 3, 2, 1, GO!*) the snake moves one cell per beat.
4. Steer with **W A S D**. Every press is also a **tap**: press on the kick drum
   for PERFECT / GOOD and a growing combo. Turning always works — timing only
   changes your score.
5. Eat **apples** to grow. Eat the **golden gem** for a random booster.
6. Every **3 food clears a level**: the music (and the snake) gets faster,
   the board gets a new look (Stone Garden, Canyon, Frozen Lake, Autumn
   Forest, Volcano) and the obstacles are placed again - more of them. The
   snake keeps its length. Clear all levels (5 on normal maps) to
   **win**. Hitting a wall, an obstacle or yourself ends the game, unless you
   hold an extra life.
7. Afterwards choose **New Game**, **Infinite Version**, **Hard Core** or
   **Quit**.

**Infinite Version:** the same game without a last level. Every 3 food is
still a new level, and the music keeps getting faster with no upper limit
(+14 BPM per level). Its song is a catchy pop tune whose beat is easy to
hear, with matching marimba sound effects. It ends only when you crash.

**Hard Core:** like the Infinite Version (no last level), but every level
is **+35 BPM** (`HARDCORE_BPM_PER_LEVEL`): 100 → 135 → 170 → 205 → ...
Every point is worth **x1.5** (`HARDCORE_SCORE_MULTIPLIER`, rounded to a
whole number); this is shown in the mode description and the guide. Its song is
boss-battle music with matching hard-hitting sound effects, and the round
opens with a boss-fight style *"Good luck, Challenger!"* banner.

Choose a mode on the start screen or in the end menu.

**Pause (ESC or P):** a pause panel with **Resume**, **Restart** (same map
and mode) and **Main Menu**, usable with the mouse or the keyboard.

### Controls

| Key | Action |
|---|---|
| W / A / S / D | Turn up / left / down / right (and tap the beat) |
| Mouse | Click mode buttons, fields, START, pause and end-menu buttons |
| P or ESC | Pause / resume |
| R / Q (paused) | Restart the round / back to the main menu |
| `[` / `]` | Audio offset −/+ 10 ms (title and pause screens) |
| M (start screen) | Cycle the mode: Normal / Infinite Version / Hard Core |
| W / S + ENTER | Choose in the pause and end menus (end menu shortcuts: N / I / H / Q) |
| F3 | Show timing diagnostics |

## Features

### Map system
- Map **width and length are entered in-game** (no console in the browser);
  each must be at least 5 (and at most 40 so it fits the window). Invalid
  input shows an error message.
- The map is a 2D grid **allocated with `malloc`** as one block
  (`cells[y * width + x]`) and freed / reallocated for every new game size.
- **Food and obstacles are placed with `rand()`** inside the map. Obstacles
  are never placed near the snake's head or in its starting row, and each one
  is checked with a breadth-first search so it never cuts the map into
  unreachable parts.
- Movement with **W A S D**; a 180° reversal is ignored.
- The snake grows **one segment per food**.
- Hitting a **wall, an obstacle or itself ends the game** (unless an Extra Life
  is available).
- **Win condition:** clear `LEVELS_TO_WIN` (5) levels of 3 food each. Small
  maps need fewer levels, so the snake never has to fill more than a quarter
  of the map: 5 × 5 → 2 levels (6 food), 10 × 10 → 5 levels (15 food).
- After a round: **New Game** (back to the map size screen), **Infinite
  Version** / **Hard Core** (same, in an endless mode) or **Quit**
  (closes the window; on the web a goodbye screen is shown).

### Booster system
30 % of all food is booster food. Eating it gives one booster whose **type is
chosen with `rand() % 3`**:

| Booster | Effect |
|---|---|
| **Speed** | For 8 beats the snake takes **two steps per beat** — one on the beat and one exactly on the half beat. The music does not change, so the snake simply moves on 8th notes. Extra gold notes appear on the beat bar. |
| **Size Reducer** | Removes 3 segments from the tail (never shorter than 2). |
| **Extra Life** | +1 life (max 3, shown as hearts). A collision uses a life instead of ending the game; the step is cancelled and the snake blinks for 2 beats so you can turn away. |

### Advanced part
- **Rhythm mechanic:** the snake is driven by the music clock, not a timer.
  Taps are judged in a ±60 ms (PERFECT) / ±130 ms (GOOD) window; only the first
  tap per beat counts. Combo gives ×2 / ×3 / ×4 score multipliers.
- **Real-time music synthesizer** (no audio files): drums, bass, chords and
  melody generated sample by sample (`songs.c`). One original 8-bar song
  per mode, each with its own mood:
  - **Normal — relaxing lo-fi** (Fmaj7–Em7–Dm7–Cmaj7): soft kick, jazzy
    electric-piano chords with a slow tremolo, warm sine bass, quiet rim
    clicks, a music-box melody with lots of space, and faint vinyl crackle.
  - **Infinite Version — catchy pop with a beat you can hear** (G–D–Em–C):
    loud kick on every beat, clap on 2 and 4, one crisp hi-hat exactly
    between the beats ("boom – tss – clap – tss"), an octave bass bouncing
    on every 8th note, off-beat piano chords and a bright synth melody.
  - **Hard Core — boss battle** (Dm–Bb–Eb–A): a distorted bass chugging on
    every 16th note, heavy distorted power-chord stabs, a slow menacing lead,
    big snare, double kicks, an impact every 4 bars and a snare roll before
    the loop. The Eb (a half step above D) and the C# of A major give the
    dark, threatening sound.

  In every song the kick is exactly on every beat (the tap cue). The music
  counts time in beats, so tempo changes are seamless.
- **Level system:** every 3 food → next level: +14 BPM (faster snake, up to
  160 BPM; no limit in the Infinite Version; +35 BPM in Hard Core), a new theme (board colors and obstacle type: stones, boulders,
  ice crystals, trees, lava rocks) and a new obstacle layout chosen with
  `rand()`, with more obstacles each level (`OBSTACLE_GROWTH_PERCENT`, never
  more than `OBSTACLE_MAX_PERCENT` = 20 % of the map). The
  snake keeps its length.
- **Fair collisions:** when the next step would crash, the snake waits up to
  150 ms (`COLLISION_GRACE_MS`) for a saving turn. Two quick turns are both
  remembered (turn queue). After a crash the hit cell is marked in red and the
  cause is shown.
- **Synthesized sound effects** for eating (a "twinkle" chime with the
  stars), boosters, level-up, lost lives, crashes and winning. PERFECT and
  GOOD taps get a short, low percussion tick (clave / wooden knock), like a
  rhythm game. Every mode has its own effect set that matches its song:
  marimba notes in G major for the Infinite Version, hard clicks and
  square-wave stabs in D minor for Hard Core.
- **Glowing snake and dynamic lighting:** the snake is the only light in a
  dark arena. Its equal-width body glows (warm orange, cyan during Speed),
  the board around it is lit, and every obstacle and fruit casts a soft
  shadow away from the head. Food glows a little so it can be found in the
  dark.
- **Bearded-dragon head** (an original drawing made from shapes): orange face,
  beard spikes on the side that joins the body, blinking eyes, and a big
  oval mouth. Every mouth movement is animated: a small chew on each
  beat, a big bite after eating, and a slow "oops" opening after a crash.
- **How-to-play guide** on the start screen and the game-over screen: pictures of the apple, the gem
  and an obstacle with what each does, the three boosters and the rhythm
  rules (numbers are read from `config.h`, so they stay correct).
- **Sparkles:** twinkling yellow stars pop up around the head, only when
  food is eaten.
- **Game feel:** smooth (eased) movement between cells; shiny apples,
  spinning gems and five kinds of obstacles (all drawn in code); particle
  bursts, screen shake, flashing board frame; a readable TrueType font.
- **Rhythm-game beat bar:** glowing diamond notes slide in from both sides
  and meet a pulsing ring exactly on the beat (bigger green notes mark the
  first beat of each bar; gold half-beat notes while Speed is on). The GOOD
  and PERFECT timing windows are drawn to scale around the ring, a ring
  bursts out on every beat, and each tap flashes in its judgement colour.
- **Audio calibration** (`[` / `]`) for speaker / browser delay.
- **High score** saved to a file (desktop) or `localStorage` (web).
- **Pause menu**, count-in, judgement / booster / level-up banners.
- **Automated tests** for the game rules (`mingw32-make test`).

## Build and run

### Desktop (Windows)
Requirements: [MSYS2](https://www.msys2.org/) UCRT64 with gcc and raylib:
```powershell
C:\msys64\usr\bin\pacman.exe -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-raylib
```
Then, in the project folder (with `C:\msys64\ucrt64\bin` on `PATH`):
```powershell
mingw32-make run
```

### Web (HTML5)
Requirements: [emsdk](https://emscripten.org/docs/getting_started/downloads.html)
in `C:\emsdk`, and raylib built for the web (`libraylib.web.a`):
```powershell
git clone --depth 1 --branch 6.0 https://github.com/raysan5/raylib.git C:\raylib-src
cd C:\raylib-src\src
mingw32-make PLATFORM=PLATFORM_WEB EMSDK_PATH=C:/emsdk
```
Then, in the project folder:
```powershell
.\build_web.ps1 -Serve     # build and open http://localhost:8080
.\build_web.ps1 -Zip       # build and create build\rhythm_snake_web.zip for itch.io
```

### Tests
```powershell
mingw32-make test
```
Checks the snake ring buffer, reversal rule, self-collision tail rule, food
placement, map connectivity, obstacle placement, judgement windows, combo
multiplier and all three boosters.

## Code structure

```
src/
  main.c       entry point: create game, run main loop, destroy (desktop and web)
  config.h     ALL tunable constants (speed, boosters, windows, sizes, ...)
  game.c/.h    the Game struct (all state) and per-frame screen dispatch
  screens.c/.h start screen (mode buttons + map size), pause menu, end-of-round menu
  gameplay.c/.h rules of a round: beat scheduler, steps, collisions, food, levels
  map.c/.h     malloc'd grid + breadth-first connectivity check
  snake.c/.h   snake body as a malloc'd ring buffer
  spawn.c/.h   rand() placement of food and obstacles
  booster.c/.h Speed / Size Reducer / Extra Life
  rhythm.c/.h  beat clock, timing judgement, combo
  audio.c/.h   music stream (AudioStream), beat clock source + sound effects
  songs.c/.h   the three songs: note tables and instrument sounds
  effects.c/.h particles and screen shake
  draw.c/.h    board, snake, HUD and beat bar drawing
  lighting.c/.h light map (darkness, light, shadows) and glow map
  sprites.c/.h apple, gem, obstacles and the dragon head (made from shapes)
  theme.c/.h   board colors and obstacle type of each level
  ui_text.c/.h text drawing with the TrueType font
  storage.c/.h high score (file / localStorage)
assets/fonts/   Liberation Sans Bold + its licence (SIL OFL 1.1)
web/shell.html  web page around the game (click to start)
tests/          automated logic tests
```

**No global variables.** `main()` allocates one `Game` with `malloc` and every
function receives a `Game *` (or a pointer to the part it needs). The web
build hands the same pointer to `emscripten_set_main_loop_arg`, and the music
is refilled by polling instead of raylib's audio callback (which has no user
pointer and would need a global).

**Dynamic memory:** the map (`Map.cells`), the snake body (`Snake.body`), the
`Game` itself, the audio buffer and temporary search arrays are allocated with
`malloc` / `calloc` and freed when no longer needed (new round, new map size,
program exit).

### Changing the game (e.g. for the live change)
Every gameplay number is a named constant in [`src/config.h`](src/config.h),
for example:

| Constant | Default | Meaning |
|---|---|---|
| `BASE_BPM` | 100 | tempo of level 1 = snake steps per minute |
| `BPM_PER_LEVEL` | 14 | how much faster each level is (BPM) |
| `HARDCORE_BPM_PER_LEVEL` | 35 | the same, in Hard Core mode |
| `HARDCORE_SCORE_MULTIPLIER` | 1.5 | score bonus in Hard Core mode |
| `FOOD_PER_LEVEL` | 3 | food needed to clear a level |
| `LEVELS_TO_WIN` | 5 | levels to clear for a win (normal mode) |
| `OBSTACLE_MAX_PERCENT` | 20 | most obstacles on the map, in % (Infinite Version) |
| `OBSTACLE_GROWTH_PERCENT` | 2 | % of the cells added as obstacles per level |
| `LIGHT_AMBIENT` | 115 | brightness of the dark (0 = black, 255 = no lighting) |
| `LIGHT_RADIUS_CELLS` | 8 | how far the snake's light reaches, in cells |
| `SNAKE_BODY_WIDTH` | 0.56 | body width as a fraction of a cell |
| `SPEED_BOOST_BEATS` | 8 | how long the Speed Booster lasts |
| `SIZE_REDUCER_AMOUNT` | 3 | segments removed by the Size Reducer |
| `BOOSTER_FOOD_CHANCE` | 30 | % of food that is booster food |
| `PERFECT_WINDOW_MS` | 60 | timing window for PERFECT |

Edit, run `mingw32-make run` (or `.\build_web.ps1 -Serve`), and play.

## Division of labor

| Student ID | Contribution (parts worked on) |
|---|---|
| TBD | Everything (solo project): map system, booster system, rhythm system, music synthesizer, graphics, README, itch.io upload, videos |

## Generative AI usage

This project was developed with the help of **Claude (Anthropic)**, used as a
pair programmer through Claude Code.

- **What was generated:** first drafts of the source files, the tests, the
  build scripts, the web page and this README. Every AI-assisted file says so
  in an *AI disclosure* comment at the top, including how it was checked.
- **How it was checked:** every feature was added in its own small commit,
  compiled with `-Wall -Wextra` (no warnings) for desktop and web, and tested
  in the running game. Game rules are covered by automated tests
  (`mingw32-make test`). The beat timing was measured by logging each step:
  steps happened every 0.600 s at 100 BPM, within ±25 ms of the music.
  Bugs found this way and fixed include missed quick key taps
  (`IsKeyPressed` → `GetKeyPressed` queue), uninitialised ring buffer slots
  in the movement animation, and the end menu selection being moved by keys
  pressed while dying.
- **Design decisions** (rhythm mechanic, the Speed Booster on half beats,
  extra-life freeze, map connectivity check, no audio callback to avoid
  globals) were proposed in discussion with the AI and approved by the author.
  The code walkthrough video explains how each part works.

## Credits
- [raylib](https://www.raylib.com/) by Ramon Santamaria (zlib license).
- [Emscripten](https://emscripten.org/) for the web build.
- Font: [Liberation Sans](https://github.com/liberationfonts/liberation-fonts)
  Bold by Red Hat, SIL Open Font License 1.1 (`assets/fonts`).
- All music and sound effects are generated by the game's own code.
