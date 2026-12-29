#include "render.h"

#define SCALE_ON         1
#define SCALE_NO_CULLING 2

void node_scale_set(f32 scale)
{
    node_state.scale = *(u32 *)&scale >> 1 << 2 | SCALE_NO_CULLING | SCALE_ON;
}
