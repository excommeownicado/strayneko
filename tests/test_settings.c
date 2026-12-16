#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "settings.h"
#include "sprites.h"

/* A configuration with nothing set yet, as the program starts. */
static ConfigData
Fresh(void)
{
    ConfigData config;

    memset(&config, 0, sizeof(config));
    config.no_shape = -1;
    config.restrict_monitor = -1;
    config.min_wait = 20;
    config.max_wait = 150;

    return config;
}

static int
Accepts(const char *name, const char *value)
{
    ConfigData config = Fresh();
    char error[256] = "";

    return ConfigSetOption(&config, name, value, error, sizeof(error));
}

static void
TestOptionNames(void)
{
    assert(ConfigOptionTakesValue("scale") == 1);
    assert(ConfigOptionTakesValue("count") == 1);
    assert(ConfigOptionTakesValue("fg") == 1);
    assert(ConfigOptionTakesValue("foreground") == 1);
    assert(ConfigOptionTakesValue("min-wait") == 1);
    assert(ConfigOptionTakesValue("bed") == 0);
    assert(ConfigOptionTakesValue("noshape") == 0);
    assert(ConfigOptionTakesValue("bogus") == -1);
    assert(ConfigOptionTakesValue("") == -1);

    assert(!Accepts("bogus", "1"));
    assert(!Accepts("", "1"));
}

static void
TestNumbers(void)
{
    char text[32];

    /* scale */
    assert(Accepts("scale", "1"));
    snprintf(text, sizeof(text), "%d", SPRITE_MAX_SCALE);
    assert(Accepts("scale", text));
    snprintf(text, sizeof(text), "%d", SPRITE_MAX_SCALE + 1);
    assert(!Accepts("scale", text));
    assert(!Accepts("scale", "0"));
    assert(!Accepts("scale", "-1"));
    assert(!Accepts("scale", "abc"));
    assert(!Accepts("scale", ""));
    assert(!Accepts("scale", "2.5"));

    /* count */
    assert(Accepts("count", "1"));
    snprintf(text, sizeof(text), "%d", CAT_MAX_COUNT);
    assert(Accepts("count", text));
    snprintf(text, sizeof(text), "%d", CAT_MAX_COUNT + 1);
    assert(!Accepts("count", text));
    assert(!Accepts("count", "0"));
    assert(!Accepts("count", "-1"));
    assert(!Accepts("count", "two"));

    /* time */
    assert(Accepts("time", "1"));
    assert(Accepts("time", "125000"));
    snprintf(text, sizeof(text), "%d", INT_MAX);
    assert(Accepts("time", text));
    snprintf(text, sizeof(text), "%ld", (long)INT_MAX + 1);
    assert(!Accepts("time", text));
    assert(!Accepts("time", "0"));
    assert(!Accepts("time", "-5"));
    assert(!Accepts("time", "abc"));

    /* speed */
    assert(Accepts("speed", "13"));
    assert(Accepts("speed", "1.5"));
    assert(!Accepts("speed", "-1"));
    assert(!Accepts("speed", "inf"));
    assert(!Accepts("speed", "nan"));
    assert(!Accepts("speed", "fast"));
    assert(!Accepts("speed", "0"));

    /* monitor */
    assert(Accepts("monitor", "0"));
    assert(Accepts("monitor", "3"));
    snprintf(text, sizeof(text), "%d", INT_MAX);
    assert(Accepts("monitor", text));
    snprintf(text, sizeof(text), "%ld", (long)INT_MAX + 1);
    assert(!Accepts("monitor", text));
    assert(!Accepts("monitor", "-1"));
    assert(!Accepts("monitor", "left"));

    /* waits */
    assert(Accepts("min-wait", "0"));
    assert(Accepts("max-wait", "150"));
    snprintf(text, sizeof(text), "%d", INT_MAX / 2);
    assert(Accepts("min-wait", text));
    assert(Accepts("max-wait", text));
    snprintf(text, sizeof(text), "%d", INT_MAX / 2 + 1);
    assert(!Accepts("min-wait", text));
    assert(!Accepts("max-wait", text));
    assert(!Accepts("min-wait", "-1"));
    assert(!Accepts("max-wait", "soon"));
}

static void
TestColors(void)
{
    char longest[COLOR_NAME_MAX + 1];

    assert(Accepts("fg", "red"));
    assert(Accepts("foreground", "red"));
    assert(Accepts("bg", "#ff8800"));
    assert(Accepts("background", "#ff8800"));
    assert(!Accepts("fg", ""));

    memset(longest, 'a', sizeof(longest));

    longest[COLOR_NAME_MAX - 1] = '\0';
    assert(Accepts("fg", longest));

    longest[COLOR_NAME_MAX - 1] = 'a';
    longest[COLOR_NAME_MAX] = '\0';
    assert(!Accepts("fg", longest));
}

static void
TestCoats(void)
{
    char longest[COATS_LIST_MAX + 1];
    ConfigData config = Fresh();
    char error[256] = "";
    int ok;

    assert(ConfigOptionTakesValue("coats") == 1);

    assert(Accepts("coats", "black"));
    assert(Accepts("coats", "black, orange"));
    assert(Accepts("coats", "WHITE,Gray"));
    assert(Accepts("coats", "random"));
    assert(!Accepts("coats", ""));
    assert(!Accepts("coats", "blak"));
    assert(!Accepts("coats", "black,,gray"));
    assert(!Accepts("coats", "black,"));
    assert(Accepts("coats", "natural+pinks"));
    assert(Accepts("coats", "black, blues + greens"));
    assert(!Accepts("coats", "natural+"));
    assert(!Accepts("coats", "+natural"));

    memset(longest, 'a', sizeof(longest));
    longest[COATS_LIST_MAX] = '\0';
    assert(!Accepts("coats", longest));

    ok = ConfigSetOption(&config, "coats", "black, orange",
                         error, sizeof(error));
    assert(ok);
    assert(strcmp(config.coats, "black, orange") == 0);

    /* a rejected list leaves the setting untouched */
    ok = ConfigSetOption(&config, "coats", "blak", error, sizeof(error));
    assert(!ok);
    assert(strcmp(config.coats, "black, orange") == 0);
    assert(strstr(error, "blak") != NULL);
}

static void
TestSwitches(void)
{
    const char *names[] = { "bed", "noshape" };
    const char *yes[] = { "true", "yes", "on", "1" };
    const char *no[] = { "false", "no", "off", "0" };

    for (size_t n = 0; n < sizeof(names) / sizeof(names[0]); n++) {
        for (size_t i = 0; i < sizeof(yes) / sizeof(yes[0]); i++) {
            assert(Accepts(names[n], yes[i]));
        }
        for (size_t i = 0; i < sizeof(no) / sizeof(no[0]); i++) {
            assert(Accepts(names[n], no[i]));
        }
        assert(!Accepts(names[n], "maybe"));
        assert(!Accepts(names[n], ""));
    }
}

static void
TestValuesAreStored(void)
{
    ConfigData config = Fresh();
    char error[256] = "";
    int ok;

    ok = ConfigSetOption(&config, "scale", "3", error, sizeof(error));
    assert(ok);
    assert(config.scale == 3);

    /* a later value (for example from the command line) wins */
    ok = ConfigSetOption(&config, "scale", "5", error, sizeof(error));
    assert(ok);
    assert(config.scale == 5);

    /* a rejected value leaves the setting untouched */
    ok = ConfigSetOption(&config, "scale", "abc", error, sizeof(error));
    assert(!ok);
    assert(config.scale == 5);
    assert(strstr(error, "scale") != NULL);

    ok = ConfigSetOption(&config, "bed", "true", error, sizeof(error));
    assert(ok);
    assert(config.bed == 1);
    ok = ConfigSetOption(&config, "bed", "false", error, sizeof(error));
    assert(ok);
    assert(config.bed == 0);

    ok = ConfigSetOption(&config, "noshape", "yes", error, sizeof(error));
    assert(ok);
    assert(config.no_shape == 1);
    ok = ConfigSetOption(&config, "noshape", "no", error, sizeof(error));
    assert(ok);
    assert(config.no_shape == 0);
}

/* Loads a configuration given as text. */
static int
Load(ConfigData *config, const char *text, int *line,
     char *error, size_t error_size)
{
    FILE *file = tmpfile();
    int ok;

    if (file == NULL) {
        perror("tmpfile");
        abort();
    }

    fputs(text, file);
    rewind(file);
    ok = ConfigLoadStream(config, file, line, error, error_size);
    fclose(file);

    return ok;
}

static void
TestFile(void)
{
    ConfigData config = Fresh();
    char error[256] = "";
    int line = 0;
    int ok;

    ok = Load(&config,
              "# strayneko settings\n"
              "\n"
              "scale = 3\n"
              "speed=8.5\n"
              "  fg   =   #112233  \n"
              "bg = white\r\n"
              "bed = true\n"
              "noshape = false\n"
              "min-wait = 5\n"
              "max-wait = 10\n"
              "time = 100000\n"
              "monitor = 1",
              &line, error, sizeof(error));

    assert(ok);
    assert(config.scale == 3);
    assert(config.speed == 8.5);
    assert(strcmp(config.foreground, "#112233") == 0);
    assert(strcmp(config.background, "white") == 0);
    assert(config.bed == 1);
    assert(config.no_shape == 0);
    assert(config.min_wait == 5);
    assert(config.max_wait == 10);
    assert(config.interval_time == 100000);
    assert(config.restrict_monitor == 1);

    /* an empty file changes nothing */
    config = Fresh();
    ok = Load(&config, "", &line, error, sizeof(error));
    assert(ok);
    assert(config.scale == 0);
    assert(config.max_wait == 150);
}

static void
TestFileErrors(void)
{
    static const struct {
        const char *text;
        int line;
    } cases[] = {
        { "scale = 2\nspeed = abc\n", 2 },
        { "bogus = 1\n", 1 },
        { "\n\nscale 3\n", 3 },
        { "= 3\n", 1 },
        { "scale =\n", 1 },
        { "scale = 99\n", 1 },
        { "bed = maybe\n", 1 }
    };
    ConfigData config;
    char error[256] = "";
    char text[700];
    int line;
    int ok;

    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        config = Fresh();
        error[0] = '\0';
        line = 0;

        ok = Load(&config, cases[i].text, &line, error, sizeof(error));
        assert(!ok);
        assert(line == cases[i].line);
        assert(error[0] != '\0');
    }

    /* the message names the offending option */
    config = Fresh();
    ok = Load(&config, "speed = abc\n", &line, error, sizeof(error));
    assert(!ok);
    assert(strstr(error, "speed") != NULL);

    /* a line that is far too long is rejected, even as a comment */
    memset(text, 'a', 600);
    text[0] = '#';
    text[600] = '\n';
    text[601] = '\0';
    config = Fresh();
    line = 0;
    ok = Load(&config, text, &line, error, sizeof(error));
    assert(!ok);
    assert(line == 1);
}

static void
TestTemplate(void)
{
    static const char *const names[] = {
        "scale", "count", "coats", "speed", "time", "min-wait", "max-wait",
        "fg", "bg", "bed", "monitor", "noshape"
    };
    ConfigData config = Fresh();
    char error[256] = "";
    char settings[2048] = "\n";
    char line[512];
    size_t used = strlen(settings);
    int error_line = 0;
    int ok;
    FILE *file = tmpfile();

    if (file == NULL) {
        perror("tmpfile");
        abort();
    }

    ok = ConfigWriteTemplate(file);
    assert(ok);

    /* as written, every setting is commented out: nothing changes */
    rewind(file);
    ok = ConfigLoadStream(&config, file, &error_line, error, sizeof(error));
    assert(ok);
    assert(config.scale == 0);
    assert(config.foreground[0] == '\0');
    assert(config.no_shape == -1);

    /* collect the settings with the comment mark removed */
    rewind(file);
    while (fgets(line, sizeof(line), file) != NULL) {
        if (strncmp(line, "# ", 2) == 0 && strstr(line, " = ") != NULL) {
            int length = snprintf(settings + used, sizeof(settings) - used,
                                  "%s", line + 2);

            if (length < 0 || (size_t)length >= sizeof(settings) - used) {
                abort();
            }
            used += (size_t)length;
        }
    }
    fclose(file);

    /* every option is in the template */
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        char pattern[32];

        snprintf(pattern, sizeof(pattern), "\n%s = ", names[i]);
        assert(strstr(settings, pattern) != NULL);
    }

    /* with the comment marks removed, all of them are valid defaults */
    config = Fresh();
    ok = Load(&config, settings, &error_line, error, sizeof(error));
    assert(ok);
    assert(config.scale == 1);
    assert(config.count == 1);
    assert(strcmp(config.coats, "random") == 0);
    assert(config.speed == 13.0);
    assert(config.interval_time == 125000);
    assert(config.min_wait == 20);
    assert(config.max_wait == 150);
    assert(strcmp(config.foreground, "black") == 0);
    assert(strcmp(config.background, "white") == 0);
    assert(config.bed == 0);
    assert(config.restrict_monitor == 0);
    assert(config.no_shape == 0);
}

int
main(void)
{
    TestOptionNames();
    TestNumbers();
    TestColors();
    TestCoats();
    TestSwitches();
    TestValuesAreStored();
    TestFile();
    TestFileErrors();
    TestTemplate();

    printf("settings tests passed\n");

    return 0;
}
