/* Units of the game: fixed point numbers, the grid of the map, angles and the screen */
#ifndef GEX_UNITS_H
#define GEX_UNITS_H

/* 16.16 fixed point: the upper half is the whole part. FIXED(1.5) = 0x18000. Used for scales (1 = normal size), angles
   and the clocks of animations */
#define FIXED(x) ((int)((x) * 0x10000))
#define FIXED_INT(x) ((x) >> 16)
/* A third, rounded up: three of them are more than 1 */
#define FIXED_THIRD 0x5556
#define FIXED_FRACTION(x) ((x) & 0xffff)
/* 16.16 to 24.8: the product of two such numbers is 16.16 again and fits into 32 bits */
#define FIXED8(x) ((x) >> 8)
/* Product of two 16.16 numbers in 32 bits: the lowest 8 bits of both are lost. The zoom of the last fight overflows */
#define FIXED_MUL(a, b) WRAP_MUL(FIXED8(a), FIXED8(b))
/* 1 / x in 32 bits: the lowest 4 bits of x are lost. For numbers below 16 it is not possible, they get the highest
   value */
#define FIXED_INVERSE(x) (FIXED(4096) / ((x) >> 4))
#define FIXED_INVERSE_MAX FIXED(4096)

/* Two numbers of 16 bits in one: x or width in the lower half, y or height in the upper half */
#define PACK_XY(x, y) ((x) | (y) << 16)
#define PACKED_X(xy) ((xy) & 0xffff)
#define PACKED_Y(xy) ((xy) >> 16)

#define LOW_NIBBLE(value) ((value) & 0xf)
#define HIGH_NIBBLE(value) (((value) >> 4) & 0xf)

/* Positions and sizes are 16.16 pixels, speeds are 16.16 pixels per tick */
#define GEX_POS(pixels) FIXED(pixels)
#define GEX_POS_PIXEL(pos) ((pos) >> 16)
/* Without the fraction, still 16.16 */
#define GEX_POS_WHOLE(pos) ((pos) & 0xffff0000)
/* gob_maxxVel, gob_maxyVel: no limit */
#define SPEED_NO_LIMIT GEX_POS(0x7fff)

/* Way per tick from one place to another in this number of ticks */
#define GEX_POS_STEP(from, to, ticks) (((to) - (from) + (ticks) - 1) / (ticks))

/* The map is made of tiles with 32 x 32 pixels */
#define TILE_PIXELS 32
#define TILE_SIZE GEX_POS(TILE_PIXELS)
/* Number of the tile column or row */
#define GEX_POS_TILE(pos) ((pos) >> 21)
/* Left or upper edge of the tile, and the place inside the tile, with and without fraction */
#define GEX_POS_TILE_START(pos) ((pos) & 0xffe00000)
/* The last pixel column or row of the tile */
#define GEX_POS_TILE_LAST(pos) ((pos) | GEX_POS(TILE_PIXELS - 1))
#define GEX_POS_TILE_MIDDLE(pos) (GEX_POS_TILE_START(pos) + GEX_POS(TILE_PIXELS / 2))
#define GEX_POS_IN_TILE(pos) ((pos) & 0x1fffff)
#define GEX_POS_WHOLE_IN_TILE(pos) ((pos) & 0x1f0000)

/* 8 x 8 tiles are a map screen (256 x 256 pixels): its column or row, and the column or row of the tile in it */
#define GEX_POS_SCREEN_INDEX(pos) ((pos) >> 24)
#define GEX_POS_SCREEN_ROW_INDEX(pos) (((pos) >> 21) & 7)

#define GEX_POS_WHOLE_IN_SCREEN(pos) ((pos) & 0xff0000)
#define SCREEN_TILES 8
#define MAP_SCREEN_SIZE (SCREEN_TILES * TILE_SIZE)

/* Numbers in the level data. Blocks are in groups of 32 */
#define BLOCKS_IN_GROUP 32
#define BLOCK_AT(blocks, blockID) (&(blocks)[(blockID) / BLOCKS_IN_GROUP][(blockID) % BLOCKS_IN_GROUP])
/* Contours (blk_contourID) and tiles: the number has two flags, the shape or picture is mirrored */
#define ID_FLIP_X 0x4000
#define ID_FLIP_Y 0x8000
#define CONTOUR_NUMBER(contourID) ((contourID) & ~(ID_FLIP_X | ID_FLIP_Y))
#define TILE_NUMBER(tileID) ((tileID) & 0xfff)
/* The tile is drawn in front of the objects */
#define TILE_IN_FRONT 0x2000
/* Contour 0 has no surface */
#define HAS_SURFACE(contourID) (((contourID) & 0xfff) != 0)

/* A full turn has 256 steps. The table of sines takes whole steps, objects have angles in 16.16 steps */
#define DEGREES(degrees) ((int)((degrees) * 256 / 360))
#define GEX_ANGLE(degrees) FIXED(DEGREES(degrees))
#define GEX_ANGLE_STEP(angle) ((angle) >> 16)
#define GEX_FULL_CIRCLE FIXED(256)
/* Back into the range of one turn, without the fraction */
#define GEX_ANGLE_WRAP(angle) ((angle) & 0xff0000)
/* Rounded down to a multiple of 45 degrees: an angle in whole steps, and to 90 degrees: a 16.16 angle */
#define GEX_ANGLE_FLOOR_45(steps) ((steps) & 0xe0)
#define GEX_ANGLE_FLOOR_90(angle) ((angle) & 0xc00000)
#define GEX_ANGLE_ROUND_90(angle) GEX_ANGLE_FLOOR_90((angle) + GEX_ANGLE(45))
/* What is left over a multiple of 90 degrees */
#define GEX_ANGLE_IN_QUARTER(angle) ((angle) & 0x3f0000)
/* Number of the eighth of a turn: 0 = 0 degrees, 1 = 45 degrees ... */
#define GEX_ANGLE_EIGHTH(angle) ((angle) >> 21)

/* Number of the quarter of a turn: 0 = 0 degrees, 1 = 90 degrees ... */
#define GEX_ANGLE_QUARTER(angle) ((angle) >> 22)
/* Closer to 90 or 270 degrees than to 0 or 180: width and height are swapped */
#define GEX_ANGLE_IS_SIDEWAYS(angle) ((((angle) + GEX_ANGLE(45)) & GEX_ANGLE(90)) != 0)

/* The game does this many steps a second (uTimer counts them) */
#define TICKS_PER_SECOND 30
/* The TV shows 60 pictures a second */
#define VBLANKS_PER_SECOND 60
#define VBLANKS_PER_TICK (VBLANKS_PER_SECOND / TICKS_PER_SECOND)

/* The visible picture, in pixels */
#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240
#define SCREEN_MIDDLE_X GEX_POS(SCREEN_WIDTH / 2)
#define SCREEN_MIDDLE_Y GEX_POS(SCREEN_HEIGHT / 2)

#endif
