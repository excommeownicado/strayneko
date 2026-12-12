#include <errno.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "parser.h"

int
ParseLongOption(
    const char *value,
    long minimum,
    long *result)
{
    char *end;
    long parsed;

    errno = 0;
    parsed = strtol(value, &end, 10);

    if (end == value ||
        *end != '\0' ||
        errno == ERANGE ||
        parsed < minimum) {
        return 0;
    }

    *result = parsed;

    return 1;
}

int
ParseDoubleOption(
    const char *value,
    double minimum,
    double *result)
{
    char *end;
    double parsed;

    errno = 0;
    parsed = strtod(value, &end);

    if (end == value ||
        *end != '\0' ||
        errno == ERANGE ||
        !isfinite(parsed) ||
        parsed < minimum) {
        return 0;
    }

    *result = parsed;

    return 1;
}

int
ParseBoolOption(const char *value, int *result)
{
    static const char *const true_words[] = { "true", "yes", "on", "1" };
    static const char *const false_words[] = { "false", "no", "off", "0" };

    for (size_t i = 0; i < sizeof(true_words) / sizeof(true_words[0]); i++) {
        if (strcmp(value, true_words[i]) == 0) {
            *result = 1;
            return 1;
        }
    }

    for (size_t i = 0; i < sizeof(false_words) / sizeof(false_words[0]); i++) {
        if (strcmp(value, false_words[i]) == 0) {
            *result = 0;
            return 1;
        }
    }

    return 0;
}
