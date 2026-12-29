#include "layer.h"

void layer_set_scroll_distance(f32 distance)
{
    if (distance > 0.0) {
        layer_current->scroll_distance = distance;
    }
}
