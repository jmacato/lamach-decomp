#include "render.h"
#include "system.h"

/* A packed model holds the number of words, the radius, the word address and the polygons. */
u32 *model_pack(const u32 *polygons, s32 radius)
{
    u32 *start = model_buffer;
    u32 unused[4];
    u32 words;

    words = model_words(polygons);
    *model_buffer++ = words;
    *model_buffer++ = radius;
    *model_buffer++ = model_address;
    model_address += words;
    mem_move(model_buffer, polygons, words * 4);
    model_buffer += words;
    return start;
}
