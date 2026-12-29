#include "translate.h"
#include "fast_sqrt.h"
#include "render.h"

#define DEPTH 100.0f
#define MODEL_LENGTH 10.0f

s32 line_models[] = {
    SHAPE_BLUE_BEAM, SHAPE_ORANGE_BEAM, SHAPE_YELLOW_BEAM, SHAPE_GREEN_BEAM,
    3844, 3845, 3846, 3847, 3848, 3849, 3850, 3851, 3852, 3853, 3854, 3855,
};

void line_draw(const Vec *from, const Vec *to, s32 color, f32 width)
{
    f32 from_x, from_y, to_x, to_y;
    f32 center_x, center_y, half_x, half_y;
    f32 length;

    if (from->z <= 1.0f || to->z <= 1.0f)
        return;

    from_x = from->x / from->z;
    from_y = from->y / from->z;
    to_x = to->x / to->z;
    to_y = to->y / to->z;
    center_x = (from_x + to_x) / 2.0f;
    center_y = (from_y + to_y) / 2.0f;
    half_x = to_x - center_x;
    half_y = to_y - center_y;
    length = FAST_SQRT(half_x * half_x + half_y * half_y);
    if (length < 0.0001)
        return;

    mat_push_unit();
    mat_translate(center_x * DEPTH, center_y * DEPTH, DEPTH);
    mat_rotate_z_sin_cos(-half_y / length, half_x / length);
    mat_scale(length * DEPTH / MODEL_LENGTH, width * 0.7f, 1.0f);
    node_draw_model(shape_addresses[line_models[color]], 0, 0);
    mat_pop();
}
