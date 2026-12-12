#include "strayneko.h"
#include "parser.h"
#include <signal.h>
#include <time.h>

#ifndef STRAYNEKO_VERSION
#define STRAYNEKO_VERSION "unknown"
#endif

static int
NekoErrorHandler(Display *dpy, XErrorEvent *err)
{
    char msg[80];

    XGetErrorText(dpy, err->error_code, msg, sizeof(msg));

    fprintf(stderr, "%s: X11 error: %s\n", ProgramName, msg);

    TerminationRequested = 1;

    return 0;
}

static char *message[] = {
    "",
    "Options are:",
    "--monitor <number>\t: neko appears on specified monitor",
    "--scale <factor>\t: enlarge neko and bed by an integer factor, 1 to 8 (default: 1)",
    "--fg <color>\t\t: foreground color",
    "--bg <color>\t\t: background color",
    "--noshape\t\t: disable the X11 SHAPE extension",
    "--speed <dots>\t\t: speed at scale 1; multiplied by --scale",
    "--time <microseconds>",
    "--min-wait <seconds>\t: set minimum idle time between walks (default: 20)",
    "--max-wait <seconds>\t: set maximum idle time between walks (default: 150)",
    "--bed\t\t\t: show a draggable bed",
    "--version\t\t: print version and exit",
#ifdef ENABLE_DEBUG
    "--debug\t\t: enable debug log output to stderr",
    "--force-target <x,y>\t: force neko to go to the specified coordinates",
#endif
    NULL
};

void
Usage(void)
{
    char **mptr;

    mptr = message;
    fprintf(stderr, "Usage: %s [<options>]\n", ProgramName);
    while (*mptr) {
        fprintf(stderr, "%s\n", *mptr);
        mptr++;
    }
}

void
GetArguments(int argc, char *argv[], char *theDisplayName)
{
    int ArgCounter;
    long value;

    theDisplayName[0] = '\0';

    for (ArgCounter = 0; ArgCounter < argc; ArgCounter++) {
        if (strcmp(argv[ArgCounter], "--help") == 0 ||
            strcmp(argv[ArgCounter], "-h") == 0) {
            Usage();
            exit(0);

        } else if (strcmp(argv[ArgCounter], "--version") == 0) {
            printf("strayneko %s\n", STRAYNEKO_VERSION);
            exit(0);

        } else if (strcmp(argv[ArgCounter], "--monitor") == 0) {
            ArgCounter++;
            if (ArgCounter >= argc) {
                fprintf(stderr, "%s: --monitor option error.\n", ProgramName);
                exit(1);
            }
            if (!ParseLongOption(argv[ArgCounter], 0, &value)) {
                fprintf(stderr, "%s: --monitor option error.\n", ProgramName);
                exit(1);
            }
            if (value > INT_MAX) {
                fprintf(stderr, "%s: --monitor value is too large.\n", ProgramName);
                exit(1);
            }
            Config.restrict_monitor = (int)value;

        } else if (strcmp(argv[ArgCounter], "--scale") == 0) {
            ArgCounter++;
            if (ArgCounter >= argc) {
                fprintf(stderr, "%s: --scale option error.\n", ProgramName);
                exit(1);
            }
            if (!ParseLongOption(argv[ArgCounter], 1, &value) ||
                value > SPRITE_MAX_SCALE) {
                fprintf(stderr, "%s: --scale must be between 1 and %d.\n",
                        ProgramName, SPRITE_MAX_SCALE);
                exit(1);
                }
                Config.scale = (int)value;

        } else if (strcmp(argv[ArgCounter], "--speed") == 0) {
            ArgCounter++;
            if (ArgCounter >= argc) {
                fprintf(stderr, "%s: --speed option error.\n", ProgramName);
                exit(1);
            }
            if (!ParseDoubleOption(
                argv[ArgCounter], 0.0, &Config.speed)) {
                fprintf(stderr, "%s: --speed option error.\n", ProgramName);
                exit(1);
            }

        } else if (strcmp(argv[ArgCounter], "--time") == 0) {
            ArgCounter++;
            if (ArgCounter >= argc) {
                fprintf(stderr, "%s: --time option error.\n", ProgramName);
                exit(1);
            }
            if (!ParseLongOption(argv[ArgCounter], 1, &value)) {
                fprintf(stderr, "%s: --time option error.\n", ProgramName);
                exit(1);
            }
            if (value > INT_MAX) {
                fprintf(stderr, "%s: --time value is too large.\n", ProgramName);
                exit(1);
            }
            Config.interval_time = (int)value;

        } else if (strcmp(argv[ArgCounter], "--fg") == 0 ||
                   strcmp(argv[ArgCounter], "--foreground") == 0) {
            ArgCounter++;
            if (ArgCounter >= argc) {
                fprintf(stderr, "%s: --fg option error.\n", ProgramName);
                exit(1);
            }
            Config.foreground = argv[ArgCounter];

        } else if (strcmp(argv[ArgCounter], "--bg") == 0 ||
                   strcmp(argv[ArgCounter], "--background") == 0) {
            ArgCounter++;
            if (ArgCounter >= argc) {
                fprintf(stderr, "%s: --bg option error.\n", ProgramName);
                exit(1);
            }
            Config.background = argv[ArgCounter];

        } else if (strcmp(argv[ArgCounter], "--noshape") == 0) {
            Config.no_shape = True;

        } else if (strcmp(argv[ArgCounter], "--bed") == 0) {
            Bed.enabled = True;

#ifdef ENABLE_DEBUG
        } else if (strcmp(argv[ArgCounter], "--debug") == 0) {
            DebugMode = 1;
        } else if (strcmp(argv[ArgCounter], "--force-target") == 0) {
            ArgCounter++;
            if (ArgCounter >= argc) {
                fprintf(stderr, "%s: --force-target option error. Expected format x,y\n", ProgramName);
                exit(1);
            }
            {
                int fx, fy;
                char extra;
                if (sscanf(argv[ArgCounter], "%d,%d%c", &fx, &fy, &extra) != 2) {
                    fprintf(stderr, "%s: --force-target value is invalid. Expected x,y\n", ProgramName);
                    exit(1);
                }
                ForceTargetFlag = 1;
                ForceTargetX = fx;
                ForceTargetY = fy;
            }
#endif
        } else if (strcmp(argv[ArgCounter], "--min-wait") == 0) {
            ArgCounter++;
            if (ArgCounter >= argc) {
                fprintf(stderr, "%s: --min-wait option error.\n", ProgramName);
                exit(1);
            }
            if (!ParseLongOption(argv[ArgCounter], 0, &value)) {
                fprintf(stderr, "%s: --min-wait option error.\n", ProgramName);
                exit(1);
            }
            if (value > INT_MAX / 2) {
                fprintf(stderr, "%s: --min-wait value is too large.\n", ProgramName);
                exit(1);
            }
            Config.min_wait = (int)value;

        } else if (strcmp(argv[ArgCounter], "--max-wait") == 0) {
            ArgCounter++;
            if (ArgCounter >= argc) {
                fprintf(stderr, "%s: --max-wait option error.\n", ProgramName);
                exit(1);
            }
            if (!ParseLongOption(argv[ArgCounter], 0, &value)) {
                fprintf(stderr, "%s: --max-wait option error.\n", ProgramName);
                exit(1);
            }
            if (value > INT_MAX / 2) {
                fprintf(stderr, "%s: --max-wait value is too large.\n", ProgramName);
                exit(1);
            }
            Config.max_wait = (int)value;

        } else {
            fprintf(stderr, "%s: Unknown option \"%s\".\n", ProgramName, argv[ArgCounter]);
            Usage();
            exit(1);
        }
    }

    if (Config.max_wait < Config.min_wait) {
        fprintf(stderr, "%s: max-wait must be >= min-wait.\n", ProgramName);
        exit(1);
    }

    if (strlen(theDisplayName) < 1) {
        theDisplayName[0] = '\0';
    }
}

int
main(int argc, char *argv[])
{
    char theDisplayName[MAXDISPLAYNAME];

    srand(time(NULL));
    ProgramName = (argv[0] && argv[0][0]) ? argv[0] : "strayneko";
    {
        /* Use only the file name, not the full path. */
        char *slash = strrchr(ProgramName, '/');
        if (slash != NULL && slash[1] != '\0') {
            ProgramName = slash + 1;
        }
    }

    argc--;
    argv++;

    GetArguments(argc, argv, theDisplayName);

    XSetErrorHandler(NekoErrorHandler);

    InitScreen(theDisplayName);

    signal(SIGINT, CleanupHandler);
    signal(SIGTERM, CleanupHandler);
    signal(SIGQUIT, CleanupHandler);

    ProcessNeko();
    Cleanup();

    return 0;
}
