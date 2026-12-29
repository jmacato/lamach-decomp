#include "render.h"

/* Loads count textures of a list. */
void texture_load(const u32 **list, s32 count)
{
    s32 i;

    frame_wait();
    for (i = 0; i < count; i++) {
        list = texture_load_top(list, 1);
        if (!list)
            break;
        render_start(0);
        if (texture_load_mipmaps(1))
            break;
        render_start(0);
    }
    frame_wait();
    texture_page_flip = texture_move_x = texture_move_y = 0;
}
