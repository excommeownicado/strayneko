#ifndef STRAYNEKO_PET_H
#define STRAYNEKO_PET_H

#include <time.h>

#include "geometry.h"

/* The cat's behaviour. This module is pure logic: it knows nothing about
 X11, has no global state *and never calls time() or rand() itself. */

#define BITMAP_WIDTH 32
#define BITMAP_HEIGHT 32

#define NEKO_STOP 0
#define NEKO_JARE 1
#define NEKO_KAKI 2
#define NEKO_AKUBI 3
#define NEKO_SLEEP 4
#define NEKO_AWAKE 5
#define NEKO_U_MOVE 6
#define NEKO_D_MOVE 7
#define NEKO_L_MOVE 8
#define NEKO_R_MOVE 9
#define NEKO_UL_MOVE 10
#define NEKO_UR_MOVE 11
#define NEKO_DL_MOVE 12
#define NEKO_DR_MOVE 13
#define NEKO_U_TOGI 14
#define NEKO_D_TOGI 15
#define NEKO_L_TOGI 16
#define NEKO_R_TOGI 17

#define NEKO_STATE_COUNT 18

/* Small deterministic random number generator: the same seed always gives
 the same sequence, which *makes behaviour reproducible in tests. */
typedef struct {
    unsigned long long state;
} Rng;

void RngSeed(Rng *rng, unsigned long long seed);

/* Returns a number in [0, count). */
int RngRange(Rng *rng, int count);

/* Optional debug logger (printf-style); may be NULL. */
typedef void (*PetLogFn)(const char *format, ...);

/* What a cat can see of another cat. */
typedef struct {
    int x;
    int y;
    int going_to_bed;   /* on its way to the bed, or resting there */
    int zoomies;        /* running around */
    int knocking;       /* a visitor that has just sat down and may wake
    sleeping neighbours */
} PetPeer;

/* Everything the cat needs to know about the outside world for one step. */
typedef struct {
    const Layout *layout;
    int screen_width;
    int screen_height;

    /* On-screen size of the cat in pixels (BITMAP_WIDTH * scale). */
    int sprite_width;
    int sprite_height;

    int bed_enabled;
    int bed_x;
    int bed_y;

    /* The other cats (not this one). Must show their state at the time of
     t he call, so* a cat that has just moved is seen where it is now.
     May be NULL when peer_count is 0. */
    const PetPeer *peers;
    int peer_count;

    double speed;
    int min_wait;
    int max_wait;

    time_t now;
    Rng *rng;
    PetLogFn log_fn;
} PetEnv;

typedef struct {
    int x;
    int y;
    int target_x;
    int target_y;

    int move_dx;
    int move_dy;

    int tick_count;
    int state_count;
    int state;

    int waiting;
    time_t next_move_time;

    int going_to_bed;

    /* Heading for a spot next to another cat. */
    int visiting;

    int zoomies;
    time_t zoomies_end_time;
    time_t zoomies_ready_time;   /* no new zoomies before this time */
    time_t knock_until;          /* a visitor wakes neighbours until then */
} Pet;

/* What the renderer should draw for the current tick. */
typedef struct {
    int state;
    int x;
    int y;
    int tick;
} PetFrame;

/* Places the cat at a random spot, resting. */
void PetInit(Pet *pet, const PetEnv *env);

/* Debug helper: starts the cat in the middle of the screen walking
 towards the given point. **/
void PetForceTarget(Pet *pet, const PetEnv *env, int x, int y);

/* Advances the cat by one animation tick. */
PetFrame PetStep(Pet *pet, const PetEnv *env);

/* What other cats can see of this one. */
PetPeer PetAsPeer(const Pet *pet, time_t now);

#endif /* STRAYNEKO_PET_H */
