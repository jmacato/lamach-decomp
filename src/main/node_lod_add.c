#include "render.h"
#include "special.h"

/* The next level has the same model. */
#define LOD_SAME 0x1000000

/* Adds a table of four models for the four levels of detail and returns its address for a node. */
s32 node_lod_add(u32 a, u32 b, u32 c, u32 d)
{
    s32 word = node_words;
    u32 *out;
    s32 address;

    a = a == b ? a | LOD_SAME : a;
    b = b == c ? b | LOD_SAME : b;
    c = c == d ? c | LOD_SAME : c;
    d |= LOD_SAME;
    out = &node_memory[word];
    store_le(a, out);
    out++;
    store_le(b, out);
    out++;
    store_le(c, out);
    out++;
    store_le(d, out);
    address = word + NODE_WORD;
    node_words = word + 4;
    return address;
}
