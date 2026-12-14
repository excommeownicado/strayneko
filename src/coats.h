#ifndef STRAYNEKO_COATS_H
#define STRAYNEKO_COATS_H

#include <stddef.h>

/* The cat coats: pairs of outline and body colors. This module is pure
 logic: no X11 and no random* numbers of its own. */

/* An entry of a coat list meaning "a random coat". */
#define COAT_RANDOM (-1)

/* The most coats the palette may hold. */
#define COAT_MAX 16

/* The most entries in a list of coats. */
#define COATS_ITEMS_MAX 32

typedef struct {
    const char *name;
    const char *foreground;     /* outline color */
    const char *background;     /* body color */
} Coat;

int CoatCount(void);

/* The coat with this index, or NULL if there is no such coat. */
const Coat *CoatGet(int index);

/* Parses a comma-separated list of coat names such as "black, orange"
 ( case does not matter; "ran*dom" stands for COAT_RANDOM). An empty list
 means one random coat. Writes up to `max` entries to `result` and
 returns how many. On a bad list returns -1 and writes a message to
 error. */
int CoatsParse(
    const char *list,
    int *result,
    int max,
    char *error,
    size_t error_size
);

/* Chooses a coat for each of `cats` cats. Cat i takes entry
 i % list_count of the list.* Every COAT_RANDOM entry takes the next coat
 of `shuffled`, a permutation of all the coats supplied by the caller,
so random cats differ from each other as long as possible. */
void CoatsAssign(
    const int *list,
    int list_count,
    int cats,
    const int *shuffled,
    int *result
);

#endif /* STRAYNEKO_COATS_H */
