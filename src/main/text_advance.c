#include "text.h"

u16 *text_advance(u8 *column, u16 *cursor)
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
