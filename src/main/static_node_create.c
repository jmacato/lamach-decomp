#include "render.h"

/* Address 0 stands for the next free place. Returns the address of the node. */
s32 static_node_create(s32 address, s32 radius, u32 child, u32 next, s32 matrix)
{
    s32 result;

    if (address == 0) {
        address = result = static_next;
        static_next += NODE_WORDS;
    } else {
        result = address;
    }
    static_node_state.serial = static_serial++;
    static_node_state.mode = NODE_WITH_MATRIX;
    static_node_state.matrix = matrix;
    static_node_state.child = child;
    static_node_state.next = next;
    static_node_state.x = static_node_state.y = static_node_state.z = 0.0f;
    if (radius == 0)
        static_node_state.blend_radius = static_node_state.cull_radius = node_radius_default;
    else
        static_node_state.blend_radius = static_node_state.cull_radius = radius;
    static_node_state.scale = 0;
    static_node_state.texture_offset = 0;
    node_write(CULLING_RAM(address), &static_node_state);
    return result;
}
