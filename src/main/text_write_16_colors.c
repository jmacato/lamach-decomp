#include "text.h"
#include "asm.h"

static __inline__ void put_16_colors(u16 *cursor, u16 c, u16 color)
{
    CellPair pair;
    u32 cell;

    LOAD_WORD(pair.word, CELL_PAIR(cursor));
    cell = ((c << 7) & 0xFF80) | (c >> 9) | (color >> 8);
    if ((u32)cursor & 2) {
        pair.half.high = cell;
    } else {
        pair.half.low = cell;
    }
    store_word(pair.word, CELL_PAIR(cursor));
}

u16 *text_write_16_colors(u16 c, u16 color, u8 *column, u16 *cursor)
{
    put_16_colors(cursor, c, color);
    if (*column >= text_console.last_column) {
        u32 row;

        *column = 0;
        row = text_console.row;
        text_console.row = row + 1;
        if (row > TEXT_ROWS - 2) {
            text_console.row = 0;
            cursor = text_console.cursor;
        }
    } else {
        (*column)++;
        cursor++;
    }
    return cursor;
}
