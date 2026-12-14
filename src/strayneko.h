#ifndef STRAYNEKO_H
#define STRAYNEKO_H

#include "geometry.h"
#include "pet.h"
#include "sprites.h"
#include "settings.h"
#include "autostart.h"
#include "coats.h"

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

/* One cat: its behaviour, its window and what was last drawn in it. */
typedef struct {
    Pet pet;
    Window window;
    Bool mapped;

    /* The cat's colors and its own pictures drawn in them. */
    XColor foreground;
    XColor background;
    Sprite sprites[SPRITE_COUNT];

    /* What was last drawn on screen; used to skip redundant redraws. */
    int last_x;
    int last_y;
    GC last_gc;
    SpriteID last_sprite;
} Cat;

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

extern Cat Cats[CAT_MAX_COUNT];
extern BedData Bed;
extern ConfigData Config;

extern const char *ClassName;
extern char *ProgramName;

extern Display *theDisplay;
extern int theScreen;
extern unsigned int theDepth;
extern Window theRoot;
extern Window BedWindow;

extern unsigned int WindowWidth;
extern unsigned int WindowHeight;

extern XColor theForegroundColor;
extern XColor theBackgroundColor;

extern int Synchronous;
extern volatile sig_atomic_t TerminationRequested;

/* Ticks to wait before the cats' windows may be raised again. */
extern int RaiseWindowDelay;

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
void LoadConfigFile(void);
int EnableAutostart(void);
int DisableAutostart(void);
int WriteConfigFile(void);
void SetupColors(void);
void SetupCatColors(void);
void InitMonitors(void);
void PlaceBedOnMonitor(void);
void InitScreen(char *DisplayName);
void Cleanup(void);
void CleanupHandler(int signum);
Bool LoadBedPosition(void);
void SaveBedPosition(void);
void DrawNeko(Cat *cat, int state, int x, int y, int tick);
void RedrawNeko(Cat *cat);
void UpdateWindowStacking(void);
Bool ProcessKeyPress(XKeyEvent *theKeyEvent);
Bool ProcessEvent(void);
void ProcessNeko(void);
void Usage(void);
void GetArguments(int argc, char *argv[], char *theDisplayName);

#endif /* STRAYNEKO_H */
