#include "render.h"

/* Sends new texture places for a mirror model. The list holds a normal and a word address for each corner. */
s32 reflection_send(const f32 *list, s32 address, const f32 *turn, s32 count)
{
    u32 place;
    f32 width, height;
    f32 x, y, z;
    f32 nx, ny, nz;
    f32 scale;

    if (!turn)
        turn = mat_current()->turn;
    do {
        width = *list++;
        height = *list++;
        do {
            x = *list++;
            y = *list++;
            z = *list++;
            nx = x * turn[0] + y * turn[3] + z * turn[6];
            ny = x * turn[1] + y * turn[4] + z * turn[7];
            nz = x * turn[2] + y * turn[5] + z * turn[8];
            scale = -2.0 * (nx * 0.0f + ny * 0.0f + nz * -1.0f);
            place = (u32)((scale * nx + 0.0f + 1.0) * 4.0 * width) << 16
                | ((u32)((scale * ny + 0.0f + 1.0) * 4.0 * height) & 0xFFFF);
            dma_copy_swapped(CHIP_POLYGONS(address + *(const s32 *)list), &place, 1);
            list++;
        } while (*(const s32 *)list != REFLECTION_LIST_END);
        list++;
        count--;
    } while (count > 0);
    return 0;
}
