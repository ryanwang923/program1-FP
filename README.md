# Rhythm Snake

A Snake game where the snake moves on the beat of the music.
Well-timed key presses build a combo and multiply your score.

> Work in progress — NCKU Program Design (I) Final Project, 115-1.

## Build and run

### Desktop (Windows)
Requirements: [MSYS2](https://www.msys2.org/) UCRT64 with `gcc` and `raylib`
(`pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-raylib`).

```powershell
mingw32-make run
```

### Web (HTML5)
Requirements: [emsdk](https://emscripten.org/) in `C:\emsdk` and raylib built for
the web (`libraylib.web.a`) in `C:\raylib-src\src`.

```powershell
.\build_web.ps1 -Serve
```
Then open http://localhost:8080.

## Controls
| Key | Action |
|---|---|
| W / A / S / D | Move up / left / down / right |

## Project structure
| File | Purpose |
|---|---|
| `src/main.c` | Entry point: create game, run main loop, clean up |
| `src/config.h` | All tunable constants (window size, map limits, ...) |
| `src/game.c/.h` | `Game` struct, per-frame update and drawing |
| `src/map.c/.h` | Grid allocated with `malloc`, cell access |

## Links
- itch.io: TBD
- Code walkthrough video: TBD
- 1-minute showcase video: TBD

## Division of labor
| Student ID | Contribution |
|---|---|
| TBD | All parts (solo project) |

## Generative AI usage
TBD — every AI-assisted file is marked with an "AI disclosure" comment at the top.
