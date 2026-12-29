#include "heap.h"
#include "render.h"
#include "special.h"

/* Loads nodes that stay in the memory. New static nodes go behind them. */
s32 static_nodes_load(const u32 *data, u32 words)
{
    u32 *copy;
    u32 i;
    u32 start;

    if (words != 0) {
        copy = heap_alloc(words * 4);
        if (copy == 0) {
            dma_copy_swapped(CHIP_CULLING(STATIC_WORD), data, words);
        } else {
            for (i = 0; i < words; i++)
                store_le(*data++, &copy[i]);
            dma_copy(CHIP_CULLING(STATIC_WORD), copy, words);
            heap_free(copy);
        }
        start = STATIC_WORD + words * 4;
    } else {
        start = STATIC_WORD;
    }
    static_start = static_next = start;
    static_serial = STATIC_SERIAL;
    return 0;
}
