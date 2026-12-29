#include "render.h"
#include "special.h"

void texture_out_put(u32 word)
{
    store_le(word, texture_out);
    texture_out++;
    texture_words_left--;
}
