#include "system.h"
#include "layer.h"
#include "render.h"

void layer_set_fog(s32 red, s32 green, s32 blue, f32 density, s32 ambient, s32 start)
{
    layer_current->fog_red = red;
    layer_current->fog_green = green;
    layer_current->fog_blue = blue;
    layer_current->fog_density = density;
    layer_current->fog_attenuation = float_to_fixed(density, 0, 0, 8);
    layer_current->fog_ambient = ambient;
    layer_current->fog_start = start;
    layer_current->scroll_fog = float_to_fixed(layer_current->scroll_distance * density, 0, 0, 8);
    layer_current->scroll_attenuation =
        float_to_fixed(layer_current->spot_range / layer_current->scroll_distance, 0, 0, 8);
}
