#include "render.h"
#include "system.h"

s32 render_init(void)
{
    texture_callback = 0;
    matrix_kept_count = 0;
    texture_palette_set(0);
    texture_move_set(0, 0, 0);
    render_setup();
    layers_init();
    vblank_wait();
    flip_time_measure();
    return 0;
}
