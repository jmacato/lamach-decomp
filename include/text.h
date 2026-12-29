#ifndef TEXT_H
#define TEXT_H
/* The text console and the tile scripts write cells into one of the four scroll planes of the tile chip. */

#include "types.h"
#include "special.h"

enum { TEXT_PLANE = 3, TEXT_16_COLORS = 0x10, TEXT_ROWS = 64, TEXT_HIGHLIGHT = 0x4000 };

typedef struct {
    u8 column, row;
    u8 flags;
    u8 left, last_column;
    u8 cell_shift;
    u16 color;
    u16 *start, *cursor;
    u16 tall_font, double_font;
    void (*output)();
} TextConsole;

extern TextConsole text_console;

enum { REPEAT_DEPTH = 20 };

typedef struct {
    u16 color;
    u16 depth;
    s16 count[REPEAT_DEPTH];
    const u8 *start[REPEAT_DEPTH];
} TileScript;

typedef const u8 *TileStep();

/* The tile chip reads the two bytes of a cell in the other order. */
#define CELL_SWAP(cell) (((cell) >> 8 & 0xFF) | ((cell) & 0xFF) << 8)
#define CELL_16_COLORS(tile) (((tile) & 0x1FF) << 7 | ((tile) >> 9 & 0x7F))

#define CELL_PAIR(cell) ((u32 *)((u32)(cell) & ~3))
#define CELL_AFTER(cell, bytes) ((u16 *)((u8 *)(cell) + (bytes)))

typedef union {
    u32 word;
    struct { u32 high : 16, low : 16; } half;
} CellPair;

/* A 16-bit access reaches the other cell of the pair. So read the pair, change one cell, write the pair. */
static __inline__ void put_cell(u16 *cursor, u32 cell)
{
    u32 pair = load_word(CELL_PAIR(cursor));

    if ((u32)cursor & 2) {
        pair = (pair & 0xFFFF) | cell << 16;
    } else {
        pair = (pair & 0xFFFF0000) | cell;
    }
    store_word(pair, CELL_PAIR(cursor));
}

static __inline__ void fill_column(u16 **cursor, u32 cell, s32 step, s32 count)
{
    u16 *at = *cursor;

    while (count-- > 0) {
        put_cell(at, cell);
        at = CELL_AFTER(at, step);
    }
    *cursor = at;
}

extern TileScript tile_script;
extern const u8 font_8x8[];

extern const u8 *tiles_step_again(const u8 *script);

extern void font_expand(const u8 *source, u32 *target, s32 count, s32 color, s32 skip);

extern void font_expand_tall(const u8 *source, u32 *target, s32 count, u32 color, s32 skip);

extern void font_expand_double(const u8 *source, u32 *target, s32 count, s32 color, s32 skip);

extern void font_expand_4_colors();

extern void text_init(void);

extern void text_select_plane(s32 plane);

extern u16 *text_advance(u8 *column, u16 *cursor);

extern u16 *text_write_16_colors(u16 c, u16 color, u8 *column, u16 *cursor);

extern u16 *text_write_256_colors(u16 c, u16 color, u8 *column, u16 *cursor);

extern void text_print(const u8 *text);

extern void text_locate(u32 column, u32 row);

extern void text_set_highlight(s32);

extern void text_highlight_off(void);
extern void text_highlight_on(void);

extern void text_clear(void);

extern void text_put(u32 c);

extern void text_erase(const u8 *text);

extern const u8 *tiles_step_block_16(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_block_count_16(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_block_count_256(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_block_fill_16(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_end(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_locate(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_list_16(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_list_256(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_tile_16(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_tile_256(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_fill_16(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_fill_256(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_clear_16(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_clear_256(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_count_up_16(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_count_up_256(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_count_down_16(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_count_down_256(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_bytes_16(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_bytes_256(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_column_down_16(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_column_down_256(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_column_up_16(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_column_up_256(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_skip(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_move(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_block_256(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_block_fill_256(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_repeat(const u8 *script);

extern const u8 *tiles_step_copy(const u8 *script, u16 **cursor);

extern const u8 *tiles_step_color(const u8 *script);

extern void text_set_output();

extern void text_printf(const u8 *format, ...);

extern void text_set_tall_font();
extern void text_set_double_font();

extern void text_transparent_set();
#endif
