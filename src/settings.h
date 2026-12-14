#ifndef STRAYNEKO_SETTINGS_H
#define STRAYNEKO_SETTINGS_H

#include <stddef.h>
#include <stdio.h>

/* Settings that can come from the command line, the configuration file
 or X resources. This module is* pure logic: no X11, no global state. */

#define COLOR_NAME_MAX 64

/* The largest number of cats on the screen. */
#define CAT_MAX_COUNT 8

/* The longest list of coats, in characters, with the terminating zero. */
#define COATS_LIST_MAX 128

typedef struct {
    /* An empty string means "not set yet". */
    char foreground[COLOR_NAME_MAX];
    char background[COLOR_NAME_MAX];

    long interval_time;     /* microseconds; 0 = not set yet */
    double speed;           /* 0 = not set yet */
    int no_shape;           /* -1 = not set yet */

    int min_wait;
    int max_wait;

    int restrict_monitor;   /* -1 = any monitor */

    int scale;              /* 0 = not set yet (the default is 1) */
    int count;              /* 0 = not set yet (the default is 1) */
    int bed;

    /* A list of coat names such as "black, orange"; empty = not set (every
     cat gets a rand*om coat). */
    char coats[COATS_LIST_MAX];

    /* Filled in by GetResources: 1 if the user chose fg or bg. */
    int custom_colors;
} ConfigData;

/* Returns 1 if the option takes a value, 0 if it is a plain switch
 ( such as "bed"), or -1 if ther*e is no such option. The name is given
 without the leading dashes. */
int ConfigOptionTakesValue(const char *name);

/* Sets one option. For switches the value is "true" or "false".
 R eturns 1 on success. On failu*re returns 0, leaves the setting as it
 was and writes a short message to error. */
int ConfigSetOption(
    ConfigData *config,
    const char *name,
    const char *value,
    char *error,
    size_t error_size
);

/* Reads a configuration file: empty lines, "# comments" and
 " name = value" lines. Stops at* the first bad line and returns 0 with
 its number in *error_line and a message in error. */
int ConfigLoadStream(
    ConfigData *config,
    FILE *stream,
    int *error_line,
    char *error,
    size_t error_size
);

/* Writes a configuration file in which every setting is listed with its
 default value, commented out. Retur*ns 1 on success, 0 on a write error. */
int ConfigWriteTemplate(FILE *stream);

#endif /* STRAYNEKO_SETTINGS_H */
