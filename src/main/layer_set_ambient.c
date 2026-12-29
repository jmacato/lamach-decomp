#include "system.h"
#include "layer.h"

void layer_set_ambient(f32 ambient, f32 fog_ambient)
{
    layer_current->ambient = float_to_fixed(ambient, 0, 0, 8);
    layer_current->fog_ambient = float_to_fixed(fog_ambient, 0, 0, 8);
}
