#include "render.h"

s32 render_frame_begin(void)
{
    node_lists_reset();
    polygon_send_count = 0;
    return 0;
}
