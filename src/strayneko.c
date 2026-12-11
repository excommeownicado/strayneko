#include "strayneko.h"

#include <stdarg.h>
#include <poll.h>

const char *ClassName = "Strayneko";
char *ProgramName;

NekoData Neko = {
    .x = 0,
    .y = 0,
    .target_x = 0,
    .target_y = 0,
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

XRRMonitorInfo *Monitors = NULL;
int MonitorCount = 0;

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
#else
#define DebugLog(...) ((void)0)
#endif

double SinPiPer8Times3;
double SinPiPer8;

static int
GetTargetEdgeTogiState(void)
{
    int monitor;
    MonitorBounds bounds;

    if (MonitorCount <= 0) {
        bounds.min_x = 0;
        bounds.min_y = 0;
        bounds.max_x = WindowWidth > BITMAP_WIDTH
            ? WindowWidth - BITMAP_WIDTH
            : 0;
        bounds.max_y = WindowHeight > BITMAP_HEIGHT
            ? WindowHeight - BITMAP_HEIGHT
            : 0;
    } else {
        monitor = FindMonitorFor(Neko.target_x, Neko.target_y);

        if (monitor < 0) {
            monitor = FindMonitorFor(
                Neko.x + BITMAP_WIDTH / 2,
                Neko.y + BITMAP_HEIGHT / 2
            );
        }

        if (monitor < 0) {
            monitor = 0;
        }

        bounds = GetMonitorBounds(monitor);
    }

    if (Neko.target_y == bounds.min_y) {
        return NEKO_U_TOGI;
    }

    if (Neko.target_y == bounds.max_y) {
        return NEKO_D_TOGI;
    }

    if (Neko.target_x == bounds.min_x) {
        return NEKO_L_TOGI;
    }

    if (Neko.target_x == bounds.max_x) {
        return NEKO_R_TOGI;
    }

    return -1;
}

static void
ClampTarget(void)
{
    MonitorBounds bounds;

    if (MonitorCount <= 0) {
        int max_x = WindowWidth > BITMAP_WIDTH
            ? WindowWidth - BITMAP_WIDTH
            : 0;
        int max_y = WindowHeight > BITMAP_HEIGHT
            ? WindowHeight - BITMAP_HEIGHT
            : 0;

        if (Neko.target_x < 0) {
            DebugLog("ClampTarget: Neko.target_x %d -> 0 (root)\n",
                     Neko.target_x);
            Neko.target_x = 0;
        } else if (Neko.target_x > max_x) {
            DebugLog("ClampTarget: Neko.target_x %d -> %d (root)\n",
                     Neko.target_x, max_x);
            Neko.target_x = max_x;
        }

        if (Neko.target_y < 0) {
            DebugLog("ClampTarget: Neko.target_y %d -> 0 (root)\n",
                     Neko.target_y);
            Neko.target_y = 0;
        } else if (Neko.target_y > max_y) {
            DebugLog("ClampTarget: Neko.target_y %d -> %d (root)\n",
                     Neko.target_y, max_y);
            Neko.target_y = max_y;
        }

        return;
    }

    int monitor;

    if (Config.restrict_monitor >= 0 &&
        Config.restrict_monitor < MonitorCount) {

        monitor = Config.restrict_monitor;

    } else {
        monitor = FindMonitorFor(Neko.target_x, Neko.target_y);

        if (monitor < 0) {
            monitor = FindMonitorFor(
                Neko.x + BITMAP_WIDTH / 2,
                Neko.y + BITMAP_HEIGHT
            );
        }

        if (monitor < 0) {
            monitor = 0;
        }
    }

    bounds = GetMonitorBounds(monitor);

    if (Neko.target_x < bounds.min_x) {
        DebugLog("ClampTarget: Neko.target_x %d -> %d (monitor %d)\n",
                 Neko.target_x, bounds.min_x, monitor);
        Neko.target_x = bounds.min_x;
    } else if (Neko.target_x > bounds.max_x) {
        DebugLog("ClampTarget: Neko.target_x %d -> %d (monitor %d)\n",
                 Neko.target_x, bounds.max_x, monitor);
        Neko.target_x = bounds.max_x;
    }

    if (Neko.target_y < bounds.min_y) {
        DebugLog("ClampTarget: Neko.target_y %d -> %d (monitor %d)\n",
                 Neko.target_y, bounds.min_y, monitor);
        Neko.target_y = bounds.min_y;
    } else if (Neko.target_y > bounds.max_y) {
        DebugLog("ClampTarget: Neko.target_y %d -> %d (monitor %d)\n",
                 Neko.target_y, bounds.max_y, monitor);
        Neko.target_y = bounds.max_y;
    }

    if (!RectOnMonitor(
            Neko.target_x,
            Neko.target_y,
            BITMAP_WIDTH,
            BITMAP_HEIGHT)) {

        DebugLog(
            "ClampTarget: Target (%d,%d) still invalid for monitor %d, "
            "resetting to (%d,%d)\n",
            Neko.target_x,
            Neko.target_y,
            monitor,
            bounds.min_x,
            bounds.min_y
        );

        Neko.target_x = bounds.min_x;
        Neko.target_y = bounds.min_y;
    }
}

void
TickCount(void)
{
    if (++Neko.tick_count >= MAX_TICK) {
        Neko.tick_count = 0;
    }

    if (Neko.tick_count % 2 == 0) {
        if (Neko.state_count < MAX_TICK) {
            Neko.state_count++;
        }
    }
}

void
SetNekoState(int SetValue)
{
    if (SetValue < 0 ||
        SetValue >= NEKO_STATE_COUNT) {
        return;
    }

    Neko.tick_count = 0;
    Neko.state_count = 0;
    Neko.state = SetValue;
}

void
NekoDirection(void)
{
    int NewState;
    double LargeX, LargeY;
    double Length;
    double SinTheta;

    if (Neko.move_dx == 0 && Neko.move_dy == 0) {
        NewState = NEKO_STOP;
    } else {
        LargeX = (double)Neko.move_dx;
        LargeY = (double)(-Neko.move_dy);
        Length = sqrt(LargeX * LargeX + LargeY * LargeY);
        if (Length == 0) {
            return;
        }
        SinTheta = LargeY / Length;

        if (Neko.move_dx > 0) {
            if (SinTheta >= SinPiPer8Times3) {
                NewState = NEKO_U_MOVE;
            } else if (SinTheta > SinPiPer8) {
                NewState = NEKO_UR_MOVE;
            } else if (SinTheta > -(SinPiPer8)) {
                NewState = NEKO_R_MOVE;
            } else if (SinTheta > -(SinPiPer8Times3)) {
                NewState = NEKO_DR_MOVE;
            } else {
                NewState = NEKO_D_MOVE;
            }
        } else {
            if (SinTheta >= SinPiPer8Times3) {
                NewState = NEKO_U_MOVE;
            } else if (SinTheta > SinPiPer8) {
                NewState = NEKO_UL_MOVE;
            } else if (SinTheta > -(SinPiPer8)) {
                NewState = NEKO_L_MOVE;
            } else if (SinTheta > -(SinPiPer8Times3)) {
                NewState = NEKO_DL_MOVE;
            } else {
                NewState = NEKO_D_MOVE;
            }
        }
    }

    if (Neko.state != NewState) {
        SetNekoState(NewState);
    }
}

Bool
IsWindowOver(void)
{
    if (MonitorCount <= 0) {
        int max_x = WindowWidth > BITMAP_WIDTH
            ? WindowWidth - BITMAP_WIDTH
            : 0;

        int max_y = WindowHeight > BITMAP_HEIGHT
            ? WindowHeight - BITMAP_HEIGHT
            : 0;

        Bool ReturnValue = False;

        if (Neko.x < 0) {
            Neko.x = 0;
            ReturnValue = True;
        } else if (Neko.x > max_x) {
            Neko.x = max_x;
            ReturnValue = True;
        }

        if (Neko.y < 0) {
            Neko.y = 0;
            ReturnValue = True;
        } else if (Neko.y > max_y) {
            Neko.y = max_y;
            ReturnValue = True;
        }

        return ReturnValue;
    }

    if (Config.restrict_monitor >= 0 &&
        Config.restrict_monitor < MonitorCount) {

        MonitorBounds bounds =
            GetMonitorBounds(Config.restrict_monitor);

        Bool ReturnValue = False;

        if (Neko.x < bounds.min_x) {
            Neko.x = bounds.min_x;
            ReturnValue = True;
        } else if (Neko.x > bounds.max_x) {
            Neko.x = bounds.max_x;
            ReturnValue = True;
        }

        if (Neko.y < bounds.min_y) {
            Neko.y = bounds.min_y;
            ReturnValue = True;
        } else if (Neko.y > bounds.max_y) {
            Neko.y = bounds.max_y;
            ReturnValue = True;
        }

        return ReturnValue;
    }

    return False;
}

Bool
IsNekoDontMove(void)
{
    return Neko.x == Neko.last_x && Neko.y == Neko.last_y;
}

Bool
IsNekoMoveStart(void)
{
    return Neko.move_dx != 0 || Neko.move_dy != 0;
}

void
PickRandomTarget(void)
{
    int m = -1;

    if (MonitorCount <= 0) {
        int width = WindowWidth > BITMAP_WIDTH ? WindowWidth - BITMAP_WIDTH : 0;
        int height = WindowHeight > BITMAP_HEIGHT ? WindowHeight - BITMAP_HEIGHT : 0;

        if (width < 0 || height < 0) {
            return;
        }

        Neko.target_x = rand() % (width + 1);
        Neko.target_y = rand() % (height + 1);
        DebugLog("PickRandomTarget: root target=(%d,%d) width=%d height=%d\n",
                 Neko.target_x, Neko.target_y, width, height);
        return;
    }

    if (Config.restrict_monitor >= 0 && Config.restrict_monitor < MonitorCount) {
        m = Config.restrict_monitor;
    } else {
        m = rand() % MonitorCount;
    }

    MonitorBounds bounds = GetMonitorBounds(m);

    int width = bounds.max_x - bounds.min_x;
    int height = bounds.max_y - bounds.min_y;

    if (width < 0 || height < 0) {
        return;
    }

    Neko.target_x = bounds.min_x + rand() % (width + 1);
    Neko.target_y = bounds.min_y + rand() % (height + 1);

    DebugLog("PickRandomTarget: monitor=%d target=(%d,%d) width=%d height=%d\n",
            m, Neko.target_x, Neko.target_y, width, height);
}

void
PickNearbyTarget(int radius)
{
    int x, y;

    if (radius < 0 || radius > (INT_MAX - 1) / 2) {
        return;
    }

    for (int tries = 0; tries < 100; tries++) {
        x = Neko.x + (rand() % (radius * 2 + 1) - radius);
        y = Neko.y + (rand() % (radius * 2 + 1) - radius);

        if (RectOnMonitor(x, y, BITMAP_WIDTH, BITMAP_HEIGHT)) {
            Neko.target_x = x;
            Neko.target_y = y;
            DebugLog("PickNearbyTarget: target=(%d,%d) tries=%d\n", Neko.target_x, Neko.target_y, tries + 1);
            return;
        }
    }

    PickRandomTarget();
    DebugLog("PickNearbyTarget: fallback target=(%d,%d)\n", Neko.target_x, Neko.target_y);
}

static long long
ComputeIdleDelay(void)
{
    long long delay =
        Config.min_wait + rand() % (Config.max_wait - Config.min_wait + 1);

    if (Bed.going_to_bed) {
        delay *= 2;
    }

    if (Neko.zoomies) {
        delay = 1 + rand() % 3;
    }

    return delay;
}

static void
StartWaiting(void)
{
    Neko.waiting = 1;
    Neko.next_move_time = time(NULL) + ComputeIdleDelay();
    Neko.move_dx = 0;
    Neko.move_dy = 0;

    if (Neko.state != NEKO_STOP) {
        SetNekoState(NEKO_STOP);
    }
}

void
CalcDxDy(void)
{
    double LargeX, LargeY;
    double DoubleLength, Length;
    const int ReachDistance = 2;

    if (DebugMode) {
        DebugLog("CalcDxDy: start Target=(%d,%d) Neko=(%d,%d) Neko.waiting=%d Neko.zoomies=%d\n",
                 Neko.target_x, Neko.target_y, Neko.x, Neko.y, Neko.waiting, Neko.zoomies);
    }

    if (Neko.zoomies && time(NULL) > Neko.zoomies_end_time) {
        Neko.zoomies = 0;
    }

    if (Neko.waiting) {
        if (time(NULL) < Neko.next_move_time) {
            Neko.move_dx = 0;
            Neko.move_dy = 0;
            return;
        }

        Neko.waiting = 0;
        Bed.going_to_bed = 0;

        if (Neko.zoomies) {
            PickRandomTarget();
        } else {
            int r = rand() % 100;

            if (Bed.enabled && r < 15) {
                /* Bed.x/Bed.y are stored as top-left; target should be top-left too. */
                Neko.target_x = Bed.x;
                Neko.target_y = Bed.y;
                Bed.going_to_bed = 1;
            } else if (r < (Bed.enabled ? 55 : 40)) {
                PickNearbyTarget(300);
            } else if (r < (Bed.enabled ? 85 : 70)) {
                PickRandomTarget();
            } else {
                Neko.target_x = Neko.x;
                Neko.target_y = Neko.y;
            }
        }

        if (!Neko.zoomies && rand() % 100 < 5) {
            Neko.zoomies = 1;
            Neko.zoomies_end_time = time(NULL) + 50;
        }

        DebugLog("CalcDxDy: selected target=(%d,%d) Bed.going_to_bed=%d Neko.zoomies=%d Neko=(%d,%d)\n",
                 Neko.target_x, Neko.target_y, Bed.going_to_bed, Neko.zoomies, Neko.x, Neko.y);
        ClampTarget();
    }

    /* Neko has reached the target when its top-left is within tolerance.
       This also handles IsWindowOver clamping Neko at screen edges. */
    if (!Neko.waiting &&
        abs(Neko.target_x - Neko.x) <= ReachDistance &&
        abs(Neko.target_y - Neko.y) <= ReachDistance) {
        StartWaiting();
        return;
    }

    /* Use top-left coordinates for both target and Neko so edges align. */
    LargeX = (double)(Neko.target_x - Neko.x);
    LargeY = (double)(Neko.target_y - Neko.y);

    DoubleLength = LargeX * LargeX + LargeY * LargeY;
    if (DoubleLength != 0.0) {
        Length = sqrt(DoubleLength);
        if (Length <= Config.speed) {
            Neko.move_dx = (int)LargeX;
            Neko.move_dy = (int)LargeY;
        } else {
            Neko.move_dx = (int)((Config.speed * LargeX) / Length);
            Neko.move_dy = (int)((Config.speed * LargeY) / Length);
        }

        if (Neko.move_dx == 0 && Neko.move_dy == 0) {
            Neko.move_dx = LargeX > 0 ? 1 : (LargeX < 0 ? -1 : 0);
            Neko.move_dy = LargeY > 0 ? 1 : (LargeY < 0 ? -1 : 0);
            if (Neko.move_dx == 0 && Neko.move_dy == 0) {
                Neko.move_dx = 1;
            }
            DebugLog("CalcDxDy: forced minimal move=(%d,%d) for vector=(%.2f,%.2f)\n",
                     Neko.move_dx, Neko.move_dy, LargeX, LargeY);
        }
    } else {
        Neko.move_dx = 0;
        Neko.move_dy = 0;
    }

    /* A zero movement vector means the target is reached; don't get stuck. */
    if (!Neko.waiting && Neko.move_dx == 0 && Neko.move_dy == 0) {
        StartWaiting();
        return;
    }

    if (DebugMode) {
        DebugLog("CalcDxDy: vector=(%.2f,%.2f) speed=%.2f move=(%d,%d)\n",
                 LargeX, LargeY, Config.speed, Neko.move_dx, Neko.move_dy);
    }
}

/* Chooses where the cat goes after sitting still: scratch the wall if it
 *  is standing at a screen edge, otherwise lick its paw. */
static int
ChooseStopNextState(void)
{
    int max_x = WindowWidth > BITMAP_WIDTH
    ? (int)WindowWidth - BITMAP_WIDTH
    : 0;

    int max_y = WindowHeight > BITMAP_HEIGHT
    ? (int)WindowHeight - BITMAP_HEIGHT
    : 0;

    int edge_state = GetTargetEdgeTogiState();

    if (edge_state >= 0) {
        DebugLog("NEKO_STOP: target at monitor edge, selecting state=%d\n", edge_state);
        return edge_state;
    }

    if (Neko.move_dx < 0 && Neko.x <= 0) {
        return NEKO_L_TOGI;
    }
    if (Neko.move_dx > 0 && Neko.x >= max_x) {
        return NEKO_R_TOGI;
    }
    if (Neko.move_dy < 0 && Neko.y <= 0) {
        return NEKO_U_TOGI;
    }
    if (Neko.move_dy > 0 && Neko.y >= max_y) {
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
    int (*choose_next)(void);
} StateDef;

static const StateDef StateTable[NEKO_STATE_COUNT] = {
    [NEKO_STOP]   = { NEKO_STOP_TIME,  NEKO_JARE,  ChooseStopNextState },
    [NEKO_JARE]   = { NEKO_JARE_TIME,  NEKO_KAKI,  NULL },
    [NEKO_KAKI]   = { NEKO_KAKI_TIME,  NEKO_AKUBI, NULL },
    [NEKO_AKUBI]  = { NEKO_AKUBI_TIME, NEKO_SLEEP, NULL },
    [NEKO_SLEEP]  = { 0,               NEKO_SLEEP, NULL },
    [NEKO_U_TOGI] = { NEKO_TOGI_TIME,  NEKO_KAKI,  NULL },
    [NEKO_D_TOGI] = { NEKO_TOGI_TIME,  NEKO_KAKI,  NULL },
    [NEKO_L_TOGI] = { NEKO_TOGI_TIME,  NEKO_KAKI,  NULL },
    [NEKO_R_TOGI] = { NEKO_TOGI_TIME,  NEKO_KAKI,  NULL },
};

static Bool
IsMovingState(int state)
{
    return state >= NEKO_U_MOVE && state <= NEKO_DR_MOVE;
}

/* Advances the cat's state machine by one tick. */
static void
UpdateNekoState(void)
{
    const StateDef *def;
    int next;

    if (Neko.state < 0 || Neko.state >= NEKO_STATE_COUNT) {
        SetNekoState(NEKO_STOP);
        return;
    }

    /* The short "surprised" pose before the cat starts walking. */
    if (Neko.state == NEKO_AWAKE) {
        if (Neko.state_count >= NEKO_AWAKE_TIME) {
            NekoDirection();
        }
        return;
    }

    /* Walking: move one step and stop if the screen edge blocked us. */
    if (IsMovingState(Neko.state)) {
        Neko.x += Neko.move_dx;
        Neko.y += Neko.move_dy;
        NekoDirection();
        if (IsWindowOver() && IsNekoDontMove()) {
            SetNekoState(NEKO_STOP);
        }
        return;
    }

    /* Everything else is a resting state described by the table. */
    if (IsNekoMoveStart()) {
        SetNekoState(NEKO_AWAKE);
        return;
    }

    def = &StateTable[Neko.state];

    if (def->duration == 0 || Neko.state_count < def->duration) {
        return;
    }

    next = def->choose_next ? def->choose_next() : def->next;
    SetNekoState(next);
}

void
NekoThinkDraw(void)
{
    CalcDxDy();

    if (Neko.state != NEKO_SLEEP) {
        DrawNeko(Neko.x, Neko.y, Neko.tick_count & 0x1);
    } else {
        DrawNeko(Neko.x, Neko.y, (Neko.tick_count >> 2) & 0x1);
    }

    TickCount();
    UpdateNekoState();
}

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

void
ProcessNeko(void)
{
    long long next_tick_us;

    PickRandomTarget();

    if (ForceTargetFlag) {
        /* place Neko near center and force a target at the edge for testing */
        Neko.x = (int)WindowWidth / 2;
        Neko.y = (int)WindowHeight / 2;
        Neko.target_x = ForceTargetX;
        Neko.target_y = ForceTargetY;
        /* ensure forced target is clamped to a valid location */
        ClampTarget();
        Neko.last_x = Neko.x;
        Neko.last_y = Neko.y;
        Neko.waiting = 0; /* start moving immediately toward forced target */
        DebugLog("ProcessNeko: Forced target=(%d,%d) start=(%d,%d)\n", Neko.target_x, Neko.target_y, Neko.x, Neko.y);
    } else {
        Neko.x = Neko.target_x;
        Neko.y = Neko.target_y;
        Neko.last_x = Neko.x;
        Neko.last_y = Neko.y;
        Neko.waiting = 1;
        Neko.next_move_time = time(NULL);
        SetNekoState(NEKO_STOP);
    }

    next_tick_us = NowUs();

    while (!TerminationRequested) {
        long long now_us;

        NekoThinkDraw();

        if (Neko.raise_window_delay > 0) {
            Neko.raise_window_delay--;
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
