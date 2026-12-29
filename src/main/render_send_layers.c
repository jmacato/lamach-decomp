#include "render.h"

void render_send_layers(void)
{
    s32 i;

    for (i = 0; i < layer_total; i++) {
        dma_copy_swapped(CHIP_CULLING(LAYER_WORD(i)), &layers[i], VIEW_WORDS);
        dma_copy_swapped(CHIP_CULLING(LAYER_WORD(i) + VIEW_WORDS), &layers[i].node, NODE_WORDS);
    }
    if (lod_table_sends) {
        dma_copy_swapped(CHIP_CULLING(LOD_TABLE_WORD), lod_table, lod_table_words);
        lod_table_sends--;
    }
}
