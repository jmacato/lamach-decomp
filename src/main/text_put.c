#include "text.h"

extern u16 *text_control(u8 c, u8 *column, u16 *cursor);

void text_put(u32 c)
{
    if (c < ' ') {
        text_console.cursor = text_control(c, &text_console.column, text_console.cursor);
    } else if (!(text_console.flags & TEXT_16_COLORS)) {
        text_console.cursor
            = text_write_256_colors(c, text_console.color, &text_console.column, text_console.cursor);
    } else {
        text_console.cursor
            = text_write_16_colors(c, text_console.color, &text_console.column, text_console.cursor);
    }
}
