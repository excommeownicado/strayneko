#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sprites.h"

#define BITMAP_BYTES ((BITMAP_WIDTH / 8) * BITMAP_HEIGHT)

/* Prints a message and stops the test. abort() is used instead of
 *  assert(0) so that static analysers know execution cannot continue. */
static void
Fail(const char *message, int index)
{
    fprintf(stderr, "sprite %d: %s\n", index, message);
    abort();
}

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
        Fail("missing data", index);
    }

    if (!BitsInsideMask(data)) {
        Fail("picture is not inside its mask", index);
    }

    if (!NotEmpty(data->bits) || !NotEmpty(data->mask_bits)) {
        Fail("empty picture or mask", index);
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
            Fail("is never shown", i);
        }
    }

    /* an invalid state falls back to the resting pose */
    assert(SpriteForState(-1, 0) == SpriteForState(NEKO_STOP, 0));
    assert(SpriteForState(NEKO_STATE_COUNT, 1) == SpriteForState(NEKO_STOP, 1));
}

static int
GetPixel(const unsigned char *bits, int row_bytes, int x, int y)
{
    return (bits[y * row_bytes + x / 8] >> (x % 8)) & 1;
}

static void
TestScaling(void)
{
    const int src_row_bytes = BITMAP_WIDTH / 8;

    /* invalid arguments */
    assert(SpriteScaleBitmap(NULL, 2) == NULL);
    assert(SpriteScaleBitmap(SpriteBed()->bits, 0) == NULL);
    assert(SpriteScaleBitmap(SpriteBed()->bits, -1) == NULL);
    assert(SpriteScaleBitmap(SpriteBed()->bits, SPRITE_MAX_SCALE + 1) == NULL);

    for (int i = 0; i < SPRITE_COUNT; i++) {
        const unsigned char *src = SpriteGetData((SpriteID)i)->bits;

        for (int scale = 1; scale <= SPRITE_MAX_SCALE; scale++) {
            const int dst_width = BITMAP_WIDTH * scale;
            const int dst_height = BITMAP_HEIGHT * scale;
            const int dst_row_bytes = dst_width / 8;
            unsigned char *scaled = SpriteScaleBitmap(src, scale);

            if (scaled == NULL) {
                Fail("scaling failed", i);
            }

            /* scale 1 is an exact copy */
            if (scale == 1 &&
                memcmp(scaled, src, (size_t)src_row_bytes * BITMAP_HEIGHT) != 0) {
                Fail("scale 1 changed the bitmap", i);
                }

                /* every pixel of the result comes from the matching source pixel */
                for (int y = 0; y < dst_height; y++) {
                    for (int x = 0; x < dst_width; x++) {
                        if (GetPixel(scaled, dst_row_bytes, x, y) !=
                            GetPixel(src, src_row_bytes, x / scale, y / scale)) {
                            Fail("wrong pixel in scaled bitmap", i);
                            }
                    }
                }

                free(scaled);
        }
    }
}

int
main(void)
{
    TestSpriteData();
    TestAnimation();
    TestScaling();

    printf("sprites tests passed\n");

    return 0;
}
