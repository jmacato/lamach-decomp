#include "text.h"
#include "special.h"

extern u16 *text_control(u8 c, u8 *column, u16 *cursor);

/* Clears the cells that the text would fill. */
void text_erase(const u8 *text)
{
    u16 *cursor = text_console.cursor;
    u8 column = text_console.column;
    u8 c;

    while ((c = *text++) != 0) {
        if (c < ' ') {
            cursor = text_control(c, &column, cursor);
        } else {
            u32 pair = load_word(CELL_PAIR(cursor));

            if ((u32)cursor & 2) {
                pair &= 0xFFFF;
            } else {
                pair &= 0xFFFF0000;
            }
            store_word(pair, CELL_PAIR(cursor));
            cursor = text_advance(&column, cursor);
        }
    }
    text_console.column = column;
    text_console.cursor = cursor;
}
