#include "render.h"

extern s32 static_unused;

void static_nodes_reset(void)
{
    static_next = static_start;
    static_serial = STATIC_SERIAL;
    static_unused = 0;
    static_node_state.scale = 0;
    static_node_state.texture_offset = 0;
    static_node_state.blend_radius = static_node_state.cull_radius = node_radius_default = RADIUS_ALWAYS;
    static_node_state.mode = NODE_WITH_MATRIX;
    static_node_state.next = NEXT_NONE;
    static_node_state.color_low = COLOR_TABLE_WORD;
    static_node_state.color_middle = 0;
    static_node_state.color_high = 0;
    static_node_state.lod = 0;
}
