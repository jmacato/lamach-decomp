#include "render.h"
#include "system.h"

/* Packs a model with its list of normals. The words of the list become pointers into the copy. */
u32 *reflection_model_pack(const u32 *polygons, s32 radius, const s32 *list, s32 address)
{
    u32 *start;
    u32 *link;
    u32 *copy;
    s32 words;
    s32 unused[4];

    start = model_buffer;
    words = model_words(polygons);
    *model_buffer++ = words;
    *model_buffer++ = radius;
    *model_buffer++ = model_address;
    model_address += words;
    link = model_buffer++;
    copy = model_buffer;
    mem_move(copy, polygons, words * 4);
    model_buffer += words;

    *link = (u32)model_buffer;
    *model_buffer++ = *list++;
    *model_buffer++ = *list++;
    do {
        *model_buffer++ = *list++;
        *model_buffer++ = *list++;
        *model_buffer++ = *list++;
        *model_buffer++ = (*list++ * 4 - address) + (s32)copy;
    } while (*list != REFLECTION_LIST_END);
    *model_buffer++ = *list;
    return start;
}
