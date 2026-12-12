#ifndef STRAYNEKO_SPRITES_H
#define STRAYNEKO_SPRITES_H

#include "pet.h"

/* Sprite data, independent of X11. Every sprite is a pair of XBM bitmaps
 (picture and mask) of BITMAP_*WIDTH x BITMAP_HEIGHT pixels. */

typedef enum {
    SPRITE_MATI2,
    SPRITE_JARE2,
    SPRITE_KAKI1,
    SPRITE_KAKI2,
    SPRITE_MATI3,
    SPRITE_SLEEP1,
    SPRITE_SLEEP2,
    SPRITE_AWAKE,

    SPRITE_UP1,
    SPRITE_UP2,
    SPRITE_DOWN1,
    SPRITE_DOWN2,
    SPRITE_LEFT1,
    SPRITE_LEFT2,
    SPRITE_RIGHT1,
    SPRITE_RIGHT2,

    SPRITE_UPLEFT1,
    SPRITE_UPLEFT2,
    SPRITE_UPRIGHT1,
    SPRITE_UPRIGHT2,
    SPRITE_DOWNLEFT1,
    SPRITE_DOWNLEFT2,
    SPRITE_DOWNRIGHT1,
    SPRITE_DOWNRIGHT2,

    SPRITE_UPTOGI1,
    SPRITE_UPTOGI2,
    SPRITE_DOWNTOGI1,
    SPRITE_DOWNTOGI2,
    SPRITE_LEFTTOGI1,
    SPRITE_LEFTTOGI2,
    SPRITE_RIGHTTOGI1,
    SPRITE_RIGHTTOGI2,

    SPRITE_COUNT
} SpriteID;

typedef struct {
    const unsigned char *bits;
    const unsigned char *mask_bits;
} SpriteData;

/* Picture and mask of a sprite, or NULL for an invalid id. */
const SpriteData *SpriteGetData(SpriteID id);

/* The bed's picture and mask. */
const SpriteData *SpriteBed(void);

/* Which sprite shows a cat state at an animation tick (only the lowest
 bit of tick matters). An inva*lid state is treated as NEKO_STOP. */
SpriteID SpriteForState(int state, int tick);

/* The largest supported enlargement factor. */
#define SPRITE_MAX_SCALE 8

/* Returns a copy of a BITMAP_WIDTH x BITMAP_HEIGHT bitmap enlarged `scale`
 t imes in both directions: every pixel becomes a scale x scale block.*
 The result has the same XBM format, (BITMAP_WIDTH * scale) x
 (BITMAP_HEIGHT * scale) pixels, and must be released with free().
 Returns NULL if bits is NULL, scale is out of 1..SPRITE_MAX_SCALE or
 memory runs out. */
unsigned char *SpriteScaleBitmap(const unsigned char *bits, int scale);

#endif /* STRAYNEKO_SPRITES_H */
