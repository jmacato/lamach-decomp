#include "render.h"

s32 render_frame_end(void)
{
    render_send_layers();
    render_send_matrices();
    render_send_nodes();
    render_send_polygons();
    render_start(0);
    return 0;
}
