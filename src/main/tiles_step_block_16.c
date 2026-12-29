#include "text.h"
#include "asm.h"

const u8 *tiles_step_block_16(const u8 *script, u16 **cursor)
{
    s32 width;
    s32 height;
    s32 i;
    s32 next_row;
    s32 last;
    u16 *at;
    CellPair pair;
    u32 cell;
    u32 color;

    width = *script++ + 1;
    height = *script++ + 1;
    at = *cursor;
    next_row = text_console.last_column;
    last = width - 1;
    next_row = (next_row - last) * sizeof(u16);
    color = tile_script.color >> 8;
    while (height-- > 0) {
        i = width;
        while (i-- > 0) {
            cell = *script++;
            cell <<= 8;
            cell |= *script++;
            cell = (cell & 0x1FF) << 7 | cell >> 9 | color;
            LOAD_WORD(pair.word, CELL_PAIR(at));
            if ((u32)at & 2) {
                cell <<= 16;
                pair.word = (pair.word & 0xFFFF) | (cell & 0xFFFF0000);
            } else {
                pair.half.low = cell;
            }
            store_word(pair.word, CELL_PAIR(at));
            at++;
        }
        at = CELL_AFTER(at, next_row);
    }
    *cursor += width;
    return script;
}
