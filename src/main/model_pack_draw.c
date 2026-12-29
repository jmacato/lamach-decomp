#include "render.h"

/* The polygons must be sent once before the model can be drawn. */
void model_pack_draw(const u32 *pack, s32 send, const Matrix *matrix)
{
    s32 words = *pack++;
    s32 radius = *pack++;
    s32 address = *pack++;

    if (send)
        polygons_send(pack, address, words);
    node_draw_model(address, radius, matrix);
}
