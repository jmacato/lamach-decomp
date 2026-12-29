#include "render.h"

s32 model_words(const u32 *polygons)
{
    s32 words = 0;
    s32 corners;
    s32 last;

    do {
        corners = *polygons++ & POLYGON_QUAD ? 4 : 3;
        last = *polygons & SURFACE_LAST;
        polygons = polygons + corners * CORNER_WORDS + (POLYGON_WORDS - 1);
        words += corners * CORNER_WORDS + POLYGON_WORDS;
    } while (!last);
    return words;
}
