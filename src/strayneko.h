#ifndef STRAYNEKO_H
#define STRAYNEKO_H

#include "geometry.h"
#include "pet.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/shape.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>
#include <limits.h>
#include <unistd.h>
#include <signal.h>
#include <math.h>
#include <sys/time.h>
#include <time.h>
#include <X11/extensions/Xrandr.h>

#define AVAIL_KEYBUF 255
#define DEFAULT_RAISE_WAIT 16

#define DEFAULT_FOREGROUND "black"
#define DEFAULT_BACKGROUND "white"

#define MAXDISPLAYNAME (64 + 5)
#define NOTDEFINED (-1)

#define IsTrue(str) (strcmp((str), "true") == 0)

typedef enum {
    SPRITE_MATI2,
    SPRITE_JARE2,
    SPRITE_KAKI1,
    SPRITE_KAKI2,
    SPRITE_MATI3,
    SPRITE_SLEEP1,
    SPRITE_SLEEP2,
    SPRITE_AWAKE,

    SPRITE_UP1,
    SPRITE_UP2,
    SPRITE_DOWN1,
    SPRITE_DOWN2,
    SPRITE_LEFT1,
    SPRITE_LEFT2,
    SPRITE_RIGHT1,
    SPRITE_RIGHT2,

    SPRITE_UPLEFT1,
    SPRITE_UPLEFT2,
    SPRITE_UPRIGHT1,
    SPRITE_UPRIGHT2,
    SPRITE_DOWNLEFT1,
    SPRITE_DOWNLEFT2,
    SPRITE_DOWNRIGHT1,
    SPRITE_DOWNRIGHT2,

    SPRITE_UPTOGI1,
    SPRITE_UPTOGI2,
    SPRITE_DOWNTOGI1,
    SPRITE_DOWNTOGI2,
    SPRITE_LEFTTOGI1,
    SPRITE_LEFTTOGI2,
    SPRITE_RIGHTTOGI1,
    SPRITE_RIGHTTOGI2,

    SPRITE_COUNT
} SpriteID;

typedef struct {
    GC gc;
    Pixmap pixmap;
    Pixmap mask;
} Sprite;

typedef struct {
    const unsigned char *bits;
    const unsigned char *mask_bits;
} SpriteData;

/* What was last drawn on screen; used to skip redundant redraws. */
typedef struct {
    int last_x;
    int last_y;
    GC last_gc;
    SpriteID last_sprite;

    int raise_window_delay;
} NekoView;

typedef struct {
    int x;
    int y;

    Bool enabled;

    int dragging;
    int drag_offset_x;
    int drag_offset_y;

    GC gc;
    Pixmap pixmap;
    Pixmap mask;
} BedData;

typedef struct {
    char *foreground;
    char *background;

    long interval_time;
    double speed;

    int no_shape;

    int min_wait;
    int max_wait;

    int restrict_monitor;
} ConfigData;

extern NekoView View;
extern BedData Bed;
extern ConfigData Config;

extern const char *ClassName;
extern char *ProgramName;

extern Display *theDisplay;
extern int theScreen;
extern unsigned int theDepth;
extern Window theRoot;
extern Window theWindow;
extern Window BedWindow;

extern unsigned int WindowWidth;
extern unsigned int WindowHeight;

extern Sprite Sprites[SPRITE_COUNT];

extern XColor theForegroundColor;
extern XColor theBackgroundColor;

extern int Synchronous;
extern volatile sig_atomic_t TerminationRequested;

extern Bool DontMapped;

extern Layout ScreenLayout;

extern int ForceTargetFlag;
extern int ForceTargetX;
extern int ForceTargetY;

#ifdef ENABLE_DEBUG
extern int DebugMode;
#else
#define DebugMode 0
#endif

void InitBitmapAndGCs(void);
void GetResources(void);
void SetupColors(void);
void InitMonitors(void);
void PlaceBedOnMonitor(void);
void InitScreen(char *DisplayName);
void Cleanup(void);
void CleanupHandler(int signum);
Bool LoadBedPosition(void);
void SaveBedPosition(void);
void DrawNeko(int state, int x, int y, int tick);
void RedrawNeko(void);
Bool ProcessKeyPress(XKeyEvent *theKeyEvent);
Bool ProcessEvent(void);
void ProcessNeko(void);
void Usage(void);
void GetArguments(int argc, char *argv[], char *theDisplayName);

#endif /* STRAYNEKO_H */
