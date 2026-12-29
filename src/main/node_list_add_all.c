#include "render.h"
#include "special.h"

#define ITEM_ADDRESS 0x1FFFFFF

/* Adds the items up to the last one of a list, or until the list of the layer is full. */
void node_list_add_all(const u32 *items)
{
    Layer *layer = layer_current;
    s32 end = layer->list_end - 1;
    u32 item;

    do {
        u32 *to = &node_list_memory[layer->list_used++];

        item = *items;
        store_le(item & ITEM_ADDRESS, to);
        if (layer->list_used >= end)
            return;
        items++;
    } while ((item & LIST_LAST) == 0);
}
