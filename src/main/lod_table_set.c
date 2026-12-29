#include "render.h"

/* The table goes out with the next four frames. */
void lod_table_set(const f32 *table, s32 words)
{
    lod_table = table;
    lod_table_words = words;
    lod_table_sends = 4;
}
