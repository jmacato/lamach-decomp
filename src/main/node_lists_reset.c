#include "render.h"
#include "layer.h"

/* Starts new lists for a frame. The next nodes use the first color table, no scale and layer 0. */
s32 node_lists_reset(void)
{
    s32 i;

    node_state.scale = 0;
    node_state.texture_offset = 0;
    node_state.blend_radius = node_state.cull_radius = node_radius_default = RADIUS_ALWAYS;
    matrix_frame_count = 0;
    node_serial = 1;
    node_words = 0;
    node_state.mode = NODE_WITH_MATRIX;
    node_state.next = NEXT_NONE;
    node_state.color_low = COLOR_TABLE_WORD;
    node_state.color_middle = 0;
    node_state.color_high = 0;
    node_state.lod = 0;
    for (i = 0; i < layer_total; i++)
        layers[i].list_used = layers[i].list_start;
    layer_select(0);
    return 1;
}
