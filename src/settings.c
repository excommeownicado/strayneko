#include "settings.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "parser.h"
#include "coats.h"
#include "sprites.h"

typedef enum {
    OPT_FOREGROUND,
    OPT_BACKGROUND,
    OPT_TIME,
    OPT_SPEED,
    OPT_SCALE,
    OPT_COUNT,
    OPT_COATS,
    OPT_MONITOR,
    OPT_MIN_WAIT,
    OPT_MAX_WAIT,
    OPT_BED,
    OPT_NOSHAPE
} Option;

typedef struct {
    const char *name;
    Option option;
    int takes_value;
    const char *description;   /* NULL for alternative names */
    const char *example;       /* value shown in the template */
} OptionDef;

/* Every option name that can appear on the command line or in the file,
 * in the order they are listed in the configuration file template.
 * Entries without a description are alternative names and are left out
 * of the template. */
static const OptionDef Options[] = {
    { "scale", OPT_SCALE, 1,
      "Enlarge the cat and the bed by an integer factor, 1 to 8", "1" },
    { "count", OPT_COUNT, 1,
      "Number of cats, 1 to 8", "1" },
    { "coats", OPT_COATS, 1,
      "Coats of the cats, in order (the list repeats if there are more cats); "
      "by default one cat is white and several cats get random coats",
      "random" },
    { "speed", OPT_SPEED, 1,
      "Maximum distance moved per tick at scale 1, in pixels", "13" },
    { "time", OPT_TIME, 1,
      "Animation interval in microseconds", "125000" },
    { "min-wait", OPT_MIN_WAIT, 1,
      "Minimum idle time between walks, in seconds", "20" },
    { "max-wait", OPT_MAX_WAIT, 1,
      "Maximum idle time between walks, in seconds", "150" },
    { "fg", OPT_FOREGROUND, 1,
      "Color of the outline (replaces the random coats of the cats)", "black" },
    { "foreground", OPT_FOREGROUND, 1, NULL, NULL },
    { "bg", OPT_BACKGROUND, 1,
      "Color of the body (replaces the random coats of the cats)", "white" },
    { "background", OPT_BACKGROUND, 1, NULL, NULL },
    { "bed", OPT_BED, 0,
      "Show a draggable bed (true or false)", "false" },
    { "monitor", OPT_MONITOR, 1,
      "Restrict the cat to one monitor; 0 is the first", "0" },
    { "noshape", OPT_NOSHAPE, 0,
      "Disable the X11 SHAPE extension (true or false)", "false" }
};

static const OptionDef *
FindOption(const char *name)
{
    for (size_t i = 0; i < sizeof(Options) / sizeof(Options[0]); i++) {
        if (strcmp(name, Options[i].name) == 0) {
            return &Options[i];
        }
    }

    return NULL;
}

int
ConfigOptionTakesValue(const char *name)
{
    const OptionDef *def = FindOption(name);

    return def != NULL ? def->takes_value : -1;
}

/* Always returns 0, so callers can write "return Fail(...)". */
static int
Fail(char *error, size_t error_size, const char *subject, const char *problem)
{
    if (error != NULL && error_size > 0) {
        snprintf(error, error_size, "%s: %s", subject, problem);
    }

    return 0;
}

static int
SetColor(char *destination, const char *value, const char *name,
         char *error, size_t error_size)
{
    size_t length = strlen(value);
    char problem[80];

    if (length == 0 || length >= COLOR_NAME_MAX) {
        snprintf(problem, sizeof(problem),
                 "must be a color name of 1 to %d characters",
                 COLOR_NAME_MAX - 1);
        return Fail(error, error_size, name, problem);
    }

    memcpy(destination, value, length + 1);

    return 1;
}

static int
SetCoats(char *destination, const char *value, const char *name,
         char *error, size_t error_size)
{
    size_t length = strlen(value);
    CoatSet items[COATS_ITEMS_MAX];
    char message[256];
    char problem[80];

    if (length == 0 || length >= COATS_LIST_MAX) {
        snprintf(problem, sizeof(problem),
                 "must be a list of 1 to %d characters", COATS_LIST_MAX - 1);
        return Fail(error, error_size, name, problem);
    }

    if (CoatsParse(value, items, COATS_ITEMS_MAX,
        message, sizeof(message)) < 0) {
        return Fail(error, error_size, name, message);
        }

        memcpy(destination, value, length + 1);

    return 1;
}

int
ConfigSetOption(ConfigData *config, const char *name, const char *value,
                char *error, size_t error_size)
{
    const OptionDef *def = FindOption(name);
    char problem[96];
    long number;
    double real;
    int flag;

    if (error != NULL && error_size > 0) {
        error[0] = '\0';
    }

    if (def == NULL) {
        return Fail(error, error_size, name, "unknown option");
    }

    switch (def->option) {
        case OPT_FOREGROUND:
            return SetColor(config->foreground, value, name, error, error_size);

        case OPT_BACKGROUND:
            return SetColor(config->background, value, name, error, error_size);

        case OPT_COATS:
            return SetCoats(config->coats, value, name, error, error_size);

        case OPT_TIME:
            if (!ParseLongOption(value, 1, &number) || number > INT_MAX) {
                return Fail(error, error_size, name,
                            "must be a whole number of microseconds, 1 or more");
            }
            config->interval_time = number;
            return 1;

        case OPT_SPEED:
            if (!ParseDoubleOption(value, 0.0, &real) || real <= 0.0) {
                return Fail(error, error_size, name,
                            "must be a number greater than 0");
            }
            config->speed = real;
            return 1;

        case OPT_SCALE:
            if (!ParseLongOption(value, 1, &number) || number > SPRITE_MAX_SCALE) {
                snprintf(problem, sizeof(problem),
                         "must be an integer from 1 to %d", SPRITE_MAX_SCALE);
                return Fail(error, error_size, name, problem);
            }
            config->scale = (int)number;
            return 1;

        case OPT_COUNT:
            if (!ParseLongOption(value, 1, &number) || number > CAT_MAX_COUNT) {
                snprintf(problem, sizeof(problem),
                         "must be an integer from 1 to %d", CAT_MAX_COUNT);
                return Fail(error, error_size, name, problem);
            }
            config->count = (int)number;
            return 1;

        case OPT_MONITOR:
            if (!ParseLongOption(value, 0, &number) || number > INT_MAX) {
                return Fail(error, error_size, name,
                            "must be a monitor number, 0 or more");
            }
            config->restrict_monitor = (int)number;
            return 1;

        case OPT_MIN_WAIT:
        case OPT_MAX_WAIT:
            if (!ParseLongOption(value, 0, &number) || number > INT_MAX / 2) {
                snprintf(problem, sizeof(problem),
                         "must be a whole number of seconds from 0 to %d",
                         INT_MAX / 2);
                return Fail(error, error_size, name, problem);
            }
            if (def->option == OPT_MIN_WAIT) {
                config->min_wait = (int)number;
            } else {
                config->max_wait = (int)number;
            }
            return 1;

        case OPT_BED:
        case OPT_NOSHAPE:
            if (!ParseBoolOption(value, &flag)) {
                return Fail(error, error_size, name, "must be true or false");
            }
            if (def->option == OPT_BED) {
                config->bed = flag;
            } else {
                config->no_shape = flag;
            }
            return 1;
    }

    return Fail(error, error_size, name, "unknown option");
}

/* ---- configuration file ---- */

static int
IsBlank(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static int
ParseLine(ConfigData *config, const char *line, char *error, size_t error_size)
{
    char name[32];
    char value[128];
    const char *name_start = line;
    const char *name_end;
    const char *value_start;
    const char *value_end;
    const char *equals;
    size_t name_length;
    size_t value_length;

    while (IsBlank(*name_start)) {
        name_start++;
    }

    /* Empty lines and comments are ignored. */
    if (*name_start == '\0' || *name_start == '#') {
        return 1;
    }

    equals = strchr(name_start, '=');
    if (equals == NULL) {
        return Fail(error, error_size, "syntax error",
                    "expected \"name = value\"");
    }

    name_end = equals;
    while (name_end > name_start && IsBlank(name_end[-1])) {
        name_end--;
    }

    name_length = (size_t)(name_end - name_start);
    if (name_length == 0 || name_length >= sizeof(name)) {
        return Fail(error, error_size, "syntax error",
                    "missing or too long option name");
    }
    memcpy(name, name_start, name_length);
    name[name_length] = '\0';

    value_start = equals + 1;
    while (IsBlank(*value_start)) {
        value_start++;
    }

    value_end = value_start + strlen(value_start);
    while (value_end > value_start && IsBlank(value_end[-1])) {
        value_end--;
    }

    value_length = (size_t)(value_end - value_start);
    if (value_length >= sizeof(value)) {
        return Fail(error, error_size, name, "value is too long");
    }
    memcpy(value, value_start, value_length);
    value[value_length] = '\0';

    return ConfigSetOption(config, name, value, error, error_size);
}

int
ConfigLoadStream(ConfigData *config, FILE *stream, int *error_line,
                 char *error, size_t error_size)
{
    char line[512];
    int number = 0;

    while (fgets(line, sizeof(line), stream) != NULL) {
        size_t length = strlen(line);

        number++;

        /* A line that did not fit in the buffer cannot be valid. */
        if (length == sizeof(line) - 1 && line[length - 1] != '\n') {
            *error_line = number;
            return Fail(error, error_size, "syntax error", "line is too long");
        }

        if (!ParseLine(config, line, error, error_size)) {
            *error_line = number;
            return 0;
        }
    }

    return 1;
}

static int
WriteCoatList(FILE *stream)
{
    if (fputs("# Available: ", stream) == EOF) {
        return 0;
    }

    for (int i = 0; i < CoatCount(); i++) {
        if (fprintf(stream, "%s, ", CoatGet(i)->name) < 0) {
            return 0;
        }
    }

    if (fputs("random\n# Groups (a random coat of the group): ", stream) == EOF) {
        return 0;
    }

    for (int i = 0; i < CoatGroupCount(); i++) {
        if (fprintf(stream, "%s%s", CoatGroupName(i),
            i + 1 < CoatGroupCount() ? ", " : "\n") < 0) {
            return 0;
            }
    }
    
    if (fputs("# Join names with \"+\" to give a cat a random coat from a pool: "
              "natural+pinks, or black+blues\n", stream) == EOF) {
        return 0;
    }

    return 1;
}

int
ConfigWriteTemplate(FILE *stream)
{
    if (fputs("# strayneko configuration\n"
        "#\n"
        "# Remove the leading \"# \" from a setting to enable it.\n"
        "# Comments must be on their own lines, not after a value.\n",
        stream) == EOF) {
        return 0;
        }

        for (size_t i = 0; i < sizeof(Options) / sizeof(Options[0]); i++) {
            const OptionDef *def = &Options[i];

            if (def->description == NULL) {
                continue;
            }

            if (fprintf(stream, "\n# %s\n", def->description) < 0) {
                return 0;
            }

            if (def->option == OPT_COATS && !WriteCoatList(stream)) {
                return 0;
            }

            if (fprintf(stream, "# %s = %s\n", def->name, def->example) < 0) {
                return 0;
            }
        }

        return 1;
}
