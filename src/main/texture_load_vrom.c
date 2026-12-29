#include "render.h"

/* Sends one item for each frame and waits up to two frames until the chip takes it. */
void texture_load_vrom(const s32 *items, s32 count)
{
    const s32 *item;
    s32 half;
    s32 now;
    u32 i;

    frame_wait();
    while (count-- > 0) {
        item = items;
        items = texture_send_vrom(item, 1);
        half = irq3_get_count();
        render_start(0);
        if (count > 0) {
            i = 0;
            do {
                frame_wait();
                if (texture_callback && texture_callback(0, item))
                    goto end;
                now = irq3_get_count();
                i++;
                if (half != now)
                    break;
            } while (i < 2);
        }
    }
end:
    frame_wait();
    texture_page_flip = texture_move_x = texture_move_y = 0;
}
