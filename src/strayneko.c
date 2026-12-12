#include "strayneko.h"

#include <poll.h>
#include <stdarg.h>

const char *ClassName = "Strayneko";
char *ProgramName;

NekoView View = {
    .last_sprite = SPRITE_COUNT
};

BedData Bed = {
    .x = 500,
    .y = 500,
    .enabled = False
};

ConfigData Config = {
    .foreground = NULL,
    .background = NULL,
    .interval_time = 0L,
    .speed = 0.0,
    .no_shape = NOTDEFINED,
    .min_wait = 20,
    .max_wait = 150,
    .restrict_monitor = -1
};

Display *theDisplay;
int theScreen;
unsigned int theDepth;
Window theRoot;
Window theWindow;
Window BedWindow;

unsigned int WindowWidth;
unsigned int WindowHeight;

XColor theForegroundColor;
XColor theBackgroundColor;

int Synchronous = False;
volatile sig_atomic_t TerminationRequested = 0;

Bool DontMapped = True;

Layout ScreenLayout = { .restrict_monitor = -1 };

int ForceTargetFlag = 0;
int ForceTargetX = 0;
int ForceTargetY = 0;

#ifdef ENABLE_DEBUG
int DebugMode = 0;

static void
DebugLog(const char *format, ...)
{
    va_list args;

    if (!DebugMode) {
        return;
    }

    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
}
#endif

/* Monotonic time in microseconds; unaffected by clock changes. */
static long long
NowUs(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000000LL + ts.tv_nsec / 1000;
}

/* Waits until deadline_us, handling X events as they arrive so that
 *  dragging the bed is not limited to the animation frame rate.
 *  Returns False if the program should quit. */
static Bool
WaitForNextTick(long long deadline_us)
{
    struct pollfd pfd;

    pfd.fd = ConnectionNumber(theDisplay);
    pfd.events = POLLIN;
    pfd.revents = 0;

    for (;;) {
        long long remaining_us;
        int timeout_ms;

        if (!ProcessEvent()) {
            return False;
        }

        if (TerminationRequested) {
            return True;
        }

        remaining_us = deadline_us - NowUs();
        if (remaining_us <= 0) {
            return True;
        }

        timeout_ms = (int)((remaining_us + 999) / 1000);

        /* EINTR just means a signal (e.g. Ctrl+C) arrived: loop again. */
        if (poll(&pfd, 1, timeout_ms) < 0 && errno != EINTR) {
            perror("poll");
            exit(1);
        }
    }
}

/* Describes the current outside world for the cat. */
static PetEnv
MakePetEnv(Rng *rng)
{
    PetEnv env = {0};

    env.layout = &ScreenLayout;
    env.screen_width = (int)WindowWidth;
    env.screen_height = (int)WindowHeight;
    env.sprite_width = SPRITE_WIDTH;
    env.sprite_height = SPRITE_HEIGHT;

    env.bed_enabled = Bed.enabled;
    env.bed_x = Bed.x;
    env.bed_y = Bed.y;

    /* --speed is given for scale 1; a bigger cat runs proportionally faster. */
    env.speed = Config.speed * Config.scale;
    env.min_wait = Config.min_wait;
    env.max_wait = Config.max_wait;

    env.now = time(NULL);
    env.rng = rng;

    #ifdef ENABLE_DEBUG
    if (DebugMode) {
        env.log_fn = DebugLog;
    }
    #endif

    return env;
}

void
ProcessNeko(void)
{
    Pet pet;
    Rng rng;
    PetEnv env;
    long long next_tick_us;

    RngSeed(&rng, (unsigned long long)time(NULL) ^
    ((unsigned long long)getpid() << 32));

    env = MakePetEnv(&rng);
    PetInit(&pet, &env);

    if (ForceTargetFlag) {
        PetForceTarget(&pet, &env, ForceTargetX, ForceTargetY);
    }

    next_tick_us = NowUs();

    while (!TerminationRequested) {
        PetFrame frame;
        long long now_us;

        env = MakePetEnv(&rng);
        frame = PetStep(&pet, &env);
        DrawNeko(frame.state, frame.x, frame.y, frame.tick);

        if (View.raise_window_delay > 0) {
            View.raise_window_delay--;
        }

        next_tick_us += Config.interval_time;

        /* After a suspend or a long stall, don't try to catch up. */
        now_us = NowUs();
        if (next_tick_us < now_us) {
            next_tick_us = now_us;
        }

        if (!WaitForNextTick(next_tick_us)) {
            break;
        }
    }
}
