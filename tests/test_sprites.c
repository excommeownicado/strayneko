#include <assert.h>
#include <stdio.h>

#include "sprites.h"

#define BITMAP_BYTES ((BITMAP_WIDTH / 8) * BITMAP_HEIGHT)

/* A drawn pixel outside the mask would be invisible on screen. */
static int
BitsInsideMask(const SpriteData *data)
{
    for (int i = 0; i < BITMAP_BYTES; i++) {
        if ((data->bits[i] & ~data->mask_bits[i] & 0xff) != 0) {
            return 0;
        }
    }

    return 1;
}

static int
NotEmpty(const unsigned char *bits)
{
    for (int i = 0; i < BITMAP_BYTES; i++) {
        if (bits[i] != 0) {
            return 1;
        }
    }

    return 0;
}

static void
CheckData(const SpriteData *data, int index)
{
    if (data == NULL || data->bits == NULL || data->mask_bits == NULL) {
        fprintf(stderr, "sprite %d: missing data\n", index);
        assert(0);
    }

    if (!BitsInsideMask(data)) {
        fprintf(stderr, "sprite %d: picture is not inside its mask\n", index);
        assert(0);
    }

    if (!NotEmpty(data->bits) || !NotEmpty(data->mask_bits)) {
        fprintf(stderr, "sprite %d: empty picture or mask\n", index);
        assert(0);
    }
}

static void
TestSpriteData(void)
{
    for (int i = 0; i < SPRITE_COUNT; i++) {
        CheckData(SpriteGetData((SpriteID)i), i);
    }

    CheckData(SpriteBed(), -1);

    assert(SpriteGetData((SpriteID)-1) == NULL);
    assert(SpriteGetData(SPRITE_COUNT) == NULL);
}

static void
TestAnimation(void)
{
    int used[SPRITE_COUNT] = {0};

    for (int state = 0; state < NEKO_STATE_COUNT; state++) {
        for (int tick = 0; tick < 4; tick++) {
            SpriteID id = SpriteForState(state, tick);

            assert((int)id >= 0 && id < SPRITE_COUNT);
            used[id] = 1;

            /* only the lowest bit of the tick matters */
            assert(id == SpriteForState(state, tick & 1));
        }
    }

    /* no sprite may be left unused */
    for (int i = 0; i < SPRITE_COUNT; i++) {
        if (!used[i]) {
            fprintf(stderr, "sprite %d is never shown\n", i);
            assert(0);
        }
    }

    /* an invalid state falls back to the resting pose */
    assert(SpriteForState(-1, 0) == SpriteForState(NEKO_STOP, 0));
    assert(SpriteForState(NEKO_STATE_COUNT, 1) == SpriteForState(NEKO_STOP, 1));
}

int
main(void)
{
    TestSpriteData();
    TestAnimation();

    printf("sprites tests passed\n");

    return 0;
}
