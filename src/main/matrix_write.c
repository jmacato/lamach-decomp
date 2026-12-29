#include "render.h"
#include "special.h"

/* The chip takes the position first and then the turn part column by column. */
void matrix_write(u32 *to, const Matrix *matrix)
{
    const u32 *word = (const u32 *)matrix;

    store_le(word[9], to);
    store_le(word[10], ++to);
    store_le(word[11], ++to);
    store_le(word[0], ++to);
    store_le(word[3], ++to);
    store_le(word[6], ++to);
    store_le(word[1], ++to);
    store_le(word[4], ++to);
    store_le(word[7], ++to);
    store_le(word[2], ++to);
    store_le(word[5], ++to);
    store_le(word[8], ++to);
}
