#include "render.h"
#include "special.h"

/* Draws all nodes of a list. */
s32 node_draw_list(u32 list, const Matrix *matrix)
{
    s32 number;

    if (layer_current->list_used < layer_current->list_end - 1) {
        u32 first = NODE_WORD;

        node_state.serial = node_serial++;
        node_state.mode = NODE_WITH_MATRIX;
        number = matrix_add(matrix);
        node_state.matrix = number;
        node_state.x = node_state.y = node_state.z = 0.0f;
        node_state.child = list | CHILD_LIST;
        node_state.next = NEXT_NONE;
        node_state.blend_radius = node_state.cull_radius = RADIUS_ALWAYS;
        node_write(&node_memory[node_words], &node_state);
        store_le(node_words + first, &node_list_memory[layer_current->list_used++]);
        node_words += NODE_WORDS;
        node_state.scale = 0;
        node_state.texture_offset = 0;
    } else {
        number = -1;
    }
    return number;
}
