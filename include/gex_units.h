/* Units of the game: fixed point numbers, the grid of the map, angles, the screen and colours */
#ifndef GEX_UNITS_H
#define GEX_UNITS_H

/* 16.16 fixed point: the upper half is the whole part. FIXED(1.5) = 0x18000. Used for scales (1 = normal size), angles
   and the clocks of animations */
#define FIXED(x) ((int)((x) * 0x10000))
#define FIXED_INT(x) ((x) >> 16)
#define FIXED_FRACTION(x) ((x) & 0xffff)

/* Positions and sizes are 16.16 pixels, speeds are 16.16 pixels per tick */
#define GEX_POS(pixels) FIXED(pixels)
#define GEX_POS_PIXEL(pos) ((pos) >> 16)
/* Without the fraction, still 16.16 */
#define GEX_POS_WHOLE(pos) ((pos) & 0xffff0000)
/* gob_maxxVel, gob_maxyVel: no limit */
#define SPEED_NO_LIMIT GEX_POS(0x7fff)

/* The map is made of tiles with 32 x 32 pixels */
#define TILE_PIXELS 32
#define TILE_SIZE GEX_POS(TILE_PIXELS)
/* Number of the tile column or row */
#define GEX_POS_TILE(pos) ((pos) >> 21)
/* Left or upper edge of the tile, and the place inside the tile, with and without fraction */
#define GEX_POS_TILE_START(pos) ((pos) & 0xffe00000)
#define GEX_POS_IN_TILE(pos) ((pos) & 0x1fffff)
#define GEX_POS_WHOLE_IN_TILE(pos) ((pos) & 0x1f0000)

/* 8 x 8 tiles are a map screen (256 x 256 pixels): its column or row, and the column or row of the tile in it */
#define GEX_POS_SCREEN_INDEX(pos) ((pos) >> 24)
#define GEX_POS_SCREEN_ROW_INDEX(pos) (((pos) >> 21) & 7)

/* A full turn has 256 steps. The table of sines takes whole steps, objects have angles in 16.16 steps */
#define DEGREES(degrees) ((int)((degrees) * 256 / 360))
#define GEX_ANGLE(degrees) FIXED(DEGREES(degrees))
#define GEX_ANGLE_STEP(angle) ((angle) >> 16)
/* Back into the range of one turn, without the fraction */
#define GEX_ANGLE_WRAP(angle) ((angle) & 0xff0000)
/* Number of the eighth of a turn: 0 = 0 degrees, 1 = 45 degrees ... */
#define GEX_ANGLE_EIGHTH(angle) ((angle) >> 21)

/* The visible picture, in pixels */
#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240

#endif
