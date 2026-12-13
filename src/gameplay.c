/*
 * gameplay.c - The rules of a round (see gameplay.h).
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: compiling for desktop and web and playing full rounds.
 */
#include "gameplay.h"
#include "config.h"
#include "spawn.h"
#include "booster.h"
#include "draw.h"
#include "storage.h"

#include <math.h>

/* Levels needed to win on the current map (see LEVELS_TO_WIN in config.h). */
static int ComputeLevelsToWin(const Map *map)
{
    int levels = (map->width * map->height) / 4 / FOOD_PER_LEVEL;
    if (levels > LEVELS_TO_WIN) levels = LEVELS_TO_WIN;
    if (levels < 1) levels = 1;
    return levels;
}

bool GameplayStartRound(Game *game)
{
    MapClear(&game->map);     /* remove food / obstacles of the last round */

    /* A new snake in the middle of the map, heading right.
     * The previous snake (if any) is freed first. */
    SnakeDestroy(&game->snake);
    GridPos start = { game->map.width / 2, game->map.height / 2 };
    int capacity = game->map.width * game->map.height;
    if (!SnakeCreate(&game->snake, capacity, start, SNAKE_START_LENGTH, DIR_RIGHT)) {
        return false;
    }

    game->foodEaten = 0;
    /* Infinite Version and Hard Core have no last level (0 = no target). */
    game->levelsToWin = GameIsEndless(game) ? 0 : ComputeLevelsToWin(&game->map);
    game->foodTarget = game->levelsToWin * FOOD_PER_LEVEL;
    game->score = 0;
    game->newHighScore = false;
    game->level = 1;
    game->lastJudgement = JUDGE_NONE;
    game->lastHalfBeat = -1000;   /* nothing handled yet */
    game->lastStepBeat = -1000.0; /* no step yet: draw the snake at rest */
    game->lastStepDuration = 1.0f;
    game->lastStepGrew = false;
    game->crashPending = false;
    game->crashCause = CRASH_NONE;
    EffectsReset(&game->fx);
    BoostersReset(&game->boosters);

    /* Obstacles first, then food, so food never lands on an obstacle. */
    game->levelUpBeat = 0.0;      /* level 1 "starts" at beat 0 (obstacles pop in) */
    game->eatBeat = -100.0;       /* nothing eaten yet: no bite animation */
    SpawnObstacles(&game->map, &game->snake, SpawnObstacleCount(&game->map, 1));
    SpawnFood(&game->map, &game->snake);

    /* Music starts with a count-in bar; the snake waits for it.
     * Every mode has its own song. */
    SongId song = SONG_NORMAL;
    if (game->mode == MODE_INFINITE) song = SONG_INFINITE;
    if (game->mode == MODE_HARDCORE) song = SONG_HARDCORE;
    RhythmReset(&game->rhythm, BASE_BPM);
    AudioMusicStart(&game->audio, song, BASE_BPM);

    game->screen = SCREEN_PLAYING;
    return true;
}

/* Ends the round: stops the music and shows the New Game / Quit prompt. */
static void EndRound(Game *game, bool won)
{
    AudioMusicStop(&game->audio);
    AudioPlaySfx(&game->audio, won ? SFX_WIN : SFX_CRASH);
    Vector2 head = DrawCellCenter(game, SnakeSegment(&game->snake, 0));
    EffectsBurst(&game->fx, head, won ? GOLD : RED, 80, won ? 380.0f : 300.0f);
    EffectsShake(&game->fx, won ? SHAKE_EAT : SHAKE_CRASH);

    if (game->score > game->highScore) {
        game->highScore = game->score;
        game->newHighScore = true;
        StorageSaveHighScore(game->score);
    }
    /* The prompt starts on the entry of the mode just played (entries
     * 0, 1, 2 = New Game, Infinite Version, Hard Core, in GameMode
     * order), so ENTER replays the same mode. */
    game->menuSelection = (int)game->mode;
    game->roundEndTime = GetTime();
    game->screen = won ? SCREEN_WIN : SCREEN_GAME_OVER;
}

void GameplaySetPaused(Game *game, bool paused)
{
    AudioMusicSetPaused(&game->audio, paused);
    if (paused) game->pauseSelection = 0;     /* the pause menu starts on Resume */
    game->screen = paused ? SCREEN_PAUSED : SCREEN_PLAYING;
}

void GameplayQuitRound(Game *game)
{
    AudioMusicStop(&game->audio);
}

/* Adds `points` to the score. Hard Core is harder, so every point
 * counts HARDCORE_SCORE_MULTIPLIER (1.5) times, rounded to a whole
 * number (+ 0.5 then cut off = round to nearest). */
static void AddScore(Game *game, int points)
{
    if (game->mode == MODE_HARDCORE) {
        points = (int)(points * HARDCORE_SCORE_MULTIPLIER + 0.5f);
    }
    game->score += points;
}

/* Judges the timing of a W/A/S/D press and adds the bonus score.
 * Any WASD press counts as a "tap", even one in the direction the snake
 * is already going, so the player can keep a combo on long straights. */
static void JudgeTap(Game *game)
{
    Judgement j = RhythmJudge(&game->rhythm);
    if (j == JUDGE_NONE) {
        return;                     /* this beat was already judged */
    }
    int multiplier = RhythmMultiplier(&game->rhythm);
    /* A short percussion "tick" confirms a good tap (no particles). */
    if (j == JUDGE_PERFECT) {
        AddScore(game, SCORE_PERFECT * multiplier);
        AudioPlaySfx(&game->audio, SFX_TAP_PERFECT);
    } else if (j == JUDGE_GOOD) {
        AddScore(game, SCORE_GOOD * multiplier);
        AudioPlaySfx(&game->audio, SFX_TAP_GOOD);
    }
    game->lastJudgement = j;
    game->lastJudgementBeat = game->rhythm.beat;
}

/* Reads W / A / S / D: sets the direction for the next step (rhythm
 * timing never blocks a turn) and judges the timing of the press.
 *
 * GetKeyPressed() returns the keys pressed since the last frame, one per
 * call, in order (0 = none left). Unlike IsKeyPressed(), it does not miss
 * a key that was pressed AND released within the same frame, which
 * happens with quick taps or when the browser runs at a low frame rate. */
static void HandleDirectionInput(Game *game)
{
    int key = GetKeyPressed();
    while (key != 0) {
        bool isMove = true;
        switch (key) {
            case KEY_W: SnakeSetDirection(&game->snake, DIR_UP);    break;
            case KEY_A: SnakeSetDirection(&game->snake, DIR_LEFT);  break;
            case KEY_S: SnakeSetDirection(&game->snake, DIR_DOWN);  break;
            case KEY_D: SnakeSetDirection(&game->snake, DIR_RIGHT); break;
            case KEY_P: case KEY_ESCAPE:
                GameplaySetPaused(game, true);
                return;
            default: isMove = false; break;
        }
        if (isMove) {
            JudgeTap(game);
        }
        key = GetKeyPressed();
    }
}

static bool IsFoodCell(CellType c)
{
    return c == CELL_FOOD || c == CELL_BOOSTER_FOOD;
}

/* What moving the head to `next` would hit: a wall, an obstacle, the
 * snake's own body, or nothing (CRASH_NONE). */
static CrashCause CheckCollision(const Game *game, GridPos next)
{
    if (!MapInBounds(&game->map, next.x, next.y)) {
        return CRASH_WALL;
    }
    if (MapGet(&game->map, next.x, next.y) == CELL_OBSTACLE) {
        return CRASH_OBSTACLE;
    }
    /* On a normal step the tail moves away, so it does not count.
     * When eating, the tail stays, so it DOES count. */
    bool eating = IsFoodCell(MapGet(&game->map, next.x, next.y));
    if (SnakeOccupies(&game->snake, next, !eating)) {
        return CRASH_SELF;
    }
    return CRASH_NONE;
}

/* Every FOOD_PER_LEVEL food a level is cleared. The next level has
 * faster music (= faster snake), a new theme (board color and obstacle
 * type, see theme.h) and new obstacles at new random positions - more
 * than before. The snake keeps its length. */
static void LevelUp(Game *game)
{
    game->level++;
    float perLevel = (game->mode == MODE_HARDCORE) ? HARDCORE_BPM_PER_LEVEL : BPM_PER_LEVEL;
    float bpm = BASE_BPM + perLevel * (game->level - 1);
    if (!GameIsEndless(game) && bpm > MAX_BPM) bpm = MAX_BPM;  /* endless modes: no limit */
    game->rhythm.bpm = bpm;
    AudioMusicSetBpm(&game->audio, bpm);
    MapClearObstacles(&game->map);
    SpawnObstacles(&game->map, &game->snake, SpawnObstacleCount(&game->map, game->level));
    game->levelUpBeat = game->rhythm.beat;
    EffectsShake(&game->fx, SHAKE_LEVEL_UP);
    AudioPlaySfx(&game->audio, SFX_LEVEL_UP);
}

/* Called after the head moved onto a food cell. */
static void EatFood(Game *game, GridPos cell)
{
    bool isBooster = (MapGet(&game->map, cell.x, cell.y) == CELL_BOOSTER_FOOD);
    MapSet(&game->map, cell.x, cell.y, CELL_EMPTY);
    game->foodEaten++;
    game->eatBeat = game->rhythm.beat;     /* starts the bite animation */
    AddScore(game, SCORE_FOOD * RhythmMultiplier(&game->rhythm));
    AudioPlaySfx(&game->audio, isBooster ? SFX_BOOSTER : SFX_EAT);
    Vector2 where = DrawCellCenter(game, cell);
    EffectsBurst(&game->fx, where, isBooster ? GOLD : RED, isBooster ? 40 : 18, isBooster ? 320.0f : 200.0f);
    EffectsShake(&game->fx, isBooster ? SHAKE_BOOSTER : SHAKE_EAT);
    /* Twinkling stars pop up around the head (it is on the food cell now). */
    EffectsSparkles(&game->fx, where, game->cellSize * 0.95f, game->cellSize * 0.28f,
                    isBooster ? SPARKLES_BOOSTER : SPARKLES_FOOD);

    if (isBooster) {
        /* The booster TYPE is decided now, with rand(). */
        BoosterType type = BoosterRandomType();
        BoosterApply(&game->boosters, &game->snake, type, game->rhythm.beat);
    }

    if (game->foodTarget > 0 && game->foodEaten >= game->foodTarget) {
        EndRound(game, true);
        return;
    }
    if (game->foodEaten % FOOD_PER_LEVEL == 0) {
        LevelUp(game);
    }
    if (!SpawnFood(&game->map, &game->snake)) {
        EndRound(game, true);           /* no room left: the map is full */
    }
}

/* A collision happened. With an extra life the snake survives:
 * the step is cancelled and the snake freezes for a moment so the
 * player can turn away. Without one, the round is lost. */
static void HandleCollision(Game *game, long halfBeat)
{
    /* Remember what was hit, for the red marker and the game over text. */
    game->crashCell = SnakeNextHead(&game->snake);
    game->crashCause = CheckCollision(game, game->crashCell);
    game->crashBeat = game->rhythm.beat;

    Boosters *b = &game->boosters;
    if (b->extraLives > 0) {
        b->extraLives--;
        b->freezeUntilHalfBeat = halfBeat + EXTRA_LIFE_FREEZE_BEATS * 2;
        AudioPlaySfx(&game->audio, SFX_LIFE_LOST);
        EffectsShake(&game->fx, SHAKE_CRASH);
        EffectsBurst(&game->fx, DrawCellCenter(game, SnakeSegment(&game->snake, 0)),
                     PINK, 30, 220.0f);
        return;
    }
    EndRound(game, false);
}

/* Moves the snake one cell (the next cell is known to be safe). */
static void MoveSnake(Game *game, long halfBeat)
{
    GridPos next = SnakeNextHead(&game->snake);
    bool eating = IsFoodCell(MapGet(&game->map, next.x, next.y));
    SnakeAdvance(&game->snake, eating);   /* grow by one segment when eating */

    /* Remember the step for the smooth-movement animation. */
    game->lastStepBeat = game->rhythm.beat;
    game->lastStepDuration = BoosterSpeedActive(&game->boosters, halfBeat / 2.0) ? 0.5f : 1.0f;
    game->lastStepGrew = eating;
    if (eating) {
        EatFood(game, next);
    }
}

/* Collision grace: the step is waiting because it would crash.
 * Called every frame. If the player has turned to a safe direction,
 * the step happens now (a bit late); if time is up, the crash happens. */
static void UpdatePendingCrash(Game *game)
{
    if (!game->crashPending) {
        return;
    }
    if (CheckCollision(game, SnakeNextHead(&game->snake)) == CRASH_NONE) {
        game->crashPending = false;
        MoveSnake(game, game->crashHalfBeat);           /* saved! */
    } else if (game->rhythm.beat >= game->crashDeadlineBeat) {
        game->crashPending = false;
        HandleCollision(game, game->crashHalfBeat);
    }
}

/* One step of the snake. Called by the step scheduler (OnHalfBeat).
 * The movement rules do not know about music at all: the scheduler
 * decides WHEN to step, this function decides WHAT happens. */
static void SnakeStep(Game *game, long halfBeat)
{
    if (game->crashPending) {
        /* Safety net: the grace time is always shorter than a step, but
         * at a very low frame rate the next step can arrive first. */
        game->crashPending = false;
        HandleCollision(game, game->crashHalfBeat);
        return;
    }
    if (CheckCollision(game, SnakeNextHead(&game->snake)) == CRASH_NONE) {
        MoveSnake(game, halfBeat);
        return;
    }

    /* The step would crash: wait a short moment for a saving turn.
     * The grace is at most 40 % of a step, so it ends before the next one. */
    double stepBeats = BoosterSpeedActive(&game->boosters, halfBeat / 2.0) ? 0.5 : 1.0;
    double graceBeats = COLLISION_GRACE_MS / 1000.0 * game->rhythm.bpm / 60.0;
    if (graceBeats > 0.4 * stepBeats) {
        graceBeats = 0.4 * stepBeats;
    }
    game->crashPending = true;
    game->crashHalfBeat = halfBeat;
    game->crashDeadlineBeat = game->rhythm.beat + graceBeats;
}

/* Called once for every half beat (h = 0, 1, 2, ... ; even = on the beat).
 * Normally the snake steps only on the beat. Half beats exist so the
 * Speed Booster can add a second step between two beats. */
static void OnHalfBeat(Game *game, long h)
{
    if (h < COUNT_IN_BEATS * 2) {
        return;                     /* still counting in: do not move */
    }
    if (h < game->boosters.freezeUntilHalfBeat) {
        return;                     /* just used an extra life: wait */
    }
    bool onBeat = (h % 2 == 0);
    bool speed = BoosterSpeedActive(&game->boosters, h / 2.0);
    if (onBeat || speed) {
        SnakeStep(game, h);         /* speed: also step on the half beat */
    }
}

/* Step scheduler: turns the beat clock into calls to OnHalfBeat(). */
static void RunStepScheduler(Game *game)
{
    /* Steps happen STEP_LATE_GRACE_MS after the beat (see config.h). */
    double graceBeats = STEP_LATE_GRACE_MS / 1000.0 * game->rhythm.bpm / 60.0;
    long half = (long)floor((game->rhythm.beat - graceBeats) * 2.0);

    /* After a long pause (e.g. hidden browser tab) do not replay every
     * missed half beat at once, or the snake would teleport. */
    if (half - game->lastHalfBeat > 2) {
        game->lastHalfBeat = half - 1;
    }
    while (game->lastHalfBeat < half && game->screen == SCREEN_PLAYING) {
        game->lastHalfBeat++;
        OnHalfBeat(game, game->lastHalfBeat);
    }
}

void GameplayUpdate(Game *game)
{
    RhythmUpdateClock(&game->rhythm, AudioMusicBeat(&game->audio),
                      AudioMusicClockOk(&game->audio), GetFrameTime());
    HandleDirectionInput(game);
    if (game->screen != SCREEN_PLAYING) {
        return;                                 /* paused by P / ESC */
    }
    UpdatePendingCrash(game);
    RunStepScheduler(game);
}