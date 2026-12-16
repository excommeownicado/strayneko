#include "coats.h"

#include <stdio.h>
#include <string.h>
#include <stdint.h>

/* Membership in a group, for the table below. */
#define G(name) (1u << COAT_GROUP_##name)

/* The palette. The first coat is the classic look.
 * Columns: name, outline color, body color. */
/* clang-format off */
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
/* clang-format on */

static const char *const GroupNames[COAT_GROUP_COUNT] = {
    [COAT_GROUP_NATURAL] = "natural",
    [COAT_GROUP_FANTASY] = "fantasy",
    [COAT_GROUP_MONO] = "mono",
    [COAT_GROUP_WARM] = "warm",
    [COAT_GROUP_PINKS] = "pinks",
    [COAT_GROUP_PURPLES] = "purples",
    [COAT_GROUP_BLUES] = "blues",
    [COAT_GROUP_GREENS] = "greens",
    [COAT_GROUP_PASTEL] = "pastel"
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

_Static_assert(COAT_MAX <= 32, "a CoatSet holds at most 32 coats");

/* The set of every coat. */
static CoatSet
AllCoats(void)
{
    int count = CoatCount();

    return count >= 32 ? ~(CoatSet)0 : ((CoatSet)1 << count) - 1;
}

/* The set of the coats of a group. */
static CoatSet
GroupCoats(int group)
{
    CoatSet set = 0;

    for (int i = 0; i < CoatCount(); i++) {
        if ((Coats[i].groups >> group) & 1u) {
            set |= (CoatSet)1 << i;
        }
    }

    return set;
}

/* What a name stands for: a coat, a group or "random" (every coat).
 *  Returns the empty set if there is no such name. */
static CoatSet
Lookup(const char *start, size_t length)
{
    if (TokenIs(start, length, "random")) {
        return AllCoats();
    }

    for (int i = 0; i < CoatCount(); i++) {
        if (TokenIs(start, length, Coats[i].name)) {
            return (CoatSet)1 << i;
        }
    }

    for (int g = 0; g < COAT_GROUP_COUNT; g++) {
        if (TokenIs(start, length, GroupNames[g])) {
            return GroupCoats(g);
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

/* Cuts spaces and tabs off both ends of [*start, *end). */
static void
Trim(const char **start, const char **end)
{
    while (*start < *end && (**start == ' ' || **start == '\t')) {
        (*start)++;
    }
    while (*end > *start && ((*end)[-1] == ' ' || (*end)[-1] == '\t')) {
        (*end)--;
    }
}

/* Parses one entry, [start, end): names joined with "+". Returns 1 and
 *  sets *set to their union, or returns 0 and writes a message. */
static int
ParseEntry(const char *start, const char *end, CoatSet *set,
           char *error, size_t error_size)
{
    CoatSet pool = 0;

    for (;;) {
        const char *plus = memchr(start, '+', (size_t)(end - start));
        const char *token = start;
        const char *token_end = plus != NULL ? plus : end;
        CoatSet found;

        Trim(&token, &token_end);

        if (token_end == token) {
            SetError(error, error_size, "empty name in the list of coats");
            return 0;
        }

        found = Lookup(token, (size_t)(token_end - token));
        if (found == 0) {
            UnknownCoat(error, error_size, token, (size_t)(token_end - token));
            return 0;
        }

        pool |= found;

        if (plus == NULL) {
            break;
        }
        start = plus + 1;
    }

    *set = pool;

    return 1;
}

int
CoatsParse(const char *list, CoatSet *result, int max,
           char *error, size_t error_size)
{
    const char *p = list;
    int count = 0;

    /* An empty list is the default: a random coat for every cat. */
    if (list[0] == '\0') {
        result[0] = AllCoats();
        return 1;
    }

    for (;;) {
        const char *comma = strchr(p, ',');
        const char *end = comma != NULL ? comma : p + strlen(p);
        CoatSet set;

        if (!ParseEntry(p, end, &set, error, error_size)) {
            return -1;
        }

        if (count >= max) {
            SetError(error, error_size, "too many coats in the list");
            return -1;
        }
        result[count++] = set;

        if (comma == NULL) {
            break;
        }
        p = comma + 1;
    }

    return count;
}

/* An entry that holds exactly one coat. */
static int
IsSingleCoat(CoatSet set)
{
    return set != 0 && (set & (set - 1)) == 0;
}

/* The index of the only coat of such an entry. */
static int
SingleCoat(CoatSet set)
{
    int index = 0;

    while (((set >> index) & 1u) == 0) {
        index++;
    }

    return index;
}

/* The first coat of `shuffled` that the pool includes and that is not
 *  taken yet. When all of them are taken, they become free again. */
static int
TakeFromShuffled(CoatSet pool, const int *shuffled, CoatSet *taken)
{
    int count = CoatCount();

    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i < count; i++) {
            CoatSet bit = (CoatSet)1 << shuffled[i];

            if ((pool & bit) && !(*taken & bit)) {
                *taken |= bit;
                return shuffled[i];
            }
        }

        *taken &= ~pool;
    }

    return shuffled[0];
}

void
CoatsAssign(const CoatSet *list, int list_count, int cats,
            const int *shuffled, int *result)
{
    CoatSet taken = 0;

    /* First reserve every fixed coat, wherever it is in the list, so that
     * a random cat can never take the coat of a cat that comes later. */
    for (int i = 0; i < cats; i++) {
        CoatSet set = list[i % list_count];

        if (IsSingleCoat(set)) {
            taken |= set;
        }
    }

    for (int i = 0; i < cats; i++) {
        CoatSet set = list[i % list_count];

        if (IsSingleCoat(set)) {
            result[i] = SingleCoat(set);
        } else {
            result[i] = TakeFromShuffled(set, shuffled, &taken);
        }
    }
}
