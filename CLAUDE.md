# CLAUDE.md — Rhythm Snake (NCKU Program Design (I) Final Project, 115-1)

## Project summary
- A Snake game with a signature **rhythm mechanic**: the snake moves/turns in sync with the music's beat; well-timed inputs are rewarded (score / combo).
- Solo project (1 member). Deadline: **2027-01-07 23:59** (Taipei time).
- Library: **Raylib**, exported to **HTML5** for itch.io so TAs can play in the browser.
- Goal: stand out through one deep, original mechanic + strong game feel (screen shake, particles, smooth movement, sound), not through a long feature list.

## HARD REQUIREMENTS (never break these — check every change against this list)

### Language
- C or C++ only. All repo content (code, comments, README) must be in **English**.

### Map system (graded 25%)
- At game start, the player enters map **width and length** (each **≥ 5**, may differ).
  - Raylib web builds can't use `scanf`: implement this as an **in-game input screen**.
- The game is played on a **2D grid**.
- Food and obstacle positions are chosen with **`rand()`** within the map size.
- Movement with **W / A / S / D** (up / left / down / right). Rhythm timing must not replace WASD.
- Snake grows by **one segment** per food eaten.
- Colliding with a **wall or itself ends the game** (unless an Extra Life is available).
- There is a **win condition** (target length or number of food eaten).
- After a game ends, prompt the player to **start a new game or quit**.

### Booster system (graded 20%)
- Three boosters: **Speed Booster** (temporarily faster), **Size Reducer** (shrinks by a few segments), **Extra Life** (survive one collision).
- The booster type obtained from eating certain food is chosen with **`rand()`**.
- Decide clearly how Speed Booster interacts with the beat (e.g. two steps per beat) and document it.

### Code quality (graded 20% + 5%)
- **Functions:** keep `main` short and clean; put logic in well-named functions.
- **Pointers:** **NO global or external variables at all.** Keep state in structs (e.g. a `Game` struct) passed by pointer.
- The **map must be allocated with `malloc`** (or `new` in C++) and freed properly.
- Clean architecture and detailed comments.
- **AI disclosure:** mark AI-assisted code in comments, stating what was generated and how it was checked.

### Repo & submission
- Commit regularly with clear messages (commit history is graded evidence). Small commits, one feature at a time.
- README (follow README_template.md) must include: game description, build/run instructions, controls, division-of-labor table (student ID + parts), itch.io link, code walkthrough video link, 1-minute showcase video link, Generative AI usage section.
  - Note: walkthrough video length conflicts (PDF says 10 min, template says 5 min) — confirm with TA.
- The walkthrough video must include a **live change**: edit a critical value (e.g. snake speed, booster effect), recompile, rerun. Keep such values as clearly named constants that are easy to find.

## Working rules for Claude
- Before implementing a large feature, **propose a plan first** and wait for approval.
- Build one small feature at a time; after each, make sure it compiles and runs, then commit.
- Explain non-obvious code so the author can explain every part in the walkthrough video.
- Never introduce global variables, even for convenience (e.g. audio handles, config). Pass them through structs.
- Before finishing any task, re-check the HARD REQUIREMENTS list above.
