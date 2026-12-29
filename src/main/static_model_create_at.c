#include "render.h"

/* Address 0 stands for the next free place. Returns the address of the node. */
s32 static_model_create_at(s32 address, u32 model, s32 radius, f32 x, f32 y, f32 z)
{
    s32 result;

    if (address == 0) {
        address = result = static_next;
        static_next += NODE_WORDS;
    } else {
        result = address;
    }
    static_node_state.serial = static_serial++;
    static_node_state.mode = NODE_WITH_POSITION;
    static_node_state.matrix = 0;
    static_node_state.x = x;
    static_node_state.y = y;
    static_node_state.z = z;
    static_node_state.child = model | CHILD_MODEL;
    static_node_state.next = NEXT_NONE;
    if (radius == 0)
        static_node_state.blend_radius = static_node_state.cull_radius = node_radius_default;
    else
        static_node_state.blend_radius = static_node_state.cull_radius = radius;
    static_node_state.scale = 0;
    static_node_state.texture_offset = 0;
    node_write(CULLING_RAM(address), &static_node_state);
    return result;
}
