#include "layer.h"

void layer_set_projection(f32 left, f32 top, f32 width, f32 height, f32 scale_x, f32 scale_y,
    f32 offset_y, f32 offset_x, f32 detail, f32 right_z, f32 right_x, f32 bottom_z, f32 bottom_y,
    f32 left_z, f32 left_x, f32 top_z, f32 top_y)
{
    layer_current->left = left * 16.0f;
    layer_current->top = top * 16.0f;
    layer_current->width = width * 4.0f;
    layer_current->height = height * 4.0f;
    layer_current->scale_x = scale_x;
    layer_current->scale_y = scale_y;
    layer_current->offset_x = offset_x;
    layer_current->offset_y = offset_y;
    layer_current->detail = detail;
    layer_current->plane[0][0] = right_z;
    layer_current->plane[0][1] = right_x;
    layer_current->plane[1][0] = bottom_z;
    layer_current->plane[1][1] = bottom_y;
    layer_current->plane[2][0] = left_z;
    layer_current->plane[2][1] = left_x;
    layer_current->plane[3][0] = top_z;
    layer_current->plane[3][1] = top_y;
}
