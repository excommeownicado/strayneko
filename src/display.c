#include "strayneko.h"

Sprite Sprites[SPRITE_COUNT] = {0};

/* Returns an enlarged copy of a sprite bitmap (see Config.scale).
 *  The caller must free() it. */
static unsigned char *
ScaledBits(const unsigned char *bits)
{
    unsigned char *scaled = SpriteScaleBitmap(bits, Config.scale);

    if (scaled == NULL) {
        fprintf(stderr, "%s: failed to scale sprite\n", ProgramName);
        exit(1);
    }

    return scaled;
}

static void
CreateBedWindow(void)
{
    XSetWindowAttributes theWindowAttributes;
    unsigned long theWindowMask;
    unsigned char *picture = ScaledBits(SpriteBed()->bits);
    unsigned char *mask = ScaledBits(SpriteBed()->mask_bits);

    theWindowAttributes.background_pixel = theBackgroundColor.pixel;
    theWindowAttributes.override_redirect = True;

    theWindowMask = CWBackPixel | CWOverrideRedirect;

    BedWindow = XCreateWindow(theDisplay, theRoot, Bed.x, Bed.y,
                              SPRITE_WIDTH, SPRITE_HEIGHT,
                              0, theDepth, InputOutput, CopyFromParent,
                              theWindowMask, &theWindowAttributes);

    Bed.pixmap = XCreateBitmapFromData(
        theDisplay,
        theRoot,
        (const char *)picture,
                                       SPRITE_WIDTH,
                                       SPRITE_HEIGHT
    );

    Bed.mask = XCreateBitmapFromData(
        theDisplay,
        theRoot,
        (const char *)mask,
                                     SPRITE_WIDTH,
                                     SPRITE_HEIGHT
    );

    free(picture);
    free(mask);

    Bed.gc = XCreateGC(theDisplay, theRoot, 0, NULL);

    if (BedWindow == None ||
        Bed.pixmap == None ||
        Bed.mask == None ||
        Bed.gc == NULL) {
        fprintf(stderr, "%s: failed to create bed resources\n",
                ProgramName);
        exit(1);
        }

        #ifdef SHAPE
        if (!Config.no_shape) {
            XShapeCombineMask(theDisplay, BedWindow, ShapeBounding, 0, 0,
                              Bed.mask, ShapeSet);
        }
        #endif

        XSetForeground(theDisplay, Bed.gc, theForegroundColor.pixel);
        XSetBackground(theDisplay, Bed.gc, theBackgroundColor.pixel);
        XSetStipple(theDisplay, Bed.gc, Bed.pixmap);
        XSetFillStyle(theDisplay, Bed.gc, FillOpaqueStippled);
        XSelectInput(theDisplay, BedWindow,
                     ExposureMask | ButtonPressMask | ButtonReleaseMask | PointerMotionMask);
        XMapWindow(theDisplay, BedWindow);
        XFillRectangle(theDisplay, BedWindow, Bed.gc, 0, 0, SPRITE_WIDTH, SPRITE_HEIGHT);
}

void
InitBitmapAndGCs(void)
{
    XGCValues theGCValues;

    theGCValues.function = GXcopy;
    theGCValues.foreground = theForegroundColor.pixel;
    theGCValues.background = theBackgroundColor.pixel;
    theGCValues.fill_style = FillTiled;
    theGCValues.ts_x_origin = 0;
    theGCValues.ts_y_origin = 0;

    for (int i = 0; i < SPRITE_COUNT; i++) {
        const SpriteData *data = SpriteGetData((SpriteID)i);
        unsigned char *picture = ScaledBits(data->bits);
        unsigned char *mask = ScaledBits(data->mask_bits);

        Sprites[i].pixmap = XCreatePixmapFromBitmapData(
            theDisplay,
            theRoot,
            (char *)picture,
                                                        SPRITE_WIDTH,
                                                        SPRITE_HEIGHT,
                                                        theForegroundColor.pixel,
                                                        theBackgroundColor.pixel,
                                                        theDepth
        );

        theGCValues.tile = Sprites[i].pixmap;

        Sprites[i].mask = XCreateBitmapFromData(
            theDisplay,
            theRoot,
            (char *)mask,
                                                SPRITE_WIDTH,
                                                SPRITE_HEIGHT
        );

        free(picture);
        free(mask);

        Sprites[i].gc = XCreateGC(
            theDisplay,
            theWindow,
            GCFunction |
            GCForeground |
            GCBackground |
            GCTile |
            GCTileStipXOrigin |
            GCTileStipYOrigin |
            GCFillStyle,
            &theGCValues
        );

        if (Sprites[i].pixmap == None ||
            Sprites[i].mask == None ||
            Sprites[i].gc == NULL) {
            fprintf(stderr, "%s: failed to create sprite %d\n",
                    ProgramName, i);
            exit(1);
            }
    }
}

void
DrawNeko(int state, int x, int y, int tick)
{
    if (state < 0 || state >= NEKO_STATE_COUNT) {
        return;
    }

    SpriteID sprite_id = SpriteForState(state, tick);
    Sprite *sprite = &Sprites[sprite_id];
    GC DrawGC = sprite->gc;
    Pixmap DrawMask = sprite->mask;

    if ((x != View.last_x) ||
        (y != View.last_y) ||
        (DrawGC != View.last_gc) ||
        (sprite_id != View.last_sprite)) {
        XWindowChanges theChanges;

    theChanges.x = x;
    theChanges.y = y;
    XConfigureWindow(theDisplay, theWindow, CWX | CWY, &theChanges);
    #ifdef SHAPE
    if (Config.no_shape == False) {
        XShapeCombineMask(theDisplay, theWindow, ShapeBounding,
                          0, 0, DrawMask, ShapeSet);
    }
    #endif
    if (DontMapped) {
        XMapWindow(theDisplay, theWindow);
        DontMapped = 0;
    }
    XFillRectangle(theDisplay, theWindow, DrawGC,
                   0, 0, SPRITE_WIDTH, SPRITE_HEIGHT);
        }

        XFlush(theDisplay);
        View.last_x = x;
        View.last_y = y;
        View.last_gc = DrawGC;
        View.last_sprite = sprite_id;
}

void
InitScreen(char *DisplayName)
{
    XSetWindowAttributes theWindowAttributes;
    unsigned long theWindowMask;
    Window theTempRoot;
    int WindowPointX;
    int WindowPointY;
    unsigned int BorderWidth;
    int event_base, error_base;

    if ((theDisplay = XOpenDisplay(DisplayName)) == NULL) {
        fprintf(stderr, "%s: Can't open display", ProgramName);
        if (DisplayName != NULL) {
            fprintf(stderr, " %s.\n", DisplayName);
        } else {
            fprintf(stderr, ".\n");
        }
        exit(1);
    }

    GetResources();

    InitMonitors();

    if (Config.restrict_monitor < -1 ||
        Config.restrict_monitor >= ScreenLayout.count) {
        fprintf(stderr, "%s: monitor %d is unavailable.\n",
                ProgramName, Config.restrict_monitor);
        exit(1);
        }

        ScreenLayout.restrict_monitor = Config.restrict_monitor;

    if (Synchronous == True) {
        fprintf(stderr, "Synchronizing.\n");
        XSynchronize(theDisplay, True);
    }

    #ifdef SHAPE
    if (!Config.no_shape && XShapeQueryExtension(theDisplay,
        &event_base, &error_base) == False) {
        fprintf(stderr, "Display does not support shape extension.\n");
    Config.no_shape = True;
        }
        #endif

        theScreen = DefaultScreen(theDisplay);
        theDepth = DefaultDepth(theDisplay, theScreen);

        theRoot = RootWindow(theDisplay, theScreen);

        XGetGeometry(theDisplay, theRoot, &theTempRoot,
                     &WindowPointX, &WindowPointY,
                     &WindowWidth, &WindowHeight,
                     &BorderWidth, &theDepth);

        /* Without XRandR monitor info, treat the whole screen as one monitor. */
        if (ScreenLayout.count == 0) {
            ScreenLayout.monitors[0].x = 0;
            ScreenLayout.monitors[0].y = 0;
            ScreenLayout.monitors[0].width = (int)WindowWidth;
            ScreenLayout.monitors[0].height = (int)WindowHeight;
            ScreenLayout.count = 1;
        }

        if (Bed.enabled) {
            if (!LoadBedPosition() ||
                !RectOnMonitor(&ScreenLayout, Bed.x, Bed.y,
                               SPRITE_WIDTH, SPRITE_HEIGHT)) {
                PlaceBedOnMonitor();
                               }
        }

        SetupColors();

        theWindowAttributes.background_pixel = theBackgroundColor.pixel;
        theWindowAttributes.override_redirect = True;

        theWindowMask = CWBackPixel | CWOverrideRedirect;

        theWindow = XCreateWindow(theDisplay, theRoot, 0, 0,
                                  SPRITE_WIDTH, SPRITE_HEIGHT,
                                  0, theDepth, InputOutput, CopyFromParent,
                                  theWindowMask, &theWindowAttributes);

        if (theWindow == None) {
            fprintf(stderr, "%s: failed to create neko window\n",
                    ProgramName);
            exit(1);
        }

        #ifdef SHAPE
        if (!Config.no_shape) {
            /* Empty input region: mouse clicks pass through the cat. */
            XShapeCombineRectangles(theDisplay, theWindow, ShapeInput,
                                    0, 0, NULL, 0, ShapeSet, Unsorted);
        }
        #endif

        InitBitmapAndGCs();

        XSelectInput(theDisplay, theWindow,
                     ExposureMask | VisibilityChangeMask | KeyPressMask);

        if (Bed.enabled) {
            CreateBedWindow();
        }

        XFlush(theDisplay);
}

void
Cleanup(void)
{
    XSetWindowAttributes theWindowAttributes;

    theWindowAttributes.cursor = None;
    XChangeWindowAttributes(theDisplay, theRoot, CWCursor,
                            &theWindowAttributes);

    for (int i = 0; i < SPRITE_COUNT; i++) {
        if (Sprites[i].pixmap != None) {
            XFreePixmap(theDisplay, Sprites[i].pixmap);
        }

        if (Sprites[i].mask != None) {
            XFreePixmap(theDisplay, Sprites[i].mask);
        }

        if (Sprites[i].gc != NULL) {
            XFreeGC(theDisplay, Sprites[i].gc);
        }
    }

    if (Bed.enabled) {
        if (Bed.pixmap != None) {
            XFreePixmap(theDisplay, Bed.pixmap);
        }

        if (Bed.mask != None) {
            XFreePixmap(theDisplay, Bed.mask);
        }

        if (Bed.gc != NULL) {
            XFreeGC(theDisplay, Bed.gc);
        }
    }

    XCloseDisplay(theDisplay);
}

void
CleanupHandler(int signum)
{
    (void)signum;
    TerminationRequested = 1;
}

Bool
ProcessKeyPress(XKeyEvent *theKeyEvent)
{
    int Length;
    int theKeyBufferMaxLen = AVAIL_KEYBUF;
    char theKeyBuffer[AVAIL_KEYBUF + 1];
    KeySym theKeySym;
    XComposeStatus theComposeStatus;
    Bool ReturnState;

    ReturnState = True;

    Length = XLookupString(theKeyEvent,
                           theKeyBuffer, theKeyBufferMaxLen,
                           &theKeySym, &theComposeStatus);

    if (Length > 0) {
        switch (theKeyBuffer[0]) {
            case 'q':
            case 'Q':
                if (theKeyEvent->state & Mod1Mask) {
                    ReturnState = False;
                }
                break;
            default:
                break;
        }
    }

    return ReturnState;
}

Bool
ProcessEvent(void)
{
    XEvent theEvent;
    Bool ContinueState = True;

    while (XPending(theDisplay)) {
        XNextEvent(theDisplay, &theEvent);
        switch (theEvent.type) {
            case Expose:
                if (theEvent.xexpose.count == 0) {
                    if (Bed.enabled && theEvent.xexpose.window == BedWindow) {
                        XFillRectangle(theDisplay, BedWindow, Bed.gc, 0, 0,
                                       SPRITE_WIDTH, SPRITE_HEIGHT);
                    } else if (theEvent.xexpose.window == theWindow) {
                        RedrawNeko();
                    }
                }
                break;
            case KeyPress:
                ContinueState = ProcessKeyPress(&theEvent.xkey);
                if (!ContinueState) {
                    return ContinueState;
                }
                break;
            case VisibilityNotify:
                if (View.raise_window_delay == 0) {
                    XRaiseWindow(theDisplay, theWindow);
                    View.raise_window_delay = DEFAULT_RAISE_WAIT;
                }
                break;
            case ButtonPress:
                if (Bed.enabled && theEvent.xbutton.window == BedWindow &&
                    theEvent.xbutton.button == Button1) {
                    if (XGrabPointer(theDisplay, BedWindow, False,
                        ButtonReleaseMask | PointerMotionMask,
                        GrabModeAsync, GrabModeAsync, None, None,
                        theEvent.xbutton.time) == GrabSuccess) {
                        Bed.dragging = 1;
                    Bed.drag_offset_x = theEvent.xbutton.x;
                Bed.drag_offset_y = theEvent.xbutton.y;
                        }
                    }
                    break;
            case MotionNotify:
                if (Bed.enabled && Bed.dragging) {
                    int NewX = theEvent.xmotion.x_root - Bed.drag_offset_x;
                    int NewY = theEvent.xmotion.y_root - Bed.drag_offset_y;

                    if (RectOnMonitor(&ScreenLayout, NewX, NewY,
                        SPRITE_WIDTH, SPRITE_HEIGHT)) {
                        Bed.x = NewX;
                    Bed.y = NewY;
                    XMoveWindow(theDisplay, BedWindow, Bed.x, Bed.y);
                        }
                }
                break;
            case ButtonRelease:
                if (Bed.enabled && Bed.dragging && theEvent.xbutton.button == Button1) {
                    Bed.dragging = 0;
                    XUngrabPointer(theDisplay, theEvent.xbutton.time);
                    SaveBedPosition();
                }
                break;
            default:
                break;
        }
    }

    return ContinueState;
}

void
RedrawNeko(void)
{
    XFillRectangle(theDisplay, theWindow, View.last_gc,
                   0, 0, SPRITE_WIDTH, SPRITE_HEIGHT);
    XFlush(theDisplay);
}
