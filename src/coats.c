#include "coats.h"

#include <stdio.h>
#include <string.h>
#include <stdint.h>

/* Membership in a group, for the table below. */
#define G(name) (1u << COAT_GROUP_##name)

/* The palette. The first coat is the classic look.
 * Columns: name, outline color, body color. */
static const Coat Coats[] = {
    { "white",    "black", "white",   G(NATURAL) | G(MONO) },
    { "black",    "black", "#292b35", G(NATURAL) | G(MONO) },
    { "gray",     "black", "#929292", G(NATURAL) | G(MONO) },
    { "peach",    "black", "#f2b994", G(NATURAL) | G(WARM) },
    { "orange",   "black", "#e99a45", G(NATURAL) | G(WARM) },
    { "caramel",  "black", "#c58a53", G(NATURAL) | G(WARM) },
    { "brown",    "black", "#80543f", G(NATURAL) | G(WARM) },
    { "cream",    "black", "#e8c99b", G(NATURAL) | G(WARM) | G(PASTEL) },
    { "slate",    "black", "#8696ab", G(NATURAL) | G(BLUES) },

    /* fantasy */
    { "yellow",   "black", "#ebd58c", G(FANTASY) | G(WARM) | G(PASTEL) },
    { "coral",    "black", "#e87970", G(FANTASY) | G(WARM) | G(PINKS) },
    { "pink",     "black", "#eba8b8", G(FANTASY) | G(PINKS) | G(PASTEL) },
    { "wine",     "black", "#a64f68", G(FANTASY) | G(PINKS) },
    { "lavender", "black", "#b9a5dd", G(FANTASY) | G(PINKS) | G(PURPLES) },
    { "indigo",   "black", "#6966a8", G(FANTASY) | G(BLUES) | G(PURPLES) },
    { "blue",     "black", "#557fc9", G(FANTASY) | G(BLUES) },
    { "sky",      "black", "#9dcbe5", G(FANTASY) | G(BLUES) | G(PASTEL) },
    { "teal",     "black", "#55bdb5", G(FANTASY) | G(BLUES) | G(GREENS) },
    { "green",    "black", "#55a77d", G(FANTASY) | G(GREENS) },
    { "mint",     "black", "#a8d5bd", G(FANTASY) | G(GREENS) | G(PASTEL) }

};

static const char *const GroupNames[COAT_GROUP_COUNT] = {
    [COAT_GROUP_NATURAL] = "natural",
    [COAT_GROUP_FANTASY] = "fantasy",
    [COAT_GROUP_MONO]    = "mono",
    [COAT_GROUP_WARM]    = "warm",
    [COAT_GROUP_PINKS]   = "pinks",
    [COAT_GROUP_PURPLES] = "purples",
    [COAT_GROUP_BLUES]   = "blues",
    [COAT_GROUP_GREENS]  = "greens",
    [COAT_GROUP_PASTEL]  = "pastel"
};

_Static_assert(COAT_GROUP_COUNT <= 32, "too many groups for a bit mask");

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

int
CoatGroupCount(void)
{
    return COAT_GROUP_COUNT;
}

const char *
CoatGroupName(int group)
{
    if (group < 0 || group >= COAT_GROUP_COUNT) {
        return NULL;
    }

    return GroupNames[group];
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

    for (int g = 0; g < COAT_GROUP_COUNT; g++) {
        if (TokenIs(start, length, GroupNames[g])) {
            *index = COAT_GROUP_ENTRY(g);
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
    if (error == NULL || error_size == 0) {
        return;
    }

    snprintf(error, error_size,
             "unknown coat or group \"%.*s\" (see strayneko(6) for the list)",
             (int)length, start);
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

/* Does the entry (COAT_RANDOM or a group) include this coat? */
static int
EntryHasCoat(int entry, int coat)
{
    if (!COAT_ENTRY_IS_GROUP(entry)) {
        return 1;
    }

    return (Coats[coat].groups >> COAT_ENTRY_GROUP(entry)) & 1u;
}

/* The first coat of `shuffled` that the entry includes and that is not
 *  taken yet. When all of them are taken, they become free again. */
static int
TakeFromShuffled(int entry, const int *shuffled, uint32_t *taken)
{
    int count = CoatCount();

    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i < count; i++) {
            uint32_t bit = (uint32_t)1 << shuffled[i];

            if (EntryHasCoat(entry, shuffled[i]) && !(*taken & bit)) {
                *taken |= bit;
                return shuffled[i];
            }
        }

        for (int i = 0; i < count; i++) {
            if (EntryHasCoat(entry, shuffled[i])) {
                *taken &= ~((uint32_t)1 << shuffled[i]);
            }
        }
    }

    return shuffled[0];
}

void
CoatsAssign(const int *list, int list_count, int cats,
            const int *shuffled, int *result)
{
    uint32_t taken = 0;

    for (int i = 0; i < cats; i++) {
        int entry = list[i % list_count];

        if (entry < 0) {
            entry = TakeFromShuffled(entry, shuffled, &taken);
        } else {
            /* A fixed coat is not handed out again to a random cat. */
            taken |= (uint32_t)1 << entry;
        }

        result[i] = entry;
    }
}
