#include "text.h"

void text_get_position(s32 *column, s32 *row)
{
    *column = text_console.column;
    *row = text_console.row;
}
