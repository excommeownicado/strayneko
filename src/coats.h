#ifndef STRAYNEKO_COATS_H
#define STRAYNEKO_COATS_H

#include <stddef.h>
#include <stdint.h>

/* The cat coats: pairs of outline and body colors, sorted into groups.
 This module is pure logic: no X11 and no random numbers of its own. */

/* The most coats the palette may hold: a CoatSet has one bit per coat. */
#define COAT_MAX 32

/* The most entries in a list of coats. */
#define COATS_ITEMS_MAX 32

/* A set of coats; bit i stands for the coat with index i. Every entry of
 a coat list is a set: a single coat, a group, "random" (every coat) or a
 pool of several names joined with "+". */
typedef uint32_t CoatSet;

typedef enum {
    COAT_GROUP_NATURAL,
    COAT_GROUP_FANTASY,
    COAT_GROUP_MONO,
    COAT_GROUP_WARM,
    COAT_GROUP_PINKS,
    COAT_GROUP_PURPLES,
    COAT_GROUP_BLUES,
    COAT_GROUP_GREENS,
    COAT_GROUP_PASTEL,

    COAT_GROUP_COUNT
} CoatGroup;

typedef struct {
    const char *name;
    const char *foreground;     /* outline color */
    const char *background;     /* body color */
    unsigned groups;            /* bit mask: 1u << CoatGroup */
} Coat;

int CoatCount(void);

/* The coat with this index, or NULL if there is no such coat. */
const Coat *CoatGet(int index);

int CoatGroupCount(void);

/* The name of a group, or NULL if there is no such group. */
const char *CoatGroupName(int group);

/* Parses a comma-separated list such as "black, blues+greens". Each entry
 is one or more names joined with "+": coat names, group names or "random";
 the entry is the union of what they stand for, so a coat that belongs to
 several of the groups is in it only once. Case and spaces do not matter.
 An empty list means one entry with every coat. Writes up to `max` entries
 to `result` and returns how many. On a bad list returns -1 and writes a
 message to error. */
int CoatsParse(
    const char *list,
    CoatSet *result,
    int max,
    char *error,
    size_t error_size
);

/* Chooses a coat for each of `cats` cats. Cat i takes entry
 i % list_count of the list. An entry of one coat is that coat. Any other
 entry takes the first coat of `shuffled` (a permutation of all the coats
 supplied by the caller) that belongs to it and is not taken yet, so such
 cats differ from each other, and from the cats with a fixed coat, as long
 as possible. */
void CoatsAssign(
    const CoatSet *list,
    int list_count,
    int cats,
    const int *shuffled,
    int *result
);

#endif /* STRAYNEKO_COATS_H */
