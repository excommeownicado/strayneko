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

/* The set holding just this coat. */
static CoatSet
Bit(const char *name)
{
    return (CoatSet)1 << Index(name);
}

/* The set of the coats of a group. */
static CoatSet
GroupSet(int group)
{
    CoatSet set = 0;

    for (int i = 0; i < CoatCount(); i++) {
        if ((CoatGet(i)->groups >> group) & 1u) {
            set |= (CoatSet)1 << i;
        }
    }

    return set;
}

static CoatSet
AllCoats(void)
{
    CoatSet set = 0;

    for (int i = 0; i < CoatCount(); i++) {
        set |= (CoatSet)1 << i;
    }

    return set;
}

static int
Size(CoatSet set)
{
    int size = 0;

    for (int i = 0; i < COAT_MAX; i++) {
        if ((set >> i) & 1u) {
            size++;
        }
    }

    return size;
}

static int
Contains(CoatSet set, int coat)
{
    return (int)((set >> coat) & 1u);
}

/* Cats that share a pool take only its coats and all differ, however many
 *  groups the pool joins; one more cat than coats starts over. */
static void
CheckPool(CoatSet pool, const int *shuffled)
{
    int result[COAT_MAX + 1];
    CoatSet list[1];
    int members = Size(pool);

    list[0] = pool;

    CoatsAssign(list, 1, members, shuffled, result);
    for (int i = 0; i < members; i++) {
        assert(Contains(pool, result[i]));
        for (int j = 0; j < i; j++) {
            assert(result[i] != result[j]);
        }
    }

    CoatsAssign(list, 1, members + 1, shuffled, result);
    assert(Contains(pool, result[members]));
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
TestGroups(void)
{
    int natural = GroupIndex("natural");
    int fantasy = GroupIndex("fantasy");

    assert(CoatGroupName(-1) == NULL);
    assert(CoatGroupName(CoatGroupCount()) == NULL);

    for (int g = 0; g < CoatGroupCount(); g++) {
        /* a group name must not be mistaken for a coat */
        assert(strcmp(CoatGroupName(g), "random") != 0);

        for (int h = g + 1; h < CoatGroupCount(); h++) {
            assert(strcmp(CoatGroupName(g), CoatGroupName(h)) != 0);
        }

        for (int i = 0; i < CoatCount(); i++) {
            assert(strcmp(CoatGet(i)->name, CoatGroupName(g)) != 0);
        }

        assert(Size(GroupSet(g)) > 0);
    }

    /* every coat is either natural or fantasy, never both */
    for (int i = 0; i < CoatCount(); i++) {
        unsigned groups = CoatGet(i)->groups;

        assert(((groups >> natural) & 1u) != ((groups >> fantasy) & 1u));
    }
}

static void
TestParse(void)
{
    CoatSet items[COATS_ITEMS_MAX];
    char error[256] = "";
    char text[256];
    int count;

    count = CoatsParse("black", items, COATS_ITEMS_MAX, error, sizeof(error));
    assert(count == 1);
    assert(items[0] == Bit("black"));

    /* spaces and capital letters do not matter */
    count = CoatsParse(" Black , ORANGE ", items, COATS_ITEMS_MAX,
                       error, sizeof(error));
    assert(count == 2);
    assert(items[0] == Bit("black"));
    assert(items[1] == Bit("orange"));

    count = CoatsParse("white, random, gray", items, COATS_ITEMS_MAX,
                       error, sizeof(error));
    assert(count == 3);
    assert(items[0] == Bit("white"));
    assert(items[1] == AllCoats());
    assert(items[2] == Bit("gray"));

    /* an empty list is the default: every coat */
    count = CoatsParse("", items, COATS_ITEMS_MAX, error, sizeof(error));
    assert(count == 1);
    assert(items[0] == AllCoats());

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
TestGroupEntries(void)
{
    CoatSet items[COATS_ITEMS_MAX];
    char error[256] = "";
    int shuffled[COAT_MAX] = { 0 };
    int count = CoatCount();
    int n;

    n = CoatsParse("Natural, blues, white", items, COATS_ITEMS_MAX,
                   error, sizeof(error));
    assert(n == 3);
    assert(items[0] == GroupSet(GroupIndex("natural")));
    assert(items[1] == GroupSet(GroupIndex("blues")));
    assert(items[2] == Bit("white"));

    for (int i = 0; i < count; i++) {
        shuffled[i] = count - 1 - i;
    }

    CheckPool(items[0], shuffled);
    CheckPool(items[1], shuffled);
}

static void
TestPools(void)
{
    CoatSet items[COATS_ITEMS_MAX];
    char error[256] = "";
    int shuffled[COAT_MAX] = { 0 };
    int count = CoatCount();
    int n;

    for (int i = 0; i < count; i++) {
        shuffled[i] = count - 1 - i;
    }

    /* every two groups, even overlapping ones, make a pool in which each
     *      coat is present once, so the cats of the pool never repeat */
    for (int g = 0; g < CoatGroupCount(); g++) {
        for (int h = 0; h < CoatGroupCount(); h++) {
            char text[64];

            snprintf(text, sizeof(text), "%s+%s",
                     CoatGroupName(g), CoatGroupName(h));
            n = CoatsParse(text, items, COATS_ITEMS_MAX,
                           error, sizeof(error));
            assert(n == 1);
            assert(items[0] == (GroupSet(g) | GroupSet(h)));

            CheckPool(items[0], shuffled);
        }
    }

    /* spaces, capital letters, coats and groups mixed, other entries kept */
    n = CoatsParse(" Black + blues , white", items, COATS_ITEMS_MAX,
                   error, sizeof(error));
    assert(n == 2);
    assert(items[0] == (Bit("black") | GroupSet(GroupIndex("blues"))));
    assert(items[1] == Bit("white"));

    /* "random" in a pool is every coat */
    n = CoatsParse("random+black", items, COATS_ITEMS_MAX,
                   error, sizeof(error));
    assert(n == 1);
    assert(items[0] == AllCoats());

    /* a pool of one coat is just that coat */
    n = CoatsParse("white+white", items, COATS_ITEMS_MAX,
                   error, sizeof(error));
    assert(n == 1);
    assert(items[0] == Bit("white"));

    /* mistakes */
    n = CoatsParse("natural+", items, COATS_ITEMS_MAX, error, sizeof(error));
    assert(n == -1);
    n = CoatsParse("+natural", items, COATS_ITEMS_MAX, error, sizeof(error));
    assert(n == -1);
    n = CoatsParse("black++gray", items, COATS_ITEMS_MAX,
                   error, sizeof(error));
    assert(n == -1);
    n = CoatsParse("black+blak", items, COATS_ITEMS_MAX,
                   error, sizeof(error));
    assert(n == -1);
    assert(strstr(error, "blak") != NULL);
}

static void
TestAssign(void)
{
    int shuffled[COAT_MAX] = { 0 };
    int result[COAT_MAX + 1];
    int count = CoatCount();

    /* any permutation will do: here, the coats in reverse order */
    for (int i = 0; i < count; i++) {
        shuffled[i] = count - 1 - i;
    }

    /* a list repeats when there are more cats than entries */
    {
        CoatSet list[] = { Bit("black"), Bit("orange") };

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
        CoatSet list[] = { AllCoats() };

        CoatsAssign(list, 1, count + 1, shuffled, result);
        for (int i = 0; i < count; i++) {
            assert(result[i] == shuffled[i]);
        }
        assert(result[count] == shuffled[0]);
    }

    /* fixed and random entries mix */
    {
        CoatSet list[] = { Bit("white"), AllCoats() };

        CoatsAssign(list, 2, 4, shuffled, result);
        assert(result[0] == Index("white"));
        assert(result[1] == shuffled[0]);
        assert(result[2] == Index("white"));
        assert(result[3] == shuffled[1]);
    }

    /* a fixed coat is not handed out again to a random cat */
    {
        CoatSet list[] = { Bit("white"), AllCoats() };

        for (int i = 0; i < count; i++) {
            shuffled[i] = i;
        }

        CoatsAssign(list, 2, 2, shuffled, result);
        assert(result[0] == Index("white"));
        assert(result[1] != Index("white"));
    }

    /* a fixed coat later in the list is not taken by an earlier random cat */
    {
        CoatSet list[] = { AllCoats(), Bit("white") };

        for (int i = 0; i < count; i++) {
            shuffled[i] = i;
        }

        CoatsAssign(list, 2, 2, shuffled, result);
        assert(result[0] != Index("white"));
        assert(result[1] == Index("white"));
    }
}

static void
TestOverlappingEntries(void)
{
    CoatSet items[COATS_ITEMS_MAX];
    CoatSet list[2];
    char error[256] = "";
    int shuffled[COAT_MAX] = { 0 };
    int result[2];
    int count = CoatCount();
    int n;

    for (int i = 0; i < count; i++) {
        shuffled[i] = count - 1 - i;
    }

    /* two cats with the same pool still get different coats */
    n = CoatsParse("blues+greens", items, COATS_ITEMS_MAX,
                   error, sizeof(error));
    assert(n == 1);
    assert(Size(items[0]) >= 2);

    list[0] = items[0];
    list[1] = items[0];
    CoatsAssign(list, 2, 2, shuffled, result);
    assert(result[0] != result[1]);
    assert(Contains(items[0], result[0]));
    assert(Contains(items[0], result[1]));
}

int
main(void)
{
    TestPalette();
    TestGroups();
    TestParse();
    TestGroupEntries();
    TestPools();
    TestAssign();
    TestOverlappingEntries();

    printf("coats tests passed\n");

    return 0;
}
