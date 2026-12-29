#include "render.h"

/* Moves the next textures to another place on the texture sheet. Each load sets it back to 0. */
void texture_move_set(s32 flip, s32 x, s32 y)
{
    texture_page_flip = flip;
    texture_move_x = x;
    texture_move_y = y;
}
