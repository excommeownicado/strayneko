#include "strayneko.h"
#include <sys/stat.h>

/* Path of a file in the strayneko configuration directory, or NULL.
 *  The result is only valid until the next call. */
static char *
GetConfigPath(const char *file_name)
{
    char *config_home;
    char *home;
    static char path[PATH_MAX];

    config_home = getenv("XDG_CONFIG_HOME");
    if (config_home != NULL && config_home[0] != '\0') {
        snprintf(path, sizeof(path), "%s/strayneko/%s",
                 config_home, file_name);
        return path;
    }

    home = getenv("HOME");
    if (home != NULL && home[0] != '\0') {
        snprintf(path, sizeof(path), "%s/.config/strayneko/%s",
                 home, file_name);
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

    path = GetConfigPath("bedpos");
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

    path = GetConfigPath("bedpos");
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

/* Reads the configuration file into Config. A missing file is normal;
 *  a file with an error stops the program with its line number. */
void
LoadConfigFile(void)
{
    char *path = GetConfigPath("config");
    FILE *file;
    char error[256];
    int line = 0;

    if (path == NULL) {
        return;
    }

    file = fopen(path, "r");
    if (file == NULL) {
        if (errno != ENOENT && errno != ENOTDIR) {
            fprintf(stderr, "%s: cannot read %s: %s\n",
                    ProgramName, path, strerror(errno));
        }
        return;
    }

    if (!ConfigLoadStream(&Config, file, &line, error, sizeof(error))) {
        fprintf(stderr, "%s: %s:%d: %s\n", ProgramName, path, line, error);
        fclose(file);
        exit(1);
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

/* Applies the X resource of the same name as an option. */
static void
ApplyResource(char *name)
{
    const char *value = NekoGetDefault(name);
    char error[256];

    if (value != NULL &&
        !ConfigSetOption(&Config, name, value, error, sizeof(error))) {
        fprintf(stderr, "%s: X resource %s\n", ProgramName, error);
        exit(1);
    }
}

/* Fills in whatever the command line and the configuration file left
 *  unset: first from X resources, then with the defaults. */
void
GetResources(void)
{
    if (Config.foreground[0] == '\0') {
        ApplyResource("foreground");
    }
    if (Config.background[0] == '\0') {
        ApplyResource("background");
    }
    if (Config.interval_time == 0) {
        ApplyResource("time");
    }
    if (Config.speed == 0.0) {
        ApplyResource("speed");
    }
    if (Config.scale == 0) {
        ApplyResource("scale");
    }
    if (Config.no_shape == NOTDEFINED) {
        ApplyResource("noshape");
    }

    /* Remember if the user chose fg or bg, before the defaults fill them in. */
    Config.custom_colors = Config.foreground[0] != '\0' ||
                           Config.background[0] != '\0';

    if (Config.foreground[0] == '\0') {
        snprintf(Config.foreground, sizeof(Config.foreground),
                 "%s", DEFAULT_FOREGROUND);
    }
    if (Config.background[0] == '\0') {
        snprintf(Config.background, sizeof(Config.background),
                 "%s", DEFAULT_BACKGROUND);
    }
    if (Config.interval_time == 0) {
        Config.interval_time = 125000L;
    }
    if (Config.speed == 0.0) {
        Config.speed = 13.0;
    }
    if (Config.scale == 0) {
        Config.scale = 1;
    }
    if (Config.count == 0) {
        Config.count = 1;
    }
    if (Config.no_shape == NOTDEFINED) {
        Config.no_shape = False;
    }
}

/* Allocates a color by name; exits with a message if there is no such color. */
static void
AllocColor(XColor *color, const char *name)
{
    XColor exact;

    if (!XAllocNamedColor(theDisplay, DefaultColormap(theDisplay, theScreen),
                          name, color, &exact)) {
        fprintf(stderr, "%s: Can't XAllocNamedColor(\"%s\").\n",
                ProgramName, name);
        exit(1);
    }
}

void
SetupColors(void)
{
    if (theDepth == 1) {
        snprintf(Config.foreground, sizeof(Config.foreground), "black");
        snprintf(Config.background, sizeof(Config.background), "white");
    }

    AllocColor(&theForegroundColor, Config.foreground);
    AllocColor(&theBackgroundColor, Config.background);
}

/* Chooses the colors of every cat: its coat (random ones unless the
 *  configuration says otherwise) or, if only fg/bg were set, the same
 *  colors for all. */
void
SetupCatColors(void)
{
    CoatSet list[COATS_ITEMS_MAX];
    int shuffled[COAT_MAX] = { 0 };
    int assigned[CAT_MAX_COUNT];
    int coat_count = CoatCount();
    int list_count;
    char error[256];
    Rng rng;
    const char *coats = Config.coats;

    if (theDepth == 1 || (Config.coats[0] == '\0' && Config.custom_colors)) {
        for (int i = 0; i < Config.count; i++) {
            Cats[i].foreground = theForegroundColor;
            Cats[i].background = theBackgroundColor;
        }
        return;
    }

    /* A single cat with no coat chosen keeps the classic white look;
     * several cats get random coats so that they differ. */
    if (coats[0] == '\0' && Config.count == 1) {
        coats = "white";
    }

    list_count = CoatsParse(coats, list, COATS_ITEMS_MAX,
                            error, sizeof(error));
    if (list_count < 0) {
        fprintf(stderr, "%s: coats: %s\n", ProgramName, error);
        exit(1);
    }

    /* A random order of all the coats: random cats take them in turn. */
    RngSeed(&rng, (unsigned long long)time(NULL) ^
                      ((unsigned long long)getpid() << 32));
    for (int i = 0; i < coat_count; i++) {
        shuffled[i] = i;
    }
    for (int i = coat_count - 1; i > 0; i--) {
        int j = RngRange(&rng, i + 1);
        int swap = shuffled[i];

        shuffled[i] = shuffled[j];
        shuffled[j] = swap;
    }

    CoatsAssign(list, list_count, Config.count, shuffled, assigned);

    for (int i = 0; i < Config.count; i++) {
        const Coat *coat = CoatGet(assigned[i]);

        AllocColor(&Cats[i].foreground, coat->foreground);
        AllocColor(&Cats[i].background, coat->background);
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

/* Path of the autostart entry, or NULL. The result is only valid until
 *  the next call. */
static char *
GetAutostartPath(void)
{
    static char path[PATH_MAX];

    if (!AutostartPath(path, sizeof(path),
                       getenv("XDG_CONFIG_HOME"), getenv("HOME"))) {
        return NULL;
    }

    return path;
}

/* Returns the exit code of the program. */
int
EnableAutostart(void)
{
    char program[PATH_MAX];
    char entry[PATH_MAX + 512];
    char *path = GetAutostartPath();
    ssize_t length;
    FILE *file;

    if (path == NULL) {
        fprintf(stderr, "%s: cannot find the autostart directory "
                        "(HOME is not set).\n",
                ProgramName);
        return 1;
    }

    length = readlink("/proc/self/exe", program, sizeof(program) - 1);
    if (length <= 0) {
        fprintf(stderr, "%s: cannot determine the path of the program.\n",
                ProgramName);
        return 1;
    }
    program[length] = '\0';

    if (!AutostartEntry(entry, sizeof(entry), program)) {
        fprintf(stderr, "%s: the path \"%s\" contains characters that cannot "
                        "be used in an autostart entry; install strayneko to "
                        "another location.\n",
                ProgramName, program);
        return 1;
    }

    if (!MakeDirectoryPath(path)) {
        fprintf(stderr, "%s: cannot create the directory for %s.\n",
                ProgramName, path);
        return 1;
    }

    file = fopen(path, "w");
    if (file == NULL) {
        fprintf(stderr, "%s: cannot write %s: %s\n",
                ProgramName, path, strerror(errno));
        return 1;
    }

    if (fputs(entry, file) == EOF) {
        fclose(file);
        fprintf(stderr, "%s: cannot write %s.\n", ProgramName, path);
        return 1;
    }

    if (fclose(file) != 0) {
        fprintf(stderr, "%s: cannot write %s.\n", ProgramName, path);
        return 1;
    }

    printf("Autostart enabled: %s\n", path);
    printf("strayneko will start at your next login from: %s\n", program);

    return 0;
}

/* Returns the exit code of the program. */
int
DisableAutostart(void)
{
    char *path = GetAutostartPath();

    if (path == NULL) {
        fprintf(stderr, "%s: cannot find the autostart directory "
                        "(HOME is not set).\n",
                ProgramName);
        return 1;
    }

    if (remove(path) != 0) {
        if (errno == ENOENT) {
            printf("Autostart is not enabled.\n");
            return 0;
        }
        fprintf(stderr, "%s: cannot remove %s: %s\n",
                ProgramName, path, strerror(errno));
        return 1;
    }

    printf("Autostart disabled: removed %s\n", path);

    return 0;
}

/* Creates the configuration file from the template. An existing file is
 *  never overwritten. Returns the exit code of the program. */
int
WriteConfigFile(void)
{
    char *path = GetConfigPath("config");
    FILE *file;

    if (path == NULL) {
        fprintf(stderr, "%s: cannot find the configuration directory "
                        "(HOME is not set).\n",
                ProgramName);
        return 1;
    }

    if (!MakeDirectoryPath(path)) {
        fprintf(stderr, "%s: cannot create the directory for %s.\n",
                ProgramName, path);
        return 1;
    }

    /* "x" makes fopen fail if the file already exists. */
    file = fopen(path, "wx");
    if (file == NULL) {
        if (errno == EEXIST) {
            fprintf(stderr, "%s: %s already exists; not overwriting it.\n",
                    ProgramName, path);
        } else {
            fprintf(stderr, "%s: cannot write %s: %s\n",
                    ProgramName, path, strerror(errno));
        }
        return 1;
    }

    if (!ConfigWriteTemplate(file)) {
        fclose(file);
        remove(path);
        fprintf(stderr, "%s: cannot write %s.\n", ProgramName, path);
        return 1;
    }

    if (fclose(file) != 0) {
        remove(path);
        fprintf(stderr, "%s: cannot write %s.\n", ProgramName, path);
        return 1;
    }

    printf("Created %s\n", path);
    printf("Remove the leading \"# \" from a setting to enable it.\n");

    return 0;
}
