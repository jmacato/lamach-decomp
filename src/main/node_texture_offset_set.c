#include "render.h"

/* Moves the textures of the next model to another page and place of the texture sheet. */
void node_texture_offset_set(s32 page, s32 x, s32 y)
{
    if (page == 0 && x == 0 && y == 0)
        node_state.texture_offset = 0;
    else
        node_state.texture_offset = TEXTURE_OFFSET_ON | ((page & 1) << 14) | ((x & 0x7F) << 7) | (y & 0x7F);
}
