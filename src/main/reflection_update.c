#include "render.h"
#include "asm.h"

/* Writes new texture places into the polygons of a packed model, so that it reflects its surroundings. */
void reflection_update(const PackedReflection *list, const Matrix *matrix)
{
    f32 m00 = matrix->turn[0], m10 = matrix->turn[3], m20 = matrix->turn[6];
    f32 m01 = matrix->turn[1], m11 = matrix->turn[4], m21 = matrix->turn[7];
    f32 m02 = matrix->turn[2], m12 = matrix->turn[5], m22 = matrix->turn[8];
    f32 width = list++->value * 4.0;
    f32 height = list++->value * 4.0;
    f64 first, second;
    s32 *words1 = (s32 *)&first;
    s32 *words2 = (s32 *)&second;

    do {
        f32 x = list++->value;
        f32 y = list++->value;
        f32 z = list++->value;
        f32 scale = (x * m02 + y * m12 + z * m22) * 2.0;
        f32 u = (scale * (x * m00 + y * m10 + z * m20) + 1.0) * width;
        f32 v = (scale * (x * m01 + y * m11 + z * m21) + 1.0) * height;

        *list++->place = float_to_int(u, words1) << 16 | (u16)float_to_int(v, words2);
    } while (list->word != REFLECTION_LIST_END);
}
