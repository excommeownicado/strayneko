#ifndef STRAYNEKO_H
#define STRAYNEKO_H

#include "geometry.h"
#include "pet.h"
#include "sprites.h"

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

/* On-screen size of the cat and the bed, in pixels. */
#define SPRITE_WIDTH (BITMAP_WIDTH * Config.scale)
#define SPRITE_HEIGHT (BITMAP_HEIGHT * Config.scale)

#define IsTrue(str) (strcmp((str), "true") == 0)

typedef struct {
    GC gc;
    Pixmap pixmap;
    Pixmap mask;
} Sprite;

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

    /* Enlargement factor; 0 means "not set yet" (the default is 1). */
    int scale;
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
