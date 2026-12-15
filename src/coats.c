#include "coats.h"

#include <stdio.h>
#include <string.h>

/* The palette. The first coat is the classic look.
 * Columns: name, outline color, body color. */
static const Coat Coats[] = {
    { "white",    "black", "white"   },
    { "black",    "black", "#292b35" },
    { "gray",     "black", "#929292" },
    { "peach",    "black", "#f2b994" },
    { "orange",   "black", "#e99a45" },
    { "caramel",  "black", "#c58a53" },
    { "brown",    "black", "#80543f" },
    { "cream",    "black", "#e8c99b" },
    { "slate",    "black", "#8696ab" },

    { "yellow",   "black", "#ebd58c" },
    { "coral",    "black", "#e87970" },
    { "pink",     "black", "#eba8b8" },
    { "wine",     "black", "#a64f68" },
    { "lavender", "black", "#b9a5dd" },
    { "indigo",   "black", "#6966a8" },
    { "blue",     "black", "#557fc9" },
    { "sky",      "black", "#9dcbe5" },
    { "teal",     "black", "#55bdb5" },
    { "green",    "black", "#55a77d" },
    { "mint",     "black", "#a8d5bd" }

};

_Static_assert(sizeof(Coats) / sizeof(Coats[0]) <= COAT_MAX,
               "the palette is larger than COAT_MAX");

int
CoatCount(void)
{
    return (int)(sizeof(Coats) / sizeof(Coats[0]));
}

const Coat *
CoatGet(int index)
{
    if (index < 0 || index >= CoatCount()) {
        return NULL;
    }

    return &Coats[index];
}

/* Does the text [start, start + length) spell `name`, ignoring case? */
static int
TokenIs(const char *start, size_t length, const char *name)
{
    if (strlen(name) != length) {
        return 0;
    }

    for (size_t i = 0; i < length; i++) {
        char c = start[i];

        if (c >= 'A' && c <= 'Z') {
            c = (char)(c - 'A' + 'a');
        }
        if (c != name[i]) {
            return 0;
        }
    }

    return 1;
}

/* Finds a coat (or "random") by name. Returns 1 and sets *index if found. */
static int
Lookup(const char *start, size_t length, int *index)
{
    if (TokenIs(start, length, "random")) {
        *index = COAT_RANDOM;
        return 1;
    }

    for (int i = 0; i < CoatCount(); i++) {
        if (TokenIs(start, length, Coats[i].name)) {
            *index = i;
            return 1;
        }
    }

    return 0;
}

static void
SetError(char *error, size_t error_size, const char *message)
{
    if (error != NULL && error_size > 0) {
        snprintf(error, error_size, "%s", message);
    }
}

static void
UnknownCoat(char *error, size_t error_size, const char *start, size_t length)
{
    size_t used;

    if (error == NULL || error_size == 0) {
        return;
    }

    snprintf(error, error_size, "unknown coat \"%.*s\" (available: ",
             (int)length, start);

    for (int i = 0; i < CoatCount(); i++) {
        used = strlen(error);
        snprintf(error + used, error_size - used, "%s, ", Coats[i].name);
    }

    used = strlen(error);
    snprintf(error + used, error_size - used, "random)");
}

int
CoatsParse(const char *list, int *result, int max,
           char *error, size_t error_size)
{
    const char *p = list;
    int count = 0;

    /* An empty list is the default: a random coat for every cat. */
    if (list[0] == '\0') {
        result[0] = COAT_RANDOM;
        return 1;
    }

    for (;;) {
        const char *comma = strchr(p, ',');
        const char *start = p;
        const char *end = comma != NULL ? comma : p + strlen(p);
        int index;

        while (start < end && (*start == ' ' || *start == '\t')) {
            start++;
        }
        while (end > start && (end[-1] == ' ' || end[-1] == '\t')) {
            end--;
        }

        if (end == start) {
            SetError(error, error_size, "empty name in the list of coats");
            return -1;
        }

        if (!Lookup(start, (size_t)(end - start), &index)) {
            UnknownCoat(error, error_size, start, (size_t)(end - start));
            return -1;
        }

        if (count >= max) {
            SetError(error, error_size, "too many coats in the list");
            return -1;
        }
        result[count++] = index;

        if (comma == NULL) {
            break;
        }
        p = comma + 1;
    }

    return count;
}

void
CoatsAssign(const int *list, int list_count, int cats,
            const int *shuffled, int *result)
{
    int next_random = 0;

    for (int i = 0; i < cats; i++) {
        int entry = list[i % list_count];

        if (entry == COAT_RANDOM) {
            entry = shuffled[next_random % CoatCount()];
            next_random++;
        }

        result[i] = entry;
    }
}
