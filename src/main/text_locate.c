#include "text.h"

void text_locate(u32 column, u32 row)
{
    if (column > text_console.last_column) {
        column = text_console.last_column;
    }
    text_console.column = text_console.left = column;
    text_console.row = row &= TEXT_ROWS - 1;
    text_console.cursor = CELL_AFTER(text_console.start, row << text_console.cell_shift) + column;
}
