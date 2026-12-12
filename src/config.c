#include "strayneko.h"
#include "parser.h"
#include <sys/stat.h>

static char *
GetBedConfigPath(void)
{
    char *config_home;
    char *home;
    static char path[PATH_MAX];

    config_home = getenv("XDG_CONFIG_HOME");
    if (config_home != NULL && config_home[0] != '\0') {
        snprintf(path, sizeof(path), "%s/strayneko/bedpos", config_home);
        return path;
    }

    home = getenv("HOME");
    if (home != NULL && home[0] != '\0') {
        snprintf(path, sizeof(path), "%s/.config/strayneko/bedpos", home);
        return path;
    }

    return NULL;
}

static int
MakeDirectoryPath(const char *path)
{
    char dir[PATH_MAX];
    char *slash;
    struct stat st;

    if (path == NULL || path[0] == '\0') {
        return 0;
    }

    strncpy(dir, path, sizeof(dir));
    dir[sizeof(dir) - 1] = '\0';
    slash = strrchr(dir, '/');
    if (slash == NULL) {
        return 0;
    }
    *slash = '\0';

    for (char *p = dir + 1; *p != '\0'; p++) {
        if (*p != '/') {
            continue;
        }
        *p = '\0';
        if (stat(dir, &st) != 0) {
            if (mkdir(dir, 0700) != 0 && errno != EEXIST) {
                return 0;
            }
        } else if (!S_ISDIR(st.st_mode)) {
            return 0;
        }
        *p = '/';
    }

    if (stat(dir, &st) != 0) {
        if (mkdir(dir, 0700) != 0 && errno != EEXIST) {
            return 0;
        }
    } else if (!S_ISDIR(st.st_mode)) {
        return 0;
    }

    return 1;
}

Bool
LoadBedPosition(void)
{
    char *path;
    FILE *file;
    int x;
    int y;

    path = GetBedConfigPath();
    if (path == NULL) {
        return False;
    }

    file = fopen(path, "r");
    if (file == NULL) {
        return False;
    }

    if (fscanf(file, "%d %d", &x, &y) != 2) {
        fclose(file);
        return False;
    }

    fclose(file);

    Bed.x = x;
    Bed.y = y;
    return True;
}

void
SaveBedPosition(void)
{
    char *path;
    FILE *file;

    path = GetBedConfigPath();
    if (path == NULL) {
        return;
    }

    if (!MakeDirectoryPath(path)) {
        return;
    }

    file = fopen(path, "w");
    if (file == NULL) {
        return;
    }

    if (fprintf(file, "%d %d\n", Bed.x, Bed.y) < 0) {
        fclose(file);
        return;
    }

    fclose(file);
}

static char *
NekoGetDefault(char *resource)
{
    char *value;

    if ((value = XGetDefault(theDisplay, ProgramName, resource)) != NULL) {
        return value;
    }
    if ((value = XGetDefault(theDisplay, ClassName, resource)) != NULL) {
        return value;
    }
    return NULL;
}

void
GetResources(void)
{
    char *resource;
    long scale;

    if (Config.foreground == NULL) {
        if ((resource = NekoGetDefault("foreground")) != NULL) {
            Config.foreground = resource;
        }
    }

    if (Config.background == NULL) {
        if ((resource = NekoGetDefault("background")) != NULL) {
            Config.background = resource;
        }
    }

    if (Config.interval_time == 0) {
        if ((resource = NekoGetDefault("time")) != NULL) {
            if (!ParseLongOption(resource, 1, &Config.interval_time)) {
                exit(1);
            }
        }
    }

    if (Config.speed == 0.0) {
        if ((resource = NekoGetDefault("speed")) != NULL) {
            if (!ParseDoubleOption(resource, 0.0, &Config.speed)) {
                exit(1);
            }
        }
    }

    if (Config.scale == 0) {
        if ((resource = NekoGetDefault("scale")) != NULL) {
            if (!ParseLongOption(resource, 1, &scale) ||
                scale > SPRITE_MAX_SCALE) {
                fprintf(stderr, "%s: scale resource must be between 1 and %d.\n",
                        ProgramName, SPRITE_MAX_SCALE);
                exit(1);
                }
                Config.scale = (int)scale;
        }
    }

    if (Config.no_shape == NOTDEFINED) {
        if ((resource = NekoGetDefault("noshape")) != NULL) {
            Config.no_shape = IsTrue(resource);
        }
    }

    if (Config.foreground == NULL) {
        Config.foreground = DEFAULT_FOREGROUND;
    }
    if (Config.background == NULL) {
        Config.background = DEFAULT_BACKGROUND;
    }
    if (Config.interval_time == 0) {
        Config.interval_time = 125000L;
    }
    if (Config.speed == 0.0) {
        Config.speed = 13.0;
        if (Config.scale == 0) {
            Config.scale = 1;
        }
    }
    if (Config.no_shape == NOTDEFINED) {
        Config.no_shape = False;
    }
}

void
SetupColors(void)
{
    XColor theExactColor;
    Colormap theColormap;

    theColormap = DefaultColormap(theDisplay, theScreen);

    if (theDepth == 1) {
        Config.foreground = "black";
        Config.background = "white";
    }

    char *foreground = Config.foreground;
    char *background = Config.background;

    if (!XAllocNamedColor(theDisplay, theColormap,
                        foreground, &theForegroundColor, &theExactColor)) {
        fprintf(stderr, "%s: Can't XAllocNamedColor(\"%s\").\n",
                ProgramName, foreground);
        exit(1);
    }

    if (!XAllocNamedColor(theDisplay, theColormap,
                        background, &theBackgroundColor, &theExactColor)) {
        fprintf(stderr, "%s: Can't XAllocNamedColor(\"%s\").\n",
                ProgramName, background);
        exit(1);
    }
}

void
InitMonitors(void)
{
    Window root;
    XRRMonitorInfo *found;
    int found_count = 0;

    root = RootWindow(theDisplay, DefaultScreen(theDisplay));
    found = XRRGetMonitors(theDisplay, root, True, &found_count);

    ScreenLayout.count = 0;

    if (found == NULL) {
        return;
    }

    for (int i = 0; i < found_count && i < LAYOUT_MAX_MONITORS; i++) {
        ScreenLayout.monitors[i].x = found[i].x;
        ScreenLayout.monitors[i].y = found[i].y;
        ScreenLayout.monitors[i].width = found[i].width;
        ScreenLayout.monitors[i].height = found[i].height;
        ScreenLayout.count++;
    }

    XRRFreeMonitors(found);
}
