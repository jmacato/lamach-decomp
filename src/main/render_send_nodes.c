#include "render.h"

#define LARGER(a, b) ((a) <= (b) ? (b) : (a))

/* The words of the list memory are byte swapped, so this is LIST_LAST for the chip. */
#define SWAPPED_LAST 2

#define LIST_EMPTY 3

/* Ends the list of each layer and sends the used parts of the lists and nodes. */
void render_send_nodes(void)
{
    s32 i, words = 0;

    for (i = 0; i < layer_total; i++) {
        if (layers[i].list_used > layers[i].list_start) {
            node_list_memory[layers[i].list_used - 1] |= SWAPPED_LAST;
            words = LARGER(layers[i].list_used, words);
        } else if (layers[i].list_start > 0) {
            node_list_memory[layers[i].list_start] = LIST_EMPTY;
            words = LARGER(layers[i].list_start, words);
        }
    }
    if (words > 0)
        dma_copy(CHIP_CULLING(LIST_WORD), node_list_memory, words);
    else {
        node_list_memory[0] = LIST_EMPTY;
        dma_copy(CHIP_CULLING(LIST_WORD), node_list_memory, 1);
    }
    if (node_words)
        dma_copy(CHIP_CULLING(NODE_WORD), node_memory, node_words);
}
