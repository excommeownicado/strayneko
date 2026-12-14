#include "strayneko.h"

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
    "--count <number>\t: number of cats, 1 to 8 (default: 1)",
    "--coats <list>\t\t: coats of the cats, e.g. black,orange (default: random)",
    "--fg <color>\t\t: foreground color",
    "--bg <color>\t\t: background color",
    "--noshape\t\t: disable the X11 SHAPE extension",
    "--speed <dots>\t\t: speed at scale 1; multiplied by --scale",
    "--time <microseconds>",
    "--min-wait <seconds>\t: set minimum idle time between walks (default: 20)",
    "--max-wait <seconds>\t: set maximum idle time between walks (default: 150)",
    "--bed\t\t\t: show a draggable bed",
    "--no-bed\t\t: hide the bed even if the configuration file enables it",
    "--enable-autostart\t: start strayneko automatically at login, then exit",
    "--disable-autostart\t: stop starting strayneko at login, then exit",
    "--write-config\t\t: create the configuration file template, then exit",
    "--version\t\t: print version and exit",
    #ifdef ENABLE_DEBUG
    "--debug\t\t: enable debug log output to stderr",
    "--force-target <x,y>\t: force neko to go to the specified coordinates",
    #endif
    "",
    "Options can also be set in ~/.config/strayneko/config (see strayneko(6)).",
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

static void
UnknownOption(const char *arg)
{
    fprintf(stderr, "%s: Unknown option \"%s\".\n", ProgramName, arg);
    Usage();
    exit(1);
}

void
GetArguments(int argc, char *argv[], char *theDisplayName)
{
    char error[256];

    theDisplayName[0] = '\0';

    /* These must work even if the config file is broken. */
    for (int i = 0; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            Usage();
            exit(0);
        }
        if (strcmp(argv[i], "--version") == 0) {
            printf("strayneko %s\n", STRAYNEKO_VERSION);
            exit(0);
        }
        if (strcmp(argv[i], "--enable-autostart") == 0) {
            exit(EnableAutostart());
        }
        if (strcmp(argv[i], "--disable-autostart") == 0) {
            exit(DisableAutostart());
        }
        if (strcmp(argv[i], "--write-config") == 0) {
            exit(WriteConfigFile());
        }
    }

    /* Settings come from the configuration file first; the command line
     *      overrides it. Whatever is still unset is filled in later from X
     *      resources and defaults. */
    LoadConfigFile();

    for (int i = 0; i < argc; i++) {
        const char *arg = argv[i];
        const char *name;
        const char *value = "true";
        int takes_value;

        #ifdef ENABLE_DEBUG
        if (strcmp(arg, "--debug") == 0) {
            DebugMode = 1;
            continue;
        }

        if (strcmp(arg, "--force-target") == 0) {
            int fx, fy;
            char extra;

            if (++i >= argc) {
                fprintf(stderr, "%s: --force-target option error. Expected format x,y\n", ProgramName);
                exit(1);
            }
            if (sscanf(argv[i], "%d,%d%c", &fx, &fy, &extra) != 2) {
                fprintf(stderr, "%s: --force-target value is invalid. Expected x,y\n", ProgramName);
                exit(1);
            }
            ForceTargetFlag = 1;
            ForceTargetX = fx;
            ForceTargetY = fy;
            continue;
        }
        #endif

        if (strncmp(arg, "--", 2) != 0) {
            UnknownOption(arg);
        }
        name = arg + 2;

        /* "--no-bed" turns a switch off. */
        if (strncmp(name, "no-", 3) == 0 &&
            ConfigOptionTakesValue(name + 3) == 0) {
            name += 3;
        value = "false";
            }

            takes_value = ConfigOptionTakesValue(name);
            if (takes_value < 0) {
                UnknownOption(arg);
            }

            if (takes_value) {
                if (++i >= argc) {
                    fprintf(stderr, "%s: %s option requires a value.\n",
                            ProgramName, arg);
                    exit(1);
                }
                value = argv[i];
            }

            if (!ConfigSetOption(&Config, name, value, error, sizeof(error))) {
                fprintf(stderr, "%s: %s\n", ProgramName, error);
                exit(1);
            }
    }

    if (Config.max_wait < Config.min_wait) {
        fprintf(stderr, "%s: max-wait must be >= min-wait.\n", ProgramName);
        exit(1);
    }

    Bed.enabled = Config.bed ? True : False;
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
