#include "render.h"

void node_color_table_set(u32 color)
{
    color += COLOR_TABLE_WORD;
    node_state.color_low = color & 0x1FFF;
    node_state.color_middle = color >> 13 & 0xF;
    node_state.color_high = color >> 17 & 0x7F;
}
