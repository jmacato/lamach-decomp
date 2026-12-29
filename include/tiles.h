#ifndef TILES_H
#define TILES_H

#include "system.h"

/* The address of a cell of the tile map. */
#define CELL(x, y) ((u16 *)((u32)PLANE_CELLS + ((y) * 64 + (x)) * 2))
#define LINE_SCROLL(plane, line) ((u32)PLANE_LINE_SCROLLS + (plane) * 0x400 + (line) * 2)

/* The planes of the two layers. The columns 64 to 127 of a picture position are in the back layer. */
enum { LAYER_FRONT = 0, LAYER_BACK = 2 };
#define BACK_COLUMN 64
/* The first row of the back layer in the tile map. */
#define LAYER_2 128
/* The columns of a layer that are on the screen. */
#define SCREEN_COLUMNS 62

/* Bit of a set of planes: planes 2 and 3. */
enum { SECOND_PAIR = 2 };

/* A 16-bit access reaches the other cell of the pair, so the code stores words of two cells. */
#define PLANE_PAIRS(plane) ((u32 *)PLANE_CELLS + (plane) * 2048)

/* The steps of a script that writes tiles into the map. */
#define TILE_BYTES(number) (u8)((number) >> 8), (u8)(number)
#define END 0
#define TILE(tile) 3, TILE_BYTES(tile)
#define FILL(count, tile) 4, (count) - 1, TILE_BYTES(tile)
#define CLEAR(count, tile) 5, TILE_BYTES(count), TILE_BYTES(tile)
#define COUNT_UP(count, tile) 6, (count) - 1, TILE_BYTES(tile)
#define SKIP(count) 11, (count)
#define MOVE(count) 12, TILE_BYTES(count)
#define REPEAT(count) 16, (count) - 1
#define AGAIN 17
#define COLOR(color) 19, (color)

extern void tiles_draw(const u8 *script, u16 *at);

extern void tile_registers_write(void);

extern void tiles_init(void);

extern void plane_clear(s32 plane);

extern void plane_line_scroll_on(s32 planes);

extern void line_scroll_write(s32 *scrolls, u32 address, s32 count);

extern void plane_scroll_fixed(s32 plane, s32 x, s32 y);

extern void plane_scroll(s32 plane, s32 x, s32 y);

extern void plane_pair_set_color(s32 planes, s32 red, s32 green, s32 blue);

extern void plane_pair0_reset_color(void);

extern void plane_pair1_reset_color(void);

extern void plane_set_mode(s32 plane, s32 colors_16, s32 front, s32 option);

extern PlaneStatus plane_get_status(s32 plane);

extern s32 plane_window_open(s32 planes, s32 left, s32 top, s32 right, s32 bottom);

extern void plane_window_close(s32 planes, s32 left, s32 top, s32 right, s32 bottom);

extern void tile_write();
#endif
