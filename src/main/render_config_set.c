#include "render.h"
#include "special.h"

s32 render_config_set(s32 frame_words, s32 b, s32 c)
{
    u32 *out = render_send_buffer;

    store_le(frame_words, out);
    out++;
    store_le(b, out);
    out++;
    store_le(c, out);
    dma_copy(CHIP_CONFIG, render_send_buffer, 3);
    return 0;
}
