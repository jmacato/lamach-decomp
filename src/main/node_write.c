#include "render.h"
#include "special.h"

void node_write(u32 *to, const Node *node)
{
    const u32 *word = (const u32 *)node;

    store_le(word[0], to);
    store_le(word[1], ++to);
    store_le(word[2], ++to);
    store_le(word[3], ++to);
    store_le(word[4], ++to);
    store_le(word[5], ++to);
    store_le(word[6], ++to);
    store_le(word[7], ++to);
    store_le(word[8], ++to);
    store_le(word[9], ++to);
}
