#include "render.h"

/* Loads the textures of a list up to the item that is equal to end. */
void texture_load_until(const u32 **list, const u32 *end)
{
    frame_wait();
    frame_wait();
    while (*list != end) {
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
