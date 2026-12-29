#include "render.h"

/* The new texture places are seen only when the polygons are sent again. */
void reflection_model_draw(const u32 *pack, s32 send, const Matrix *matrix)
{
    s32 words = *pack++;
    s32 radius = *pack++;
    s32 address = *pack++;
    const PackedReflection *list = (const PackedReflection *)*pack++;

    if (matrix == 0)
        matrix = mat_current();
    reflection_update(list, matrix);
    if (send)
        polygons_send(pack, address, words);
    node_draw_model(address, radius, matrix);
}
