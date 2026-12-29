#include "text.h"

enum { TAB = 8 };

static __inline__ u16 *back(u16 *cursor, s32 count)
{
    return cursor - count;
}

static __inline__ u16 *to_next_row(u16 *cursor, s32 last_column, s32 column)
{
    return cursor + (last_column - column);
}

static __inline__ u16 *advance(u8 *column, u16 *cursor)
{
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

u16 *text_control(u8 c, u8 *text_column, u16 *cursor)
{
    s8 column;

    column = *text_column;
    switch (c) {
    case '\t':
        cursor += ((column + TAB) & ~(TAB - 1)) - column;
        column = (column + TAB) & ~(TAB - 1);
        if (column > text_console.last_column) {
            column = 0;
            if (text_console.row++ > TEXT_ROWS - 2) {
                text_console.row = 0;
                cursor = text_console.start;
            }
        }
        break;
    case '\v':
        if (text_console.row) {
            text_console.row--;
            cursor = back(cursor, text_console.last_column + 1);
        }
        break;
    case '\n':
        if (text_console.row++ > TEXT_ROWS - 2) {
            text_console.row = 0;
            cursor = text_console.start;
        } else {
            cursor = to_next_row(cursor, text_console.last_column, column - 1);
        }
        column = text_console.left;
        cursor += column;
        break;
    case '\r':
        cursor -= column - text_console.left;
        column = text_console.left;
        break;
    case 'f':
        cursor = advance((u8 *)&column, cursor);
        break;
    case '\b':
        column--;
        if (column & 0x80) {
            column = 0;
        } else {
            cursor--;
        }
        break;
    }
    *text_column = column;
    return cursor;
}
