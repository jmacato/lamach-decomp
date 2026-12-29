#include "render.h"

/* Returns the word address in the polygon memory for a new model. */
s32 model_reserve(const u32 *polygons)
{
    s32 address = model_address;

    model_address += model_words(polygons);
    return address;
}
