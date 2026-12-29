#include "system.h"
#include "layer.h"
#include "render.h"

void layer_set_spotlight(s32 color, s32 fog_color, s32 height, s32 width, f32 y, f32 x, f32 start, f32 range)
{
    layer_current->spot_color = color;
    layer_current->spot_fog_color = fog_color;
    layer_current->spot_height = height;
    layer_current->spot_width = width;
    layer_current->spot_y = float_to_fixed(y, 1, 12, 3);
    layer_current->spot_x = float_to_fixed(x, 1, 12, 3);
    layer_current->spot_start = start;
    layer_current->spot_range = range;
}
