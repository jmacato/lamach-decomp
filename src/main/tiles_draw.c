#include "text.h"

TileStep *tiles_step_table_16[] = {
    tiles_step_end,
    tiles_step_locate,
    tiles_step_list_16,
    tiles_step_tile_16,
    tiles_step_fill_16,
    tiles_step_clear_16,
    tiles_step_count_up_16,
    tiles_step_count_down_16,
    tiles_step_bytes_16,
    tiles_step_column_down_16,
    tiles_step_column_up_16,
    tiles_step_skip,
    tiles_step_move,
    tiles_step_block_16,
    tiles_step_block_count_16,
    tiles_step_block_fill_16,
    tiles_step_repeat,
    tiles_step_again,
    tiles_step_copy,
    tiles_step_color,
};

TileStep *tiles_step_table_256[] = {
    tiles_step_end,
    tiles_step_locate,
    tiles_step_list_256,
    tiles_step_tile_256,
    tiles_step_fill_256,
    tiles_step_clear_256,
    tiles_step_count_up_256,
    tiles_step_count_down_256,
    tiles_step_bytes_256,
    tiles_step_column_down_256,
    tiles_step_column_up_256,
    tiles_step_skip,
    tiles_step_move,
    tiles_step_block_256,
    tiles_step_block_count_256,
    tiles_step_block_fill_256,
    tiles_step_repeat,
    tiles_step_again,
    tiles_step_copy,
    tiles_step_color,
};

void tiles_draw(const u8 *script, u16 *at)
{
    TileStep **steps;
    s32 step;
    u16 *cursor[4];

    cursor[0] = at;
    if (text_console.flags & TEXT_16_COLORS) {
        steps = tiles_step_table_16;
    } else {
        steps = tiles_step_table_256;
    }
    while ((step = *script++) != 0) {
        script = steps[step](script, cursor);
    }
}
