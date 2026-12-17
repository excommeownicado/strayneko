#include "pet.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define PET_MAX_TICK 9999

#define NEKO_STOP_TIME 4
#define NEKO_JARE_TIME 10
#define NEKO_KAKI_TIME 4
#define NEKO_AKUBI_TIME 6
#define NEKO_AWAKE_TIME 3
#define NEKO_TOGI_TIME 10

#define ZOOMIES_SECONDS 50

/* Chance, in percent, that a cat which would otherwise stay put goes to
 visit another cat instead (only when there are other cats). */
#define VISIT_PERCENT 60

/* How the cats react to each other. Chances are in percent. */
#define KNOCK_SECONDS 2       /* a game wakes the neighbours for this long */
#define WAKE_RANGE 2          /* in sprite sizes */
#define PLAY_PERCENT 40       /* an arriving visitor starts zoomies */
#define JOIN_RANGE 3          /* in sprite sizes */
#define JOIN_PERCENT 8        /* per tick, for a resting cat */
#define JOIN_PERCENT_ASLEEP 2 /* per tick, for a sleeping cat */
#define CHASE_PERCENT 50      /* zoomies target: next to another cat */
#define ZOOMIES_COOLDOWN_SECONDS 60

#define PET_LOG(env, ...)               \
    do {                                \
        if ((env)->log_fn != NULL) {    \
            (env)->log_fn(__VA_ARGS__); \
        }                               \
    } while (0)

/* sin(3*pi/8) and sin(pi/8): thresholds between the eight walking
 *  directions. */
static const double SinPiPer8Times3 = 0.92387953251128674;
static const double SinPiPer8 = 0.38268343236508978;

/* ---- random numbers ---- */

static unsigned long long
RngNext(Rng *rng)
{
    unsigned long long z = (rng->state += 0x9E3779B97F4A7C15ULL);

    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;

    return z ^ (z >> 31);
}

void
RngSeed(Rng *rng, unsigned long long seed)
{
    rng->state = seed;
}

int
RngRange(Rng *rng, int count)
{
    if (count <= 1) {
        return 0;
    }

    return (int)(RngNext(rng) % (unsigned long long)count);
}

/* ---- helpers ---- */

static int
ClampInt(int value, int min, int max)
{
    if (value < min) {
        return min;
    }
    return value > max ? max : value;
}

static void
SetState(Pet *pet, int state)
{
    if (state < 0 || state >= NEKO_STATE_COUNT) {
        return;
    }

    pet->tick_count = 0;
    pet->state_count = 0;
    pet->state = state;
}

static void
Tick(Pet *pet)
{
    if (++pet->tick_count >= PET_MAX_TICK) {
        pet->tick_count = 0;
    }

    if (pet->tick_count % 2 == 0) {
        if (pet->state_count < PET_MAX_TICK) {
            pet->state_count++;
        }
    }
}

/* Picks the walking state that matches the current movement vector. */
static void
UpdateDirection(Pet *pet)
{
    int new_state;

    if (pet->move_dx == 0 && pet->move_dy == 0) {
        new_state = NEKO_STOP;
    } else {
        double large_x = (double)pet->move_dx;
        double large_y = (double)(-pet->move_dy);
        double length = sqrt(large_x * large_x + large_y * large_y);
        double sin_theta;

        if (length == 0) {
            return;
        }
        sin_theta = large_y / length;

        if (pet->move_dx > 0) {
            if (sin_theta >= SinPiPer8Times3) {
                new_state = NEKO_U_MOVE;
            } else if (sin_theta > SinPiPer8) {
                new_state = NEKO_UR_MOVE;
            } else if (sin_theta > -SinPiPer8) {
                new_state = NEKO_R_MOVE;
            } else if (sin_theta > -SinPiPer8Times3) {
                new_state = NEKO_DR_MOVE;
            } else {
                new_state = NEKO_D_MOVE;
            }
        } else {
            if (sin_theta >= SinPiPer8Times3) {
                new_state = NEKO_U_MOVE;
            } else if (sin_theta > SinPiPer8) {
                new_state = NEKO_UL_MOVE;
            } else if (sin_theta > -SinPiPer8) {
                new_state = NEKO_L_MOVE;
            } else if (sin_theta > -SinPiPer8Times3) {
                new_state = NEKO_DL_MOVE;
            } else {
                new_state = NEKO_D_MOVE;
            }
        }
    }

    if (pet->state != new_state) {
        SetState(pet, new_state);
    }
}

/* ---- screen geometry ---- */

/* If the target is at the edge of a monitor, returns the matching
 *  "scratching the wall" state, otherwise -1. */
static int
TargetEdgeState(const Pet *pet, const PetEnv *env)
{
    int monitor = FindMonitorFor(env->layout, pet->target_x, pet->target_y);
    MonitorBounds bounds;

    if (monitor < 0) {
        monitor = FindMonitorFor(env->layout,
                                 pet->x + env->sprite_width / 2,
                                 pet->y + env->sprite_height / 2);
    }

    if (monitor < 0) {
        monitor = 0;
    }

    bounds = GetMonitorBounds(env->layout, monitor,
                              env->sprite_width, env->sprite_height);

    if (pet->target_y == bounds.min_y) {
        return NEKO_U_TOGI;
    }

    if (pet->target_y == bounds.max_y) {
        return NEKO_D_TOGI;
    }

    if (pet->target_x == bounds.min_x) {
        return NEKO_L_TOGI;
    }

    if (pet->target_x == bounds.max_x) {
        return NEKO_R_TOGI;
    }

    return -1;
}

static void
ClampTarget(Pet *pet, const PetEnv *env)
{
    int monitor = ConfinedMonitor(env->layout);
    int old_x = pet->target_x;
    int old_y = pet->target_y;
    MonitorBounds bounds;

    if (monitor < 0) {
        monitor = FindMonitorFor(env->layout, pet->target_x, pet->target_y);
    }

    if (monitor < 0) {
        monitor = FindMonitorFor(env->layout,
                                 pet->x + env->sprite_width / 2,
                                 pet->y + env->sprite_height / 2);
    }

    if (monitor < 0) {
        monitor = 0;
    }

    bounds = GetMonitorBounds(env->layout, monitor,
                              env->sprite_width, env->sprite_height);

    pet->target_x = ClampInt(pet->target_x, bounds.min_x, bounds.max_x);
    pet->target_y = ClampInt(pet->target_y, bounds.min_y, bounds.max_y);

    if (pet->target_x != old_x || pet->target_y != old_y) {
        PET_LOG(env, "ClampTarget: (%d,%d) -> (%d,%d) on monitor %d\n",
                old_x, old_y, pet->target_x, pet->target_y, monitor);
    }
}

/* Keeps the cat on its monitor. Returns 1 if the position was changed. */
static int
ConstrainToMonitor(Pet *pet, const PetEnv *env)
{
    int monitor = ConfinedMonitor(env->layout);
    int old_x = pet->x;
    int old_y = pet->y;
    MonitorBounds bounds;

    /* With several monitors and no restriction the cat may roam freely. */
    if (monitor < 0) {
        return 0;
    }

    bounds = GetMonitorBounds(env->layout, monitor,
                              env->sprite_width, env->sprite_height);

    pet->x = ClampInt(pet->x, bounds.min_x, bounds.max_x);
    pet->y = ClampInt(pet->y, bounds.min_y, bounds.max_y);

    return pet->x != old_x || pet->y != old_y;
}

/* ---- choosing where to go ---- */

static void
PickTargetOnMonitor(Pet *pet, const PetEnv *env, int monitor)
{
    MonitorBounds bounds = GetMonitorBounds(env->layout, monitor,
                                            env->sprite_width,
                                            env->sprite_height);

    pet->target_x = bounds.min_x +
                    RngRange(env->rng, bounds.max_x - bounds.min_x + 1);
    pet->target_y = bounds.min_y +
                    RngRange(env->rng, bounds.max_y - bounds.min_y + 1);

    PET_LOG(env, "PickRandomTarget: monitor=%d target=(%d,%d)\n",
            monitor, pet->target_x, pet->target_y);
}

static void
PickRandomTarget(Pet *pet, const PetEnv *env)
{
    int monitor = ConfinedMonitor(env->layout);

    if (monitor < 0) {
        monitor = RngRange(env->rng, env->layout->count);
    }

    PickTargetOnMonitor(pet, env, monitor);
}

/* When the cat may roam over several monitors, it must not walk through
 * the empty areas between them (monitors of different sizes, gaps). If the
 * straight way to the target is not covered by monitors, the cat goes to a
 * random spot of its own monitor instead, which is always reachable. */
static void
AvoidEmptyZones(Pet *pet, const PetEnv *env)
{
    int monitor;

    if (ConfinedMonitor(env->layout) >= 0 ||
        PathClear(env->layout, pet->x, pet->y, pet->target_x, pet->target_y,
                  env->sprite_width, env->sprite_height)) {
        return;
    }

    monitor = FindMonitorFor(env->layout, pet->x, pet->y);
    if (monitor < 0) {
        monitor = FindMonitorFor(env->layout,
                                 pet->x + env->sprite_width / 2,
                                 pet->y + env->sprite_height / 2);
    }
    if (monitor < 0) {
        monitor = 0;
    }

    PET_LOG(env, "AvoidEmptyZones: no way to (%d,%d), staying on monitor %d\n",
            pet->target_x, pet->target_y, monitor);

    PickTargetOnMonitor(pet, env, monitor);
    pet->going_to_bed = 0;
    pet->visiting = 0;
}

static void
PickNearbyTarget(Pet *pet, const PetEnv *env, int radius)
{
    for (int tries = 0; tries < 100; tries++) {
        int x = pet->x + RngRange(env->rng, radius * 2 + 1) - radius;
        int y = pet->y + RngRange(env->rng, radius * 2 + 1) - radius;

        if (RectOnMonitor(env->layout, x, y, env->sprite_width, env->sprite_height)) {
            pet->target_x = x;
            pet->target_y = y;
            PET_LOG(env, "PickNearbyTarget: target=(%d,%d) tries=%d\n",
                    x, y, tries + 1);
            return;
        }
    }

    PickRandomTarget(pet, env);
    PET_LOG(env, "PickNearbyTarget: fallback target=(%d,%d)\n",
            pet->target_x, pet->target_y);
}

/* The bed holds one cat at a time: it is taken while another cat is on
 *  its way there or resting on it. */
static int
BedIsFree(const PetEnv *env)
{
    for (int i = 0; i < env->peer_count; i++) {
        if (env->peers[i].going_to_bed) {
            return 0;
        }
    }

    return 1;
}

/* Picks a spot right next to another cat, on a random side. */
static void
PickVisitTarget(Pet *pet, const PetEnv *env)
{
    const PetPeer *host;
    int side;
    int x;

    if (env->peer_count <= 0) {
        return;
    }

    host = &env->peers[RngRange(env->rng, env->peer_count)];
    side = RngRange(env->rng, 2) ? 1 : -1;
    x = host->x + side * env->sprite_width;

    /* No room on that side (screen edge): sit on the other one. */
    if (!RectOnMonitor(env->layout, x, host->y,
                       env->sprite_width, env->sprite_height)) {
        x = host->x - side * env->sprite_width;
    }

    pet->target_x = x;
    pet->target_y = host->y;
    pet->visiting = 1;

    PET_LOG(env, "PickVisitTarget: target=(%d,%d)\n", x, host->y);
}

static void
StartZoomies(Pet *pet, const PetEnv *env)
{
    pet->zoomies = 1;
    pet->zoomies_end_time = env->now + ZOOMIES_SECONDS;
}

static int
PeerIsNear(const Pet *pet, const PetPeer *peer, const PetEnv *env, int range)
{
    return abs(peer->x - pet->x) <= range * env->sprite_width &&
           abs(peer->y - pet->y) <= range * env->sprite_height;
}

/* A resting cat notices the others: a visitor knocking next to a sleeping
 *  cat wakes it, and zoomies nearby are catching. */
static void
ReactToPeers(Pet *pet, const PetEnv *env)
{
    int asleep = pet->state == NEKO_SLEEP;

    for (int i = 0; i < env->peer_count; i++) {
        const PetPeer *peer = &env->peers[i];

        if (asleep && peer->knocking &&
            PeerIsNear(pet, peer, env, WAKE_RANGE)) {
            PET_LOG(env, "ReactToPeers: woken by a visitor\n");
            pet->next_move_time = env->now;
            return;
        }

        if (peer->zoomies && !pet->zoomies &&
            env->now >= pet->zoomies_ready_time &&
            PeerIsNear(pet, peer, env, JOIN_RANGE) &&
            RngRange(env->rng, 100) <
                (asleep ? JOIN_PERCENT_ASLEEP : JOIN_PERCENT)) {
            PET_LOG(env, "ReactToPeers: joining the zoomies\n");
            StartZoomies(pet, env);
            pet->next_move_time = env->now;
            return;
        }
    }
}

/* A visitor has just sat down next to another cat: the visit may turn
 *  into a game of zoomies. Only a game wakes the neighbours up; a quiet
 *  visit leaves sleeping and resting cats alone. */
static void
ArriveAsVisitor(Pet *pet, const PetEnv *env)
{
    if (!pet->zoomies && env->now >= pet->zoomies_ready_time &&
        RngRange(env->rng, 100) < PLAY_PERCENT) {
        StartZoomies(pet, env);
    }

    if (pet->zoomies) {
        pet->knock_until = env->now + KNOCK_SECONDS;
    }
}

/* Decides what the cat does after resting: visit the bed (if nobody is
 *  using it), take a short walk, cross the screen, visit another cat or
 *  stay put. During the zoomies it dashes around, often after another
 *  cat. Sometimes starts the zoomies. */
static void
ChooseTarget(Pet *pet, const PetEnv *env)
{
    if (pet->zoomies) {
        if (env->peer_count > 0 && RngRange(env->rng, 100) < CHASE_PERCENT) {
            PickVisitTarget(pet, env);
        } else {
            PickRandomTarget(pet, env);
        }
    } else {
        int r = RngRange(env->rng, 100);

        if (env->bed_enabled && r < 15 && BedIsFree(env)) {
            /* The bed position is its top-left corner, like the cat's. */
            pet->target_x = env->bed_x;
            pet->target_y = env->bed_y;
            pet->going_to_bed = 1;
        } else if (r < (env->bed_enabled ? 55 : 40)) {
            PickNearbyTarget(pet, env, 300 * env->sprite_width / BITMAP_WIDTH);
        } else if (r < (env->bed_enabled ? 85 : 70)) {
            PickRandomTarget(pet, env);
        } else if (env->peer_count > 0 &&
                   RngRange(env->rng, 100) < VISIT_PERCENT) {
            PickVisitTarget(pet, env);
        } else {
            pet->target_x = pet->x;
            pet->target_y = pet->y;
        }
    }

    if (!pet->zoomies && env->now >= pet->zoomies_ready_time &&
        RngRange(env->rng, 100) < 5) {
        StartZoomies(pet, env);
    }

    PET_LOG(env, "ChooseTarget: target=(%d,%d) going_to_bed=%d zoomies=%d pet=(%d,%d)\n",
            pet->target_x, pet->target_y, pet->going_to_bed,
            pet->zoomies, pet->x, pet->y);

    ClampTarget(pet, env);
    AvoidEmptyZones(pet, env);
}

/* ---- thinking: target and movement vector ---- */

static long long
IdleDelay(const Pet *pet, const PetEnv *env)
{
    long long delay =
        env->min_wait + RngRange(env->rng, env->max_wait - env->min_wait + 1);

    if (pet->going_to_bed) {
        delay *= 2;
    }

    if (pet->zoomies) {
        delay = 1 + RngRange(env->rng, 3);
    }

    return delay;
}

static void
StartWaiting(Pet *pet, const PetEnv *env)
{
    if (pet->visiting) {
        ArriveAsVisitor(pet, env);
    }

    pet->waiting = 1;
    pet->next_move_time = env->now + IdleDelay(pet, env);
    pet->move_dx = 0;
    pet->move_dy = 0;

    if (pet->state != NEKO_STOP) {
        SetState(pet, NEKO_STOP);
    }
}

/* Decides the target (when idle time is over) and the movement vector
 *  for this tick. */
static void
Think(Pet *pet, const PetEnv *env)
{
    const int reach_distance = 2;
    double large_x;
    double large_y;
    double squared_length;

    PET_LOG(env, "Think: target=(%d,%d) pet=(%d,%d) waiting=%d zoomies=%d\n",
            pet->target_x, pet->target_y, pet->x, pet->y,
            pet->waiting, pet->zoomies);

    if (pet->zoomies && env->now > pet->zoomies_end_time) {
        pet->zoomies = 0;
        pet->zoomies_ready_time = env->now + ZOOMIES_COOLDOWN_SECONDS;
    }

    if (pet->waiting) {
        ReactToPeers(pet, env);

        if (env->now < pet->next_move_time) {
            pet->move_dx = 0;
            pet->move_dy = 0;
            return;
        }

        pet->waiting = 0;
        pet->going_to_bed = 0;
        pet->visiting = 0;
        ChooseTarget(pet, env);
    }

    /* The cat has reached the target when its top-left corner is within
     *      tolerance. This also covers the cat being clamped at a screen edge. */
    if (!pet->waiting &&
        abs(pet->target_x - pet->x) <= reach_distance &&
        abs(pet->target_y - pet->y) <= reach_distance) {
        StartWaiting(pet, env);
        return;
    }

    large_x = (double)(pet->target_x - pet->x);
    large_y = (double)(pet->target_y - pet->y);
    squared_length = large_x * large_x + large_y * large_y;

    if (squared_length != 0.0) {
        double length = sqrt(squared_length);

        if (length <= env->speed) {
            pet->move_dx = (int)large_x;
            pet->move_dy = (int)large_y;
        } else {
            pet->move_dx = (int)((env->speed * large_x) / length);
            pet->move_dy = (int)((env->speed * large_y) / length);
        }

        if (pet->move_dx == 0 && pet->move_dy == 0) {
            pet->move_dx = large_x > 0 ? 1 : (large_x < 0 ? -1 : 0);
            pet->move_dy = large_y > 0 ? 1 : (large_y < 0 ? -1 : 0);
            if (pet->move_dx == 0 && pet->move_dy == 0) {
                pet->move_dx = 1;
            }
            PET_LOG(env, "Think: forced minimal move=(%d,%d) for vector=(%.2f,%.2f)\n",
                    pet->move_dx, pet->move_dy, large_x, large_y);
        }
    } else {
        pet->move_dx = 0;
        pet->move_dy = 0;
    }

    /* A zero movement vector means the target is reached; don't get stuck. */
    if (!pet->waiting && pet->move_dx == 0 && pet->move_dy == 0) {
        StartWaiting(pet, env);
        return;
    }

    PET_LOG(env, "Think: vector=(%.2f,%.2f) speed=%.2f move=(%d,%d)\n",
            large_x, large_y, env->speed, pet->move_dx, pet->move_dy);
}

/* ---- state machine ---- */

/* After sitting still: scratch the wall if the cat is standing at a screen
 *  edge, otherwise lick its paw. */
static int
ChooseStopNextState(const Pet *pet, const PetEnv *env)
{
    int max_x = env->screen_width > env->sprite_width
                    ? env->screen_width - env->sprite_width
                    : 0;

    int max_y = env->screen_height > env->sprite_height
                    ? env->screen_height - env->sprite_height
                    : 0;

    int edge_state = TargetEdgeState(pet, env);

    if (edge_state >= 0) {
        PET_LOG(env, "NEKO_STOP: target at monitor edge, selecting state=%d\n",
                edge_state);
        return edge_state;
    }

    if (pet->move_dx < 0 && pet->x <= 0) {
        return NEKO_L_TOGI;
    }
    if (pet->move_dx > 0 && pet->x >= max_x) {
        return NEKO_R_TOGI;
    }
    if (pet->move_dy < 0 && pet->y <= 0) {
        return NEKO_U_TOGI;
    }
    if (pet->move_dy > 0 && pet->y >= max_y) {
        return NEKO_D_TOGI;
    }

    return NEKO_JARE;
}

/* Resting states. After `duration` half-ticks in a state the cat moves to
 *  `next` (or to whatever `choose_next` returns, if set). duration == 0 means
 *  "stay in this state until the cat starts moving".
 *  Every state in this table wakes up as soon as the cat gets a target. */
typedef struct {
    int duration;
    int next;
    int (*choose_next)(const Pet *pet, const PetEnv *env);
} StateDef;

static const StateDef StateTable[NEKO_STATE_COUNT] = {
    [NEKO_STOP] = { NEKO_STOP_TIME, NEKO_JARE, ChooseStopNextState },
    [NEKO_JARE] = { NEKO_JARE_TIME, NEKO_KAKI, NULL },
    [NEKO_KAKI] = { NEKO_KAKI_TIME, NEKO_AKUBI, NULL },
    [NEKO_AKUBI] = { NEKO_AKUBI_TIME, NEKO_SLEEP, NULL },
    [NEKO_SLEEP] = { 0, NEKO_SLEEP, NULL },
    [NEKO_U_TOGI] = { NEKO_TOGI_TIME, NEKO_KAKI, NULL },
    [NEKO_D_TOGI] = { NEKO_TOGI_TIME, NEKO_KAKI, NULL },
    [NEKO_L_TOGI] = { NEKO_TOGI_TIME, NEKO_KAKI, NULL },
    [NEKO_R_TOGI] = { NEKO_TOGI_TIME, NEKO_KAKI, NULL },
};

static int
IsMovingState(int state)
{
    return state >= NEKO_U_MOVE && state <= NEKO_DR_MOVE;
}

/* Advances the state machine by one tick. */
static void
UpdateState(Pet *pet, const PetEnv *env)
{
    /* The position that was drawn this tick. */
    const int start_x = pet->x;
    const int start_y = pet->y;
    const StateDef *def;
    int next;

    if (pet->state < 0 || pet->state >= NEKO_STATE_COUNT) {
        SetState(pet, NEKO_STOP);
        return;
    }

    /* The short "surprised" pose before the cat starts walking. */
    if (pet->state == NEKO_AWAKE) {
        if (pet->state_count >= NEKO_AWAKE_TIME) {
            UpdateDirection(pet);
        }
        return;
    }

    /* Walking: take one step; stop if the screen edge blocked us. */
    if (IsMovingState(pet->state)) {
        pet->x += pet->move_dx;
        pet->y += pet->move_dy;
        UpdateDirection(pet);
        if (ConstrainToMonitor(pet, env) &&
            pet->x == start_x && pet->y == start_y) {
            SetState(pet, NEKO_STOP);
        } else if (ConfinedMonitor(env->layout) < 0 &&
                   !RectCovered(env->layout, pet->x, pet->y,
                                env->sprite_width, env->sprite_height)) {
            /* Never step onto an empty area: stand still where we are. */
            pet->x = start_x;
            pet->y = start_y;
            pet->target_x = start_x;
            pet->target_y = start_y;
            SetState(pet, NEKO_STOP);
        }
        return;
    }

    /* Everything else is a resting state described by the table. */
    if (pet->move_dx != 0 || pet->move_dy != 0) {
        SetState(pet, NEKO_AWAKE);
        return;
    }

    def = &StateTable[pet->state];

    if (def->duration == 0 || pet->state_count < def->duration) {
        return;
    }

    next = def->choose_next ? def->choose_next(pet, env) : def->next;
    SetState(pet, next);
}

/* ---- public interface ---- */

void
PetInit(Pet *pet, const PetEnv *env)
{
    memset(pet, 0, sizeof(*pet));

    PickRandomTarget(pet, env);

    pet->x = pet->target_x;
    pet->y = pet->target_y;
    pet->waiting = 1;
    pet->next_move_time = env->now;
    SetState(pet, NEKO_STOP);
}

void
PetForceTarget(Pet *pet, const PetEnv *env, int x, int y)
{
    pet->x = env->screen_width / 2;
    pet->y = env->screen_height / 2;
    pet->target_x = x;
    pet->target_y = y;
    ClampTarget(pet, env);
    pet->waiting = 0;

    PET_LOG(env, "PetForceTarget: target=(%d,%d) start=(%d,%d)\n",
            pet->target_x, pet->target_y, pet->x, pet->y);
}

PetFrame
PetStep(Pet *pet, const PetEnv *env)
{
    PetFrame frame;

    Think(pet, env);

    /* The frame shown this tick is the one decided before the state moves on. */
    frame.state = pet->state;
    frame.x = pet->x;
    frame.y = pet->y;
    frame.tick = pet->state != NEKO_SLEEP
                     ? pet->tick_count & 1
                     : (pet->tick_count >> 2) & 1;

    Tick(pet);
    UpdateState(pet, env);

    return frame;
}

PetPeer
PetAsPeer(const Pet *pet, time_t now)
{
    PetPeer peer;

    peer.x = pet->x;
    peer.y = pet->y;
    peer.going_to_bed = pet->going_to_bed;
    peer.zoomies = pet->zoomies;
    peer.knocking = pet->knock_until > now;

    return peer;
}
