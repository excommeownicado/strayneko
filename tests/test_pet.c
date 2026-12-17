#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pet.h"

#define START_TIME 1000
#define TICKS_PER_SECOND 8
#define LONG_RUN 100000
#define SPEED 13.0
#define MAX_CATS 4

typedef struct {
    int min_x;
    int max_x;
    int min_y;
    int max_y;
} Box;

/* ---- helpers ---- */

static Layout
OneMonitor(int width, int height)
{
    Layout layout = { .count = 1, .restrict_monitor = -1 };

    layout.monitors[0] = (MonitorRect){ 0, 0, width, height };

    return layout;
}

/* 1920x1080 and 1280x1024 side by side. */
static Layout
TwoMonitors(void)
{
    Layout layout = { .count = 2, .restrict_monitor = -1 };

    layout.monitors[0] = (MonitorRect){ 0, 0, 1920, 1080 };
    layout.monitors[1] = (MonitorRect){ 1920, 0, 1280, 1024 };

    return layout;
}

static PetEnv
MakeEnv(const Layout *layout, Rng *rng)
{
    PetEnv env = { 0 };
    int width = 0;
    int height = 0;

    for (int i = 0; i < layout->count; i++) {
        MonitorRect m = layout->monitors[i];

        if (m.x + m.width > width) {
            width = m.x + m.width;
        }
        if (m.y + m.height > height) {
            height = m.y + m.height;
        }
    }

    env.layout = layout;
    env.screen_width = width;
    env.screen_height = height;
    env.sprite_width = BITMAP_WIDTH;
    env.sprite_height = BITMAP_HEIGHT;
    env.speed = SPEED;
    env.min_wait = 2;
    env.max_wait = 5;
    env.now = START_TIME;
    env.rng = rng;

    return env;
}

/* Fake clock: one second passes every TICKS_PER_SECOND steps. */
static time_t
TimeAtStep(int step)
{
    return START_TIME + step / TICKS_PER_SECOND;
}

static int
IsMoving(int state)
{
    return state >= NEKO_U_MOVE && state <= NEKO_DR_MOVE;
}

/* A cat that sits still and will not wake up before wake_at. */
static Pet
RestingPet(int x, int y, time_t wake_at)
{
    Pet pet;

    memset(&pet, 0, sizeof(pet));
    pet.x = x;
    pet.y = y;
    pet.target_x = x;
    pet.target_y = y;
    pet.waiting = 1;
    pet.next_move_time = wake_at;
    pet.state = NEKO_STOP;

    return pet;
}

/* Runs a long simulation and checks the rules that must always hold. */
static void
RunAndCheck(const Layout *layout, unsigned long long seed,
            int min_wait, int max_wait, Box box)
{
    Rng rng;
    PetEnv env;
    Pet pet;
    PetFrame prev = { 0 };

    RngSeed(&rng, seed);
    env = MakeEnv(layout, &rng);
    env.min_wait = min_wait;
    env.max_wait = max_wait;
    PetInit(&pet, &env);

    for (int i = 0; i < LONG_RUN; i++) {
        PetFrame frame;

        env.now = TimeAtStep(i);
        frame = PetStep(&pet, &env);

        assert(frame.state >= 0 && frame.state < NEKO_STATE_COUNT);
        assert(frame.tick == 0 || frame.tick == 1);

        assert(frame.x >= box.min_x && frame.x <= box.max_x);
        assert(frame.y >= box.min_y && frame.y <= box.max_y);

        if (i > 0) {
            assert(abs(frame.x - prev.x) <= (int)SPEED);
            assert(abs(frame.y - prev.y) <= (int)SPEED);
        }

        prev = frame;
    }
}

/* Steps one cat; fills `peers` with what it can see of the others. */
static void
StepCat(Pet *pets, int count, int index, PetEnv *env, PetPeer *peers)
{
    int n = 0;

    for (int j = 0; j < count; j++) {
        if (j != index) {
            peers[n++] = PetAsPeer(&pets[j], env->now);
        }
    }

    env->peers = peers;
    env->peer_count = n;
    PetStep(&pets[index], env);
}

/* Steps every cat once, one after another. */
static void
StepHerd(Pet *pets, int count, PetEnv *env)
{
    PetPeer peers[MAX_CATS];

    assert(count <= MAX_CATS);

    for (int i = 0; i < count; i++) {
        StepCat(pets, count, i, env, peers);
    }
}

static void
InitHerd(Pet *pets, int count, PetEnv *env)
{
    for (int i = 0; i < count; i++) {
        PetInit(&pets[i], env);
    }
}

/* ---- tests ---- */

static void
TestRng(void)
{
    Rng a;
    Rng b;
    Rng c;
    int differs = 0;

    RngSeed(&a, 42);
    RngSeed(&b, 42);

    for (int i = 0; i < 1000; i++) {
        int value = RngRange(&a, 10);

        assert(value >= 0 && value < 10);
        assert(value == RngRange(&b, 10));
    }

    /* different seeds give different sequences */
    RngSeed(&a, 42);
    RngSeed(&c, 43);
    for (int i = 0; i < 20; i++) {
        if (RngRange(&a, 1000000) != RngRange(&c, 1000000)) {
            differs = 1;
        }
    }
    assert(differs);

    /* degenerate ranges */
    assert(RngRange(&a, 1) == 0);
    assert(RngRange(&a, 0) == 0);
    assert(RngRange(&a, -5) == 0);
}

static void
TestInit(void)
{
    Layout layout = OneMonitor(800, 600);

    for (unsigned long long seed = 0; seed < 200; seed++) {
        Rng rng;
        PetEnv env;
        Pet pet;

        RngSeed(&rng, seed);
        env = MakeEnv(&layout, &rng);
        PetInit(&pet, &env);

        assert(pet.waiting);
        assert(pet.state == NEKO_STOP);
        assert(pet.x == pet.target_x && pet.y == pet.target_y);
        assert(RectOnMonitor(&layout, pet.x, pet.y,
                             BITMAP_WIDTH, BITMAP_HEIGHT));
    }
}

static void
TestStaysOnScreen(void)
{
    Layout single = OneMonitor(800, 600);
    Layout two = TwoMonitors();
    Layout tiny = OneMonitor(16, 16);

    /* one monitor: sprite fits at x 0..768, y 0..568 */
    RunAndCheck(&single, 1, 2, 5,
                (Box){ 0, 800 - BITMAP_WIDTH, 0, 600 - BITMAP_HEIGHT });

    /* two monitors, free roaming: anywhere inside the bounding box */
    RunAndCheck(&two, 2, 2, 5,
                (Box){ 0, 3200 - BITMAP_WIDTH, 0, 1080 - BITMAP_HEIGHT });

    /* two monitors, cat restricted to the second one */
    two.restrict_monitor = 1;
    RunAndCheck(&two, 3, 2, 5,
                (Box){ 1920, 3200 - BITMAP_WIDTH, 0, 1024 - BITMAP_HEIGHT });

    /* a monitor smaller than the sprite: the cat can only stay in the corner */
    RunAndCheck(&tiny, 4, 2, 5, (Box){ 0, 0, 0, 0 });

    /* no idle time at all must not hang or escape */
    RunAndCheck(&single, 5, 0, 0,
                (Box){ 0, 800 - BITMAP_WIDTH, 0, 600 - BITMAP_HEIGHT });
}

/* Runs the cat on a layout with empty areas and checks that every frame
 * is completely on a screen. Returns a bit mask of the monitors the cat
 * visited (bit 0: the first one, bit 1: the second one). */
static int
RunOverMonitors(const Layout *layout, unsigned long long seed)
{
    Rng rng;
    PetEnv env;
    Pet pet;
    int visited = 0;

    RngSeed(&rng, seed);
    env = MakeEnv(layout, &rng);
    env.min_wait = 0;
    env.max_wait = 1;
    PetInit(&pet, &env);

    for (int i = 0; i < LONG_RUN; i++) {
        PetFrame frame;
        int monitor;

        env.now = TimeAtStep(i);
        frame = PetStep(&pet, &env);

        assert(RectCovered(layout, frame.x, frame.y,
                           BITMAP_WIDTH, BITMAP_HEIGHT));

        monitor = FindMonitorFor(layout, frame.x, frame.y);
        if (monitor >= 0) {
            visited |= 1 << monitor;
        }
    }

    return visited;
}

static void
TestEmptyZones(void)
{
    Layout lower = { .count = 2, .restrict_monitor = -1 };
    Layout gap = { .count = 2, .restrict_monitor = -1 };
    Layout corner = { .count = 2, .restrict_monitor = -1 };
    int crossed = 0;

    /* a lower monitor next to a higher one: the cat may walk from one to
     * the other, but not over the strip beside the lower one */
    lower.monitors[0] = (MonitorRect){ 0, 0, 800, 600 };
    lower.monitors[1] = (MonitorRect){ 800, 0, 600, 400 };

    for (unsigned long long seed = 1; seed <= 8; seed++) {
        if (RunOverMonitors(&lower, seed) == 3) {
            crossed = 1;
        }
    }
    assert(crossed);

    /* a gap: there is no way across, so the cat stays on its monitor */
    gap.monitors[0] = (MonitorRect){ 0, 0, 800, 600 };
    gap.monitors[1] = (MonitorRect){ 900, 0, 800, 600 };

    for (unsigned long long seed = 1; seed <= 8; seed++) {
        int visited = RunOverMonitors(&gap, seed);

        assert(visited == 1 || visited == 2);
    }

    /* monitors that only touch at a corner */
    corner.monitors[0] = (MonitorRect){ 0, 0, 800, 600 };
    corner.monitors[1] = (MonitorRect){ 800, 600, 800, 600 };

    for (unsigned long long seed = 1; seed <= 8; seed++) {
        RunOverMonitors(&corner, seed);
    }
}

static void
TestTargetOutsideScreen(void)
{
    Layout layout = OneMonitor(800, 600);
    const int targets[][2] = {
        { 5000, 300 }, { -5000, 300 }, { 300, 5000 }, { 300, -5000 }, { 5000, 5000 }, { -5000, -5000 }
    };

    for (size_t t = 0; t < sizeof(targets) / sizeof(targets[0]); t++) {
        Rng rng;
        PetEnv env;
        Pet pet;

        RngSeed(&rng, 1);
        env = MakeEnv(&layout, &rng);

        /* The target is deliberately far outside the screen. The cat
         *          must be stopped at the edge instead of walking away. */
        pet = RestingPet(400, 300, START_TIME + 1000000);
        pet.target_x = targets[t][0];
        pet.target_y = targets[t][1];
        pet.waiting = 0;

        for (int i = 0; i < 500; i++) {
            PetFrame frame = PetStep(&pet, &env);

            assert(frame.x >= 0 && frame.x <= 800 - BITMAP_WIDTH);
            assert(frame.y >= 0 && frame.y <= 600 - BITMAP_HEIGHT);
        }
    }
}

static void
TestScaledSprite(void)
{
    Layout layout = OneMonitor(800, 600);
    const int size = BITMAP_WIDTH * 4;
    Rng rng;
    PetEnv env;
    Pet pet;

    RngSeed(&rng, 11);
    env = MakeEnv(&layout, &rng);
    env.sprite_width = size;
    env.sprite_height = size;
    env.speed = SPEED * 4;

    /* normal wandering with a four times bigger cat */
    PetInit(&pet, &env);

    for (int i = 0; i < LONG_RUN; i++) {
        PetFrame frame;

        env.now = TimeAtStep(i);
        frame = PetStep(&pet, &env);

        assert(frame.x >= 0 && frame.x <= 800 - size);
        assert(frame.y >= 0 && frame.y <= 600 - size);
    }

    /* a target outside the screen must stop the big cat at its edge */
    pet = RestingPet(400, 300, START_TIME + 1000000);
    pet.target_x = 5000;
    pet.waiting = 0;

    for (int i = 0; i < 500; i++) {
        PetFrame frame = PetStep(&pet, &env);

        assert(frame.x <= 800 - size);
    }

    assert(pet.x == 800 - size);
}

static void
TestDeterminism(void)
{
    Layout layout = TwoMonitors();
    Rng rng1;
    Rng rng2;
    PetEnv env1;
    PetEnv env2;
    Pet pet1;
    Pet pet2;

    RngSeed(&rng1, 99);
    RngSeed(&rng2, 99);
    env1 = MakeEnv(&layout, &rng1);
    env2 = MakeEnv(&layout, &rng2);
    PetInit(&pet1, &env1);
    PetInit(&pet2, &env2);

    for (int i = 0; i < 5000; i++) {
        PetFrame f1;
        PetFrame f2;

        env1.now = TimeAtStep(i);
        env2.now = TimeAtStep(i);
        f1 = PetStep(&pet1, &env1);
        f2 = PetStep(&pet2, &env2);

        assert(f1.state == f2.state);
        assert(f1.x == f2.x);
        assert(f1.y == f2.y);
        assert(f1.tick == f2.tick);
    }
}

static void
TestRestingChain(void)
{
    Layout layout = OneMonitor(800, 600);
    Rng rng;
    PetEnv env;
    Pet pet;
    int order[8];
    int count = 0;
    int prev = -1;

    RngSeed(&rng, 1);
    env = MakeEnv(&layout, &rng);

    /* Far from every edge and asleep-proof: it will not wake up. */
    pet = RestingPet(100, 100, START_TIME + 1000000);

    for (int i = 0; i < 200; i++) {
        PetFrame frame = PetStep(&pet, &env);

        if (frame.state != prev) {
            assert(count < 8);
            order[count++] = frame.state;
            prev = frame.state;
        }
    }

    assert(count == 5);
    assert(order[0] == NEKO_STOP);
    assert(order[1] == NEKO_JARE);
    assert(order[2] == NEKO_KAKI);
    assert(order[3] == NEKO_AKUBI);
    assert(order[4] == NEKO_SLEEP);

    /* a sleeping cat stays asleep */
    for (int i = 0; i < 1000; i++) {
        PetFrame frame = PetStep(&pet, &env);

        assert(frame.state == NEKO_SLEEP);
    }
}

static void
TestWakeAndWalk(void)
{
    Layout layout = OneMonitor(800, 600);
    Rng rng;
    PetEnv env;
    Pet pet;
    int order[16];
    int count = 0;
    int prev = -1;
    int arrived = 0;

    RngSeed(&rng, 1);
    env = MakeEnv(&layout, &rng);

    pet = RestingPet(100, 100, START_TIME + 1000000);
    pet.state = NEKO_SLEEP;

    /* The cat is placed in the middle of the screen with a target. */
    PetForceTarget(&pet, &env, 700, 500);

    for (int i = 0; i < 300; i++) {
        PetFrame frame = PetStep(&pet, &env);

        if (frame.state != prev && count < 16) {
            order[count++] = frame.state;
            prev = frame.state;
        }

        if (pet.waiting) {
            arrived = 1;
            break;
        }
    }

    assert(arrived);
    assert(abs(pet.x - 700) <= 2);
    assert(abs(pet.y - 500) <= 2);

    /* asleep -> surprised -> walking */
    assert(count >= 3);
    assert(order[0] == NEKO_SLEEP);
    assert(order[1] == NEKO_AWAKE);
    assert(IsMoving(order[2]));
}

static void
TestScratchWall(void)
{
    Layout layout = OneMonitor(800, 600);
    Rng rng;
    PetEnv env;
    Pet pet;
    int scratched = 0;

    RngSeed(&rng, 1);
    env = MakeEnv(&layout, &rng);

    pet = RestingPet(100, 100, START_TIME + 1000000);

    /* A target in the top-left corner: the cat scratches the top wall. */
    PetForceTarget(&pet, &env, 0, 0);

    for (int i = 0; i < 400; i++) {
        PetFrame frame = PetStep(&pet, &env);

        if (frame.state == NEKO_U_TOGI) {
            scratched = 1;
        }
    }

    assert(scratched);
}

static void
TestBed(void)
{
    Layout layout = OneMonitor(800, 600);
    Rng rng;
    PetEnv env;
    Pet pet;
    int visited = 0;

    /* with a bed, the cat sometimes goes to it and rests there */
    RngSeed(&rng, 7);
    env = MakeEnv(&layout, &rng);
    env.bed_enabled = 1;
    env.bed_x = 300;
    env.bed_y = 200;
    PetInit(&pet, &env);

    for (int i = 0; i < LONG_RUN; i++) {
        env.now = TimeAtStep(i);
        PetStep(&pet, &env);

        if (pet.going_to_bed && pet.waiting &&
            abs(pet.x - 300) <= 2 && abs(pet.y - 200) <= 2) {
            visited = 1;
        }
    }

    assert(visited);

    /* without a bed, the cat never heads for it */
    RngSeed(&rng, 7);
    env = MakeEnv(&layout, &rng);
    env.bed_x = 300;
    env.bed_y = 200;
    PetInit(&pet, &env);

    for (int i = 0; i < LONG_RUN; i++) {
        env.now = TimeAtStep(i);
        PetStep(&pet, &env);

        assert(!pet.going_to_bed);
    }
}

static void
TestZoomies(void)
{
    Layout layout = OneMonitor(800, 600);
    Rng rng;
    PetEnv env;
    Pet pet;
    int started = 0;
    int ended = 0;

    RngSeed(&rng, 3);
    env = MakeEnv(&layout, &rng);
    PetInit(&pet, &env);

    for (int i = 0; i < LONG_RUN; i++) {
        env.now = TimeAtStep(i);
        PetStep(&pet, &env);

        if (pet.zoomies) {
            started = 1;
        } else if (started) {
            ended = 1;
        }
    }

    assert(started);
    assert(ended);
}

static void
TestSharedBed(void)
{
    Layout layout = OneMonitor(800, 600);
    Rng rng;
    PetEnv env;
    Pet pets[3];
    int visited[3] = { 0, 0, 0 };

    RngSeed(&rng, 5);
    env = MakeEnv(&layout, &rng);
    env.bed_enabled = 1;
    env.bed_x = 300;
    env.bed_y = 200;
    InitHerd(pets, 3, &env);

    for (int i = 0; i < LONG_RUN; i++) {
        int on_bed = 0;

        env.now = TimeAtStep(i);
        StepHerd(pets, 3, &env);

        for (int c = 0; c < 3; c++) {
            assert(pets[c].x >= 0 && pets[c].x <= 800 - BITMAP_WIDTH);
            assert(pets[c].y >= 0 && pets[c].y <= 600 - BITMAP_HEIGHT);

            if (pets[c].going_to_bed) {
                on_bed++;

                if (pets[c].waiting &&
                    abs(pets[c].x - 300) <= 2 && abs(pets[c].y - 200) <= 2) {
                    visited[c] = 1;
                }
            }
        }

        /* the bed is never claimed by two cats at once */
        assert(on_bed <= 1);
    }

    /* but every cat gets its turn */
    for (int c = 0; c < 3; c++) {
        assert(visited[c]);
    }
}

static void
TestVisits(void)
{
    Layout layout = OneMonitor(800, 600);
    Rng rng;
    PetEnv env;
    Pet pets[2];
    int visits = 0;

    RngSeed(&rng, 9);
    env = MakeEnv(&layout, &rng);
    InitHerd(pets, 2, &env);

    for (int i = 0; i < LONG_RUN; i++) {
        env.now = TimeAtStep(i);

        for (int c = 0; c < 2; c++) {
            PetPeer peers[MAX_CATS];
            int was_visiting = pets[c].visiting;

            StepCat(pets, 2, c, &env, peers);

            if (!was_visiting && pets[c].visiting) {
                visits++;

                /* the spot is right beside the other cat */
                assert(abs(pets[c].target_x - peers[0].x) == BITMAP_WIDTH);
                assert(pets[c].target_y == peers[0].y);
            }
        }
    }

    assert(visits > 0);
}

static void
TestNoVisitsAlone(void)
{
    Layout layout = OneMonitor(800, 600);
    Rng rng;
    PetEnv env;
    Pet pet;

    RngSeed(&rng, 13);
    env = MakeEnv(&layout, &rng);
    PetInit(&pet, &env);

    for (int i = 0; i < LONG_RUN; i++) {
        env.now = TimeAtStep(i);
        PetStep(&pet, &env);

        assert(!pet.visiting);
    }
}

/* An environment in which the cat sees exactly one other cat. */
static PetEnv
EnvWithPeer(const Layout *layout, Rng *rng, const PetPeer *peer)
{
    PetEnv env = MakeEnv(layout, rng);

    env.peers = peer;
    env.peer_count = 1;

    return env;
}

static void
TestWakeByVisitor(void)
{
    Layout layout = OneMonitor(800, 600);
    Rng rng;
    PetPeer knocking = { .x = 132, .y = 100, .knocking = 1 };
    PetPeer quiet = { .x = 132, .y = 100 };
    PetPeer far_away = { .x = 600, .y = 100, .knocking = 1 };
    PetEnv env;
    Pet pet;

    RngSeed(&rng, 1);

    /* a visitor knocking right next to a sleeping cat wakes it */
    env = EnvWithPeer(&layout, &rng, &knocking);
    pet = RestingPet(100, 100, START_TIME + 1000000);
    pet.state = NEKO_SLEEP;
    PetStep(&pet, &env);
    assert(pet.state != NEKO_SLEEP);

    /* a visitor that does not knock leaves it asleep */
    env = EnvWithPeer(&layout, &rng, &quiet);
    pet = RestingPet(100, 100, START_TIME + 1000000);
    pet.state = NEKO_SLEEP;
    for (int i = 0; i < 500; i++) {
        PetStep(&pet, &env);
        assert(pet.state == NEKO_SLEEP);
    }

    /* and so does one that knocks too far away to be heard */
    env = EnvWithPeer(&layout, &rng, &far_away);
    pet = RestingPet(100, 100, START_TIME + 1000000);
    pet.state = NEKO_SLEEP;
    for (int i = 0; i < 500; i++) {
        PetStep(&pet, &env);
        assert(pet.state == NEKO_SLEEP);
    }
}

static void
TestZoomiesAreCatching(void)
{
    Layout layout = OneMonitor(800, 600);
    Rng rng;
    PetPeer near_runner = { .x = 132, .y = 100, .zoomies = 1 };
    PetPeer far_runner = { .x = 600, .y = 100, .zoomies = 1 };
    PetEnv env;
    Pet pet;
    int joined = 0;

    RngSeed(&rng, 2);

    /* a resting cat next to a running one joins in */
    env = EnvWithPeer(&layout, &rng, &near_runner);
    pet = RestingPet(100, 100, START_TIME + 1000000);
    for (int i = 0; i < 500 && !joined; i++) {
        PetStep(&pet, &env);
        joined = pet.zoomies;
    }
    assert(joined);

    /* a runner far away does not interest it */
    env = EnvWithPeer(&layout, &rng, &far_runner);
    pet = RestingPet(100, 100, START_TIME + 1000000);
    for (int i = 0; i < 500; i++) {
        PetStep(&pet, &env);
        assert(!pet.zoomies);
    }

    /* a cat that has just finished running needs a rest first */
    env = EnvWithPeer(&layout, &rng, &near_runner);
    pet = RestingPet(100, 100, START_TIME + 1000000);
    pet.zoomies_ready_time = START_TIME + 1000;
    for (int i = 0; i < 500; i++) {
        PetStep(&pet, &env);
        assert(!pet.zoomies);
    }
}

static void
TestZoomiesCooldown(void)
{
    Layout layout = OneMonitor(800, 600);
    Rng rng;
    PetEnv env;
    Pet pet;

    RngSeed(&rng, 3);
    env = MakeEnv(&layout, &rng);

    pet = RestingPet(100, 100, START_TIME + 1000000);
    pet.zoomies = 1;
    pet.zoomies_end_time = START_TIME - 1;

    PetStep(&pet, &env);

    assert(!pet.zoomies);
    assert(pet.zoomies_ready_time > START_TIME);
}

static void
TestSocialLife(void)
{
    Layout layout = OneMonitor(800, 600);
    Rng rng;
    PetEnv env;
    Pet pets[3];
    int arrivals = 0;
    int knocks = 0;
    int chases = 0;

    RngSeed(&rng, 21);
    env = MakeEnv(&layout, &rng);
    InitHerd(pets, 3, &env);

    for (int i = 0; i < LONG_RUN; i++) {
        env.now = TimeAtStep(i);

        for (int c = 0; c < 3; c++) {
            PetPeer peers[MAX_CATS];
            int was_waiting = pets[c].waiting;
            int was_visiting = pets[c].visiting;
            int was_running = pets[c].zoomies;
            time_t old_knock = pets[c].knock_until;

            StepCat(pets, 3, c, &env, peers);

            assert(pets[c].x >= 0 && pets[c].x <= 800 - BITMAP_WIDTH);
            assert(pets[c].y >= 0 && pets[c].y <= 600 - BITMAP_HEIGHT);

            /* a visitor sits down next to someone */
            if (!was_waiting && pets[c].waiting && pets[c].visiting) {
                arrivals++;
                if (pets[c].knock_until != old_knock) {
                    knocks++;
                }
            }

            /* only a game wakes the neighbours: no game, no knocking */
            if (pets[c].knock_until != old_knock) {
                assert(pets[c].zoomies);
            }

            /* a running cat dashes towards another cat */
            if (was_running && !was_visiting && pets[c].visiting) {
                chases++;
            }
        }
    }

    assert(arrivals > 20);

    /* some visits turn into a game that wakes the neighbours, not all */
    assert(knocks > 0);
    assert(knocks < arrivals);

    assert(chases > 100);
}

int
main(void)
{
    TestRng();
    TestInit();
    TestStaysOnScreen();
    TestEmptyZones();
    TestTargetOutsideScreen();
    TestScaledSprite();
    TestDeterminism();
    TestRestingChain();
    TestWakeAndWalk();
    TestScratchWall();
    TestBed();
    TestZoomies();
    TestSharedBed();
    TestVisits();
    TestNoVisitsAlone();
    TestWakeByVisitor();
    TestZoomiesAreCatching();
    TestZoomiesCooldown();
    TestSocialLife();

    printf("pet tests passed\n");

    return 0;
}
