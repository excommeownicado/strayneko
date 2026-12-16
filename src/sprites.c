#include "sprites.h"
#include <stdlib.h>

#include "bitmaps/neko/neko.include"
#include "bitmaps/bed/bed.include"
#include "bitmasks/neko/neko.mask.include"
#include "bitmasks/bed/bed.mask.include"

#define BITMAP_BYTES ((BITMAP_WIDTH / 8) * BITMAP_HEIGHT)

/* One line per sprite: its id and the base name of its .xbm files.
 *  The table and the size checks below are both generated from this list,
 *  so a sprite can never be in one and forgotten in the other. */
/* clang-format off */
#define SPRITE_LIST(X) \
X(SPRITE_MATI2,      mati2)   \
X(SPRITE_JARE2,      jare2)   \
X(SPRITE_KAKI1,      kaki1)   \
X(SPRITE_KAKI2,      kaki2)   \
X(SPRITE_MATI3,      mati3)   \
X(SPRITE_SLEEP1,     sleep1)  \
X(SPRITE_SLEEP2,     sleep2)  \
X(SPRITE_AWAKE,      awake)   \
X(SPRITE_UP1,        up1)     \
X(SPRITE_UP2,        up2)     \
X(SPRITE_DOWN1,      down1)   \
X(SPRITE_DOWN2,      down2)   \
X(SPRITE_LEFT1,      left1)   \
X(SPRITE_LEFT2,      left2)   \
X(SPRITE_RIGHT1,     right1)  \
X(SPRITE_RIGHT2,     right2)  \
X(SPRITE_UPLEFT1,    upleft1) \
X(SPRITE_UPLEFT2,    upleft2) \
X(SPRITE_UPRIGHT1,   upright1) \
X(SPRITE_UPRIGHT2,   upright2) \
X(SPRITE_DOWNLEFT1,  dwleft1) \
X(SPRITE_DOWNLEFT2,  dwleft2) \
X(SPRITE_DOWNRIGHT1, dwright1) \
X(SPRITE_DOWNRIGHT2, dwright2) \
X(SPRITE_UPTOGI1,    utogi1)  \
X(SPRITE_UPTOGI2,    utogi2)  \
X(SPRITE_DOWNTOGI1,  dtogi1)  \
X(SPRITE_DOWNTOGI2,  dtogi2)  \
X(SPRITE_LEFTTOGI1,  ltogi1)  \
X(SPRITE_LEFTTOGI2,  ltogi2)  \
X(SPRITE_RIGHTTOGI1, rtogi1)  \
X(SPRITE_RIGHTTOGI2, rtogi2)
/* clang-format on */

/* The compiler refuses to build if any bitmap has the wrong size. */
#define CHECK_SIZE(id, name)                                     \
    _Static_assert(sizeof(name##_bits) == BITMAP_BYTES &&        \
                       sizeof(name##_mask_bits) == BITMAP_BYTES, \
                   #name ": wrong bitmap size");

#define TABLE_ENTRY(id, name) [id] = { name##_bits, name##_mask_bits },

SPRITE_LIST(CHECK_SIZE)

_Static_assert(sizeof(bed_bits) == BITMAP_BYTES &&
                   sizeof(bed_mask_bits) == BITMAP_BYTES,
               "bed: wrong bitmap size");

static const SpriteData SpriteDataTable[SPRITE_COUNT] = {
    SPRITE_LIST(TABLE_ENTRY)
};

static const SpriteData BedData = { bed_bits, bed_mask_bits };

/* Two frames per cat state, indexed by the state number. */
/* clang-format off */
static const SpriteID AnimationPattern[][2] = {
    { SPRITE_MATI2,       SPRITE_MATI2 },
    { SPRITE_JARE2,       SPRITE_MATI2 },
    { SPRITE_KAKI1,       SPRITE_KAKI2 },
    { SPRITE_MATI3,       SPRITE_MATI3 },
    { SPRITE_SLEEP1,      SPRITE_SLEEP2 },
    { SPRITE_AWAKE,       SPRITE_AWAKE },
    { SPRITE_UP1,         SPRITE_UP2 },
    { SPRITE_DOWN1,       SPRITE_DOWN2 },
    { SPRITE_LEFT1,       SPRITE_LEFT2 },
    { SPRITE_RIGHT1,      SPRITE_RIGHT2 },
    { SPRITE_UPLEFT1,     SPRITE_UPLEFT2 },
    { SPRITE_UPRIGHT1,    SPRITE_UPRIGHT2 },
    { SPRITE_DOWNLEFT1,   SPRITE_DOWNLEFT2 },
    { SPRITE_DOWNRIGHT1,  SPRITE_DOWNRIGHT2 },
    { SPRITE_UPTOGI1,     SPRITE_UPTOGI2 },
    { SPRITE_DOWNTOGI1,   SPRITE_DOWNTOGI2 },
    { SPRITE_LEFTTOGI1,   SPRITE_LEFTTOGI2 },
    { SPRITE_RIGHTTOGI1,  SPRITE_RIGHTTOGI2 }
};
/* clang-format on */

_Static_assert(
    sizeof(AnimationPattern) / sizeof(AnimationPattern[0]) == NEKO_STATE_COUNT,
    "AnimationPattern must have exactly one row per neko state");

const SpriteData *
SpriteGetData(SpriteID id)
{
    if ((int)id < 0 || id >= SPRITE_COUNT) {
        return NULL;
    }

    return &SpriteDataTable[id];
}

const SpriteData *
SpriteBed(void)
{
    return &BedData;
}

SpriteID
SpriteForState(int state, int tick)
{
    if (state < 0 || state >= NEKO_STATE_COUNT) {
        state = NEKO_STOP;
    }

    return AnimationPattern[state][tick & 1];
}

unsigned char *
SpriteScaleBitmap(const unsigned char *bits, int scale)
{
    const int src_row_bytes = BITMAP_WIDTH / 8;
    const int dst_width = BITMAP_WIDTH * scale;
    const int dst_height = BITMAP_HEIGHT * scale;
    const int dst_row_bytes = dst_width / 8;
    unsigned char *scaled;

    if (bits == NULL || scale < 1 || scale > SPRITE_MAX_SCALE) {
        return NULL;
    }

    scaled = calloc((size_t)dst_row_bytes * (size_t)dst_height, 1);
    if (scaled == NULL) {
        return NULL;
    }

    /* XBM: rows are padded to whole bytes, the leftmost pixel of a byte
     *      is its lowest bit. */
    for (int y = 0; y < dst_height; y++) {
        const unsigned char *src_row = bits + (y / scale) * src_row_bytes;
        unsigned char *dst_row = scaled + y * dst_row_bytes;

        for (int x = 0; x < dst_width; x++) {
            int sx = x / scale;

            if ((src_row[sx / 8] >> (sx % 8)) & 1) {
                dst_row[x / 8] |= (unsigned char)(1u << (x % 8));
            }
        }
    }

    return scaled;
}
