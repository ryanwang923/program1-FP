/*
 * test_logic.c - Automated checks of the game rules that do not need a window.
 *
 * Build and run:  mingw32-make test
 * Each CHECK prints a line; the program returns 1 if any check fails.
 *
 * AI disclosure: drafted with Claude (Anthropic); every test was run and
 * the expected values were verified by hand.
 */
#include <stdio.h>
#include <stdlib.h>

#include "../src/config.h"
#include "../src/map.h"
#include "../src/snake.h"
#include "../src/spawn.h"
#include "../src/rhythm.h"
#include "../src/booster.h"

/* Counts failures without any global variable: the counter is passed in. */
#define CHECK(failures, cond)                                              \
    do {                                                                   \
        if (cond) { printf("  ok   %s\n", #cond); }                        \
        else      { printf("  FAIL %s (line %d)\n", #cond, __LINE__); (*(failures))++; } \
    } while (0)

static void TestSnakeMovesAndGrows(int *failures)
{
    printf("Snake movement and growth\n");
    Snake s = { 0 };
    CHECK(failures, SnakeCreate(&s, 25, (GridPos){ 2, 2 }, 3, DIR_RIGHT));
    CHECK(failures, SnakeSegment(&s, 0).x == 2 && SnakeSegment(&s, 2).x == 0);
    /* The slot behind the tail is initialised (used by the animation). */
    CHECK(failures, SnakeSegment(&s, 3).x == 0 && SnakeSegment(&s, 3).y == 2);

    SnakeAdvance(&s, false);
    CHECK(failures, s.length == 3);
    CHECK(failures, SnakeSegment(&s, 0).x == 3);

    SnakeAdvance(&s, true);
    CHECK(failures, s.length == 4);
    CHECK(failures, SnakeSegment(&s, 0).x == 4 && SnakeSegment(&s, 3).x == 1);
    SnakeDestroy(&s);
    CHECK(failures, s.body == NULL);
}

static void TestReverseIsIgnored(int *failures)
{
    printf("180-degree reversal is ignored\n");
    Snake s = { 0 };
    SnakeCreate(&s, 25, (GridPos){ 2, 2 }, 3, DIR_RIGHT);
    SnakeSetDirection(&s, DIR_LEFT);
    CHECK(failures, s.nextDir == DIR_RIGHT);
    SnakeSetDirection(&s, DIR_UP);
    CHECK(failures, s.nextDir == DIR_UP);
    /* Quick UP then LEFT before moving: up first, then left (no reversal). */
    SnakeSetDirection(&s, DIR_LEFT);
    CHECK(failures, s.nextDir == DIR_UP);
    SnakeAdvance(&s, false);
    CHECK(failures, s.dir == DIR_UP && s.nextDir == DIR_LEFT);
    SnakeAdvance(&s, false);
    CHECK(failures, s.dir == DIR_LEFT && s.queuedTurns == 0);
    SnakeDestroy(&s);

    /* Changing your mind before the step: UP then DOWN (moving RIGHT) -> DOWN. */
    SnakeCreate(&s, 25, (GridPos){ 2, 2 }, 3, DIR_RIGHT);
    SnakeSetDirection(&s, DIR_UP);
    SnakeSetDirection(&s, DIR_DOWN);
    CHECK(failures, s.nextDir == DIR_DOWN && s.queuedTurns == 1);
    SnakeDestroy(&s);
}

static void TestRingBufferWraps(int *failures)
{
    printf("Ring buffer wraps around\n");
    Snake s = { 0 };
    SnakeCreate(&s, 6, (GridPos){ 2, 0 }, 3, DIR_RIGHT);
    for (int i = 0; i < 10; i++) SnakeAdvance(&s, false);
    CHECK(failures, SnakeSegment(&s, 0).x == 12);
    CHECK(failures, SnakeSegment(&s, 2).x == 10);
    SnakeDestroy(&s);
}

static void TestSelfCollision(int *failures)
{
    printf("Self collision (tail rule)\n");
    Snake s = { 0 };
    /* Build a 4-long snake that curls: head (1,1), body (2,1),(2,2),(1,2) */
    SnakeCreate(&s, 25, (GridPos){ 1, 2 }, 1, DIR_RIGHT);
    SnakeAdvance(&s, true);                                   /* (2,2) */
    SnakeSetDirection(&s, DIR_UP);    SnakeAdvance(&s, true); /* (2,1) */
    SnakeSetDirection(&s, DIR_LEFT);  SnakeAdvance(&s, true); /* (1,1) */
    CHECK(failures, s.length == 4);
    /* Moving down to (1,2) = the tail cell. */
    GridPos tail = SnakeSegment(&s, 3);
    CHECK(failures, tail.x == 1 && tail.y == 2);
    CHECK(failures, !SnakeOccupies(&s, tail, true));   /* tail leaves: legal   */
    CHECK(failures, SnakeOccupies(&s, tail, false));   /* tail stays: collision */
    SnakeDestroy(&s);
}

static void TestSpawnNeverOnSnake(int *failures)
{
    printf("Food never spawns on the snake or other objects\n");
    Map m = { 0 };
    Snake s = { 0 };
    MapCreate(&m, 5, 5);
    SnakeCreate(&s, 25, (GridPos){ 4, 0 }, 5, DIR_RIGHT);   /* whole top row */
    int bad = 0;
    for (int i = 0; i < 2000; i++) {
        GridPos p;
        if (!SpawnFindFreeCell(&m, &s, &p) || p.y == 0) bad++;
    }
    CHECK(failures, bad == 0);

    /* Fill every free cell: then there must be no free cell left. */
    for (int y = 1; y < 5; y++)
        for (int x = 0; x < 5; x++) MapSet(&m, x, y, CELL_OBSTACLE);
    GridPos p;
    CHECK(failures, !SpawnFindFreeCell(&m, &s, &p));
    SnakeDestroy(&s);
    MapDestroy(&m);
}

static void TestConnectivity(int *failures)
{
    printf("Map connectivity check\n");
    Map m = { 0 };
    MapCreate(&m, 5, 5);
    CHECK(failures, MapIsConnected(&m));
    /* A full wall of obstacles in column 2 splits the map in two. */
    for (int y = 0; y < 5; y++) MapSet(&m, 2, y, CELL_OBSTACLE);
    CHECK(failures, !MapIsConnected(&m));
    /* Opening one gap reconnects it. */
    MapSet(&m, 2, 4, CELL_EMPTY);
    CHECK(failures, MapIsConnected(&m));
    MapDestroy(&m);
}

static void TestObstaclePlacement(int *failures)
{
    printf("Obstacles: away from the head, map stays connected\n");
    int tooClose = 0, disconnected = 0, total = 0;
    for (int round = 0; round < 300; round++) {
        Map m = { 0 };
        Snake s = { 0 };
        MapCreate(&m, 12, 10);
        SnakeCreate(&s, 120, (GridPos){ 6, 5 }, 3, DIR_RIGHT);
        total += SpawnObstacles(&m, &s, 30);
        for (int y = 0; y < m.height; y++) {
            for (int x = 0; x < m.width; x++) {
                if (MapGet(&m, x, y) == CELL_OBSTACLE &&
                    (abs(x - 6) + abs(y - 5) <= OBSTACLE_SAFE_DISTANCE || y == 5)) tooClose++;
            }
        }
        if (!MapIsConnected(&m)) disconnected++;
        SnakeDestroy(&s);
        MapDestroy(&m);
    }
    CHECK(failures, total > 0);
    CHECK(failures, tooClose == 0);
    CHECK(failures, disconnected == 0);
}

static void TestJudgement(int *failures)
{
    printf("Rhythm judgement windows and combo\n");
    Rhythm r = { 0 };
    RhythmReset(&r, 100.0f);    /* 100 BPM: one beat = 600 ms */

    r.beat = 4.0 + 30.0 / 600.0;        /* 30 ms late  */
    CHECK(failures, RhythmJudge(&r) == JUDGE_PERFECT);
    r.beat = 4.0 + 40.0 / 600.0;        /* same beat again */
    CHECK(failures, RhythmJudge(&r) == JUDGE_NONE);
    r.beat = 5.0 - 100.0 / 600.0;       /* 100 ms early */
    CHECK(failures, RhythmJudge(&r) == JUDGE_GOOD);
    CHECK(failures, r.combo == 2);
    r.beat = 6.0 + 250.0 / 600.0;       /* 250 ms late */
    CHECK(failures, RhythmJudge(&r) == JUDGE_MISS);
    CHECK(failures, r.combo == 0 && r.maxCombo == 2);

    r.combo = COMBO_FOR_X2;  CHECK(failures, RhythmMultiplier(&r) == 2);
    r.combo = COMBO_FOR_X4;  CHECK(failures, RhythmMultiplier(&r) == 4);
    CHECK(failures, RhythmErrorMs(7.95, 100.0f) < -29.9 && RhythmErrorMs(7.95, 100.0f) > -30.1);
}

static void TestBoosters(int *failures)
{
    printf("Boosters\n");
    Boosters b;
    Snake s = { 0 };
    BoostersReset(&b);
    SnakeCreate(&s, 100, (GridPos){ 10, 5 }, 6, DIR_RIGHT);

    BoosterApply(&b, &s, BOOSTER_SPEED, 10.0);
    CHECK(failures, BoosterSpeedActive(&b, 10.0 + SPEED_BOOST_BEATS - 0.5));
    CHECK(failures, !BoosterSpeedActive(&b, 10.0 + SPEED_BOOST_BEATS));

    BoosterApply(&b, &s, BOOSTER_SIZE_REDUCER, 11.0);
    CHECK(failures, s.length == 6 - SIZE_REDUCER_AMOUNT);
    for (int i = 0; i < 5; i++) BoosterApply(&b, &s, BOOSTER_SIZE_REDUCER, 12.0);
    CHECK(failures, s.length == SNAKE_MIN_LENGTH);

    for (int i = 0; i < MAX_EXTRA_LIVES + 2; i++) BoosterApply(&b, &s, BOOSTER_EXTRA_LIFE, 13.0);
    CHECK(failures, b.extraLives == MAX_EXTRA_LIVES);

    /* rand() % 3 must produce every type. */
    int seen[BOOSTER_TYPE_COUNT] = { 0 };
    for (int i = 0; i < 300; i++) seen[BoosterRandomType()]++;
    CHECK(failures, seen[0] > 0 && seen[1] > 0 && seen[2] > 0);
    SnakeDestroy(&s);
}

static int CountObstacles(const Map *m)
{
    int n = 0;
    for (int y = 0; y < m->height; y++)
        for (int x = 0; x < m->width; x++)
            if (MapGet(m, x, y) == CELL_OBSTACLE) n++;
    return n;
}

static void TestLevelObstacles(int *failures)
{
    printf("Every level: new obstacles, more of them, food kept\n");
    Map m = { 0 };
    Snake s = { 0 };
    MapCreate(&m, 20, 15);
    SnakeCreate(&s, 300, (GridPos){ 10, 7 }, 3, DIR_RIGHT);
    CHECK(failures, SpawnObstacleCount(&m, 1) == 12 && SpawnObstacleCount(&m, 2) == 18);
    /* Infinite Version: level 100 is capped at OBSTACLE_MAX_PERCENT (20 % of 300 cells). */
    CHECK(failures, SpawnObstacleCount(&m, 100) == 60);

    Map tiny = { 0 };
    MapCreate(&tiny, 5, 5);
    CHECK(failures, SpawnObstacleCount(&tiny, 1) == 1 && SpawnObstacleCount(&tiny, 3) == 3);
    MapDestroy(&tiny);

    SpawnObstacles(&m, &s, SpawnObstacleCount(&m, 1));
    MapSet(&m, 0, 0, CELL_FOOD);
    int level1 = CountObstacles(&m);
    MapClearObstacles(&m);
    CHECK(failures, CountObstacles(&m) == 0 && MapGet(&m, 0, 0) == CELL_FOOD);
    SpawnObstacles(&m, &s, SpawnObstacleCount(&m, 2));
    CHECK(failures, CountObstacles(&m) > level1);
    CHECK(failures, MapIsConnected(&m));
    SnakeDestroy(&s);
    MapDestroy(&m);
}

int main(void)
{
    int failures = 0;
    srand(1234);
    TestSnakeMovesAndGrows(&failures);
    TestReverseIsIgnored(&failures);
    TestRingBufferWraps(&failures);
    TestSelfCollision(&failures);
    TestSpawnNeverOnSnake(&failures);
    TestConnectivity(&failures);
    TestObstaclePlacement(&failures);
    TestJudgement(&failures);
    TestBoosters(&failures);
    TestLevelObstacles(&failures);

    printf("\n%s (%d failure%s)\n", failures == 0 ? "ALL TESTS PASSED" : "TESTS FAILED",
           failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
