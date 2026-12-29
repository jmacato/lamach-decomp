#include "text.h"
#include "asm.h"

extern u16 *text_control(u8 c, u8 *column, u16 *cursor);

static __inline__ void put_256_colors(u16 *cursor, u16 c, u16 color)
{
    u32 pair = load_word(CELL_PAIR(cursor));
    u16 cell;

    cell = c << 8;
    cell |= (c | color) >> 8;
    if ((u32)cursor & 2) {
        pair = (pair & 0xFFFF) | cell << 16;
    } else {
        pair = (pair & 0xFFFF0000) | cell;
    }
    store_word(pair, CELL_PAIR(cursor));
}

static __inline__ void put_16_colors(u16 *cursor, u16 c, u16 color)
{
    CellPair pair;
    u32 cell;

    LOAD_WORD(pair.word, CELL_PAIR(cursor));
    cell = (c << 7) | (c >> 9) | (color >> 8);
    if ((u32)cursor & 2) {
        pair.half.high = cell;
    } else {
        pair.half.low = cell;
    }
    store_word(pair.word, CELL_PAIR(cursor));
}

static __inline__ u16 *write_256_colors(u16 c, u16 color, u8 *column, u16 *cursor)
{
    put_256_colors(cursor, c, color);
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

static __inline__ u16 *write_16_colors(u16 c, u16 color, u8 *column, u16 *cursor)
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

void text_print(const u8 *text)
{
    u16 *cursor = text_console.cursor;
    u16 color = text_console.color;
    u8 column = text_console.column;
    u8 c;

    if (!(text_console.flags & TEXT_16_COLORS)) {
        while ((c = *text++) != 0) {
            if (c < ' ') {
                cursor = text_control(c, &column, cursor);
            } else {
                cursor = write_256_colors(c, color, &column, cursor);
            }
        }
    } else {
        while ((c = *text++) != 0) {
            if (c < ' ') {
                cursor = text_control(c, &column, cursor);
            } else {
                cursor = write_16_colors(c, color, &column, cursor);
            }
        }
    }
    text_console.column = column;
    text_console.cursor = cursor;
}
