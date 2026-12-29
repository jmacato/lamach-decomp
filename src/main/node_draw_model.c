#include "render.h"
#include "special.h"

s32 node_draw_model(u32 model, s32 radius, const Matrix *matrix)
{
    s32 number;

    if (layer_current->list_used < layer_current->list_end - 1) {
        node_state.serial = node_serial++;
        node_state.mode = NODE_WITH_MATRIX;
        number = matrix_add(matrix);
        node_state.matrix = number;
        node_state.child = model | CHILD_MODEL;
        node_state.next = NEXT_NONE;
        node_state.x = node_state.y = node_state.z = 0.0f;
        if (radius == 0)
            node_state.blend_radius = node_state.cull_radius = node_radius_default;
        else
            node_state.blend_radius = node_state.cull_radius = radius;
        node_write(&node_memory[node_words], &node_state);
        store_le(node_words + NODE_WORD, &node_list_memory[layer_current->list_used++]);
        node_words += NODE_WORDS;
        node_state.scale = 0;
        node_state.texture_offset = 0;
    } else {
        number = -1;
    }
    return number;
}
