#include "strayneko.h"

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

/* Every cat has its own set of pictures, drawn in its own colors. */
void
InitBitmapAndGCs(void)
{
    XGCValues theGCValues;

    theGCValues.function = GXcopy;
    theGCValues.fill_style = FillTiled;
    theGCValues.ts_x_origin = 0;
    theGCValues.ts_y_origin = 0;

    for (int i = 0; i < SPRITE_COUNT; i++) {
        const SpriteData *data = SpriteGetData((SpriteID)i);
        unsigned char *picture = ScaledBits(data->bits);
        unsigned char *mask = ScaledBits(data->mask_bits);

        for (int c = 0; c < Config.count; c++) {
            Sprite *sprite = &Cats[c].sprites[i];

            sprite->pixmap = XCreatePixmapFromBitmapData(
                theDisplay,
                theRoot,
                (char *)picture,
                                                         SPRITE_WIDTH,
                                                         SPRITE_HEIGHT,
                                                         Cats[c].foreground.pixel,
                                                         Cats[c].background.pixel,
                                                         theDepth
            );

            theGCValues.foreground = Cats[c].foreground.pixel;
            theGCValues.background = Cats[c].background.pixel;
            theGCValues.tile = sprite->pixmap;

            sprite->mask = XCreateBitmapFromData(
                theDisplay,
                theRoot,
                (char *)mask,
                                                 SPRITE_WIDTH,
                                                 SPRITE_HEIGHT
            );

            sprite->gc = XCreateGC(
                theDisplay,
                theRoot,
                GCFunction |
                GCForeground |
                GCBackground |
                GCTile |
                GCTileStipXOrigin |
                GCTileStipYOrigin |
                GCFillStyle,
                &theGCValues
            );

            if (sprite->pixmap == None ||
                sprite->mask == None ||
                sprite->gc == NULL) {
                fprintf(stderr, "%s: failed to create sprite %d\n",
                        ProgramName, i);
                exit(1);
                }
        }

        free(picture);
        free(mask);
    }
}

static Cat *
FindCat(Window window)
{
    for (int i = 0; i < Config.count; i++) {
        if (Cats[i].window == window) {
            return &Cats[i];
        }
    }

    return NULL;
}

/* Set when a cat has been covered by another window. */
static Bool RaiseRequested = False;

/* Puts the cats above everything and the bed right below them, so the bed
 *  is always behind every cat. */
static void
RestackWindows(void)
{
    Window order[CAT_MAX_COUNT + 1];
    int count = 0;

    /* From top to bottom: the last cat first, the bed last. */
    for (int i = Config.count - 1; i >= 0; i--) {
        order[count++] = Cats[i].window;
    }
    if (Bed.enabled) {
        order[count++] = BedWindow;
    }

    XRaiseWindow(theDisplay, order[0]);
    XRestackWindows(theDisplay, order, count);
}

/* Called once per tick. The windows are raised at most once in a while,
 *  even if something keeps covering them, but a request is never lost. */
void
UpdateWindowStacking(void)
{
    if (RaiseWindowDelay > 0) {
        RaiseWindowDelay--;
    }

    if (RaiseRequested && RaiseWindowDelay == 0) {
        RestackWindows();
        RaiseRequested = False;
        RaiseWindowDelay = DEFAULT_RAISE_WAIT;
    }
}

void
DrawNeko(Cat *cat, int state, int x, int y, int tick)
{
    SpriteID sprite_id;
    Sprite *sprite;

    if (state < 0 || state >= NEKO_STATE_COUNT) {
        return;
    }

    sprite_id = SpriteForState(state, tick);
    sprite = &cat->sprites[sprite_id];

    if ((x != cat->last_x) ||
        (y != cat->last_y) ||
        (sprite->gc != cat->last_gc) ||
        (sprite_id != cat->last_sprite)) {
        XWindowChanges theChanges;

    theChanges.x = x;
    theChanges.y = y;
    XConfigureWindow(theDisplay, cat->window, CWX | CWY, &theChanges);
    #ifdef SHAPE
    if (Config.no_shape == False) {
        XShapeCombineMask(theDisplay, cat->window, ShapeBounding,
                          0, 0, sprite->mask, ShapeSet);
    }
    #endif
    if (!cat->mapped) {
        XMapWindow(theDisplay, cat->window);
        cat->mapped = True;
    }
    XFillRectangle(theDisplay, cat->window, sprite->gc,
                   0, 0, SPRITE_WIDTH, SPRITE_HEIGHT);
        }

        cat->last_x = x;
        cat->last_y = y;
        cat->last_gc = sprite->gc;
        cat->last_sprite = sprite_id;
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
        SetupCatColors();

        theWindowAttributes.override_redirect = True;

        theWindowMask = CWBackPixel | CWOverrideRedirect;

        for (int i = 0; i < Config.count; i++) {
            Cat *cat = &Cats[i];

            theWindowAttributes.background_pixel = cat->background.pixel;

            cat->window = XCreateWindow(theDisplay, theRoot, 0, 0,
                                        SPRITE_WIDTH, SPRITE_HEIGHT,
                                        0, theDepth, InputOutput, CopyFromParent,
                                        theWindowMask, &theWindowAttributes);

            if (cat->window == None) {
                fprintf(stderr, "%s: failed to create neko window\n",
                        ProgramName);
                exit(1);
            }

            cat->mapped = False;
            cat->last_x = 0;
            cat->last_y = 0;
            cat->last_gc = NULL;
            cat->last_sprite = SPRITE_COUNT;

            #ifdef SHAPE
            if (!Config.no_shape) {
                /* Empty input region: mouse clicks pass through the cat. */
                XShapeCombineRectangles(theDisplay, cat->window, ShapeInput,
                                        0, 0, NULL, 0, ShapeSet, Unsorted);
            }
            #endif

            XSelectInput(theDisplay, cat->window,
                         ExposureMask | VisibilityChangeMask | KeyPressMask);
        }

        InitBitmapAndGCs();

        if (Bed.enabled) {
            CreateBedWindow();
        }

        /* The bed was created last, so put it below the cats right away. */
        RestackWindows();

        XFlush(theDisplay);
}

void
Cleanup(void)
{
    XSetWindowAttributes theWindowAttributes;

    theWindowAttributes.cursor = None;
    XChangeWindowAttributes(theDisplay, theRoot, CWCursor,
                            &theWindowAttributes);

    for (int c = 0; c < Config.count; c++) {
        for (int i = 0; i < SPRITE_COUNT; i++) {
            Sprite *sprite = &Cats[c].sprites[i];

            if (sprite->pixmap != None) {
                XFreePixmap(theDisplay, sprite->pixmap);
            }

            if (sprite->mask != None) {
                XFreePixmap(theDisplay, sprite->mask);
            }

            if (sprite->gc != NULL) {
                XFreeGC(theDisplay, sprite->gc);
            }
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
                    } else {
                        Cat *cat = FindCat(theEvent.xexpose.window);

                        if (cat != NULL) {
                            RedrawNeko(cat);
                        }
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
                /* Something covers a cat: raise the cats the next time it is
                 *              allowed, always in the same order. */
                if (theEvent.xvisibility.state != VisibilityUnobscured) {
                    RaiseRequested = True;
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
RedrawNeko(Cat *cat)
{
    if (cat->last_gc == NULL) {
        return;
    }

    XFillRectangle(theDisplay, cat->window, cat->last_gc,
                   0, 0, SPRITE_WIDTH, SPRITE_HEIGHT);
    XFlush(theDisplay);
}
