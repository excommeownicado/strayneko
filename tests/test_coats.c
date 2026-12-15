#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "coats.h"

/* Index of the coat with this name; stops the test if there is none. */
static int
Index(const char *name)
{
    for (int i = 0; i < CoatCount(); i++) {
        if (strcmp(CoatGet(i)->name, name) == 0) {
            return i;
        }
    }

    fprintf(stderr, "no coat named %s\n", name);
    abort();
}

static void
TestPalette(void)
{
    assert(CoatCount() >= 1 && CoatCount() <= COAT_MAX);

    for (int i = 0; i < CoatCount(); i++) {
        const Coat *coat = CoatGet(i);

        assert(coat != NULL);
        assert(coat->name[0] != '\0');
        assert(coat->foreground[0] != '\0');
        assert(coat->background[0] != '\0');

        /* an outline of the body's color would be invisible */
        assert(strcmp(coat->foreground, coat->background) != 0);

        assert(strcmp(coat->name, "random") != 0);

        for (int j = i + 1; j < CoatCount(); j++) {
            assert(strcmp(coat->name, CoatGet(j)->name) != 0);
        }
    }

    assert(CoatGet(-1) == NULL);
    assert(CoatGet(CoatCount()) == NULL);
}

static void
TestParse(void)
{
    int items[COATS_ITEMS_MAX];
    char error[256] = "";
    char text[256];
    int count;

    count = CoatsParse("black", items, COATS_ITEMS_MAX, error, sizeof(error));
    assert(count == 1);
    assert(items[0] == Index("black"));

    /* spaces and capital letters do not matter */
    count = CoatsParse(" Black , ORANGE ", items, COATS_ITEMS_MAX,
                       error, sizeof(error));
    assert(count == 2);
    assert(items[0] == Index("black"));
    assert(items[1] == Index("orange"));

    count = CoatsParse("white, random, gray", items, COATS_ITEMS_MAX,
                       error, sizeof(error));
    assert(count == 3);
    assert(items[0] == Index("white"));
    assert(items[1] == COAT_RANDOM);
    assert(items[2] == Index("gray"));

    /* an empty list is the default: a random coat */
    count = CoatsParse("", items, COATS_ITEMS_MAX, error, sizeof(error));
    assert(count == 1);
    assert(items[0] == COAT_RANDOM);

    /* the message names the unknown coat */
    count = CoatsParse("black, blak", items, COATS_ITEMS_MAX,
                       error, sizeof(error));
    assert(count == -1);
    assert(strstr(error, "blak") != NULL);

    count = CoatsParse("black,,gray", items, COATS_ITEMS_MAX,
                       error, sizeof(error));
    assert(count == -1);
    count = CoatsParse("black,", items, COATS_ITEMS_MAX, error, sizeof(error));
    assert(count == -1);
    count = CoatsParse(", black", items, COATS_ITEMS_MAX, error, sizeof(error));
    assert(count == -1);

    /* the longest allowed list, and one entry too many */
    text[0] = '\0';
    for (int i = 0; i < COATS_ITEMS_MAX; i++) {
        strcat(text, i == 0 ? "white" : ",white");
    }
    count = CoatsParse(text, items, COATS_ITEMS_MAX, error, sizeof(error));
    assert(count == COATS_ITEMS_MAX);

    strcat(text, ",white");
    count = CoatsParse(text, items, COATS_ITEMS_MAX, error, sizeof(error));
    assert(count == -1);
}

static void
TestAssign(void)
{
    int shuffled[COAT_MAX] = {0};
    int result[COAT_MAX + 1];
    int count = CoatCount();

    /* any permutation will do: here, the coats in reverse order */
    for (int i = 0; i < count; i++) {
        shuffled[i] = count - 1 - i;
    }

    /* a list repeats when there are more cats than entries */
    {
        int list[] = { Index("black"), Index("orange") };

        CoatsAssign(list, 2, 5, shuffled, result);
        assert(result[0] == Index("black"));
        assert(result[1] == Index("orange"));
        assert(result[2] == Index("black"));
        assert(result[3] == Index("orange"));
        assert(result[4] == Index("black"));
    }

    /* random cats take the shuffled coats in turn, so they all differ,
     *      and start over when the coats run out */
    {
        int list[] = { COAT_RANDOM };

        CoatsAssign(list, 1, count + 1, shuffled, result);
        for (int i = 0; i < count; i++) {
            assert(result[i] == shuffled[i]);
        }
        assert(result[count] == shuffled[0]);
    }

    /* fixed and random entries mix */
    {
        int list[] = { Index("white"), COAT_RANDOM };

        CoatsAssign(list, 2, 4, shuffled, result);
        assert(result[0] == Index("white"));
        assert(result[1] == shuffled[0]);
        assert(result[2] == Index("white"));
        assert(result[3] == shuffled[1]);
    }
}

static int
GroupIndex(const char *name)
{
    for (int g = 0; g < CoatGroupCount(); g++) {
        if (strcmp(CoatGroupName(g), name) == 0) {
            return g;
        }
    }

    fprintf(stderr, "no group named %s\n", name);
    abort();
}

static void
TestGroups(void)
{
    int natural = GroupIndex("natural");
    int fantasy = GroupIndex("fantasy");

    assert(CoatGroupName(-1) == NULL);
    assert(CoatGroupName(CoatGroupCount()) == NULL);

    for (int g = 0; g < CoatGroupCount(); g++) {
        int members = 0;

        /* a group name must not be mistaken for a coat */
        assert(strcmp(CoatGroupName(g), "random") != 0);

        for (int h = g + 1; h < CoatGroupCount(); h++) {
            assert(strcmp(CoatGroupName(g), CoatGroupName(h)) != 0);
        }

        for (int i = 0; i < CoatCount(); i++) {
            assert(strcmp(CoatGet(i)->name, CoatGroupName(g)) != 0);
            if ((CoatGet(i)->groups >> g) & 1u) {
                members++;
            }
        }

        assert(members > 0);
    }

    /* every coat is either natural or fantasy, never both */
    for (int i = 0; i < CoatCount(); i++) {
        unsigned groups = CoatGet(i)->groups;

        assert(((groups >> natural) & 1u) != ((groups >> fantasy) & 1u));
    }
}

static void
TestGroupEntries(void)
{
    int items[COATS_ITEMS_MAX];
    int shuffled[COAT_MAX] = {0};
    int result[COAT_MAX + 1];
    char error[256] = "";
    int blues = GroupIndex("blues");
    int count = CoatCount();
    int members = 0;
    int n;

    n = CoatsParse("Natural, blues, white", items, COATS_ITEMS_MAX,
                   error, sizeof(error));
    assert(n == 3);
    assert(items[0] == COAT_GROUP_ENTRY(GroupIndex("natural")));
    assert(items[1] == COAT_GROUP_ENTRY(blues));
    assert(items[2] == Index("white"));
    assert(COAT_ENTRY_IS_GROUP(items[0]));
    assert(!COAT_ENTRY_IS_GROUP(COAT_RANDOM));
    assert(COAT_ENTRY_GROUP(items[1]) == blues);

    for (int i = 0; i < count; i++) {
        shuffled[i] = count - 1 - i;
        if ((CoatGet(i)->groups >> blues) & 1u) {
            members++;
        }
    }

    /* cats of a group take only its coats, and all differ */
    {
        int list[] = { COAT_GROUP_ENTRY(blues) };

        CoatsAssign(list, 1, members, shuffled, result);
        for (int i = 0; i < members; i++) {
            assert((CoatGet(result[i])->groups >> blues) & 1u);
            for (int j = 0; j < i; j++) {
                assert(result[i] != result[j]);
            }
        }

        /* more cats than coats in the group: start over */
        CoatsAssign(list, 1, members + 1, shuffled, result);
        assert((CoatGet(result[members])->groups >> blues) & 1u);
    }

    /* a fixed coat is not handed out again to a random cat */
    {
        int list[] = { Index("white"), COAT_RANDOM };

        for (int i = 0; i < count; i++) {
            shuffled[i] = i;
        }

        CoatsAssign(list, 2, 2, shuffled, result);
        assert(result[0] == Index("white"));
        assert(result[1] != Index("white"));
    }
}

int
main(void)
{
    TestPalette();
    TestParse();
    TestAssign();
    TestGroups();
    TestGroupEntries();

    printf("coats tests passed\n");

    return 0;
}
