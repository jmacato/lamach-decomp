#include "text.h"
#include "special.h"

u16 *text_write_256_colors(u16 c, u16 color, u8 *column, u16 *cursor)
{
    u32 pair;
    u32 cell;

    pair = load_word(CELL_PAIR(cursor));
    cell = (u8)c << 8;
    cell |= (u32)(c | color) >> 8;
    if ((u32)cursor & 2) {
        pair = (pair & 0xFFFF) | (cell << 16);
    } else {
        pair = (pair & 0xFFFF0000) | cell;
    }
    store_word(pair, CELL_PAIR(cursor));
    if (*column >= text_console.last_column) {
        *column = 0;
        if (text_console.row++ > TEXT_ROWS - 2) {
            text_console.row = 0;
            cursor = text_console.cursor;
        }
    } else {
        (*column)++;
        cursor++;
    }
    return cursor;
}
