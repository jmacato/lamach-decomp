#include "render.h"

void render_send_matrices(void)
{
    dma_copy(CHIP_CULLING(MATRIX_WORD(0)), layer_matrices, MATRIX_KEPT * 12);
    if (matrix_kept_count)
        dma_copy(CHIP_CULLING(MATRIX_WORD(MATRIX_KEPT)), matrix_kept_memory, matrix_kept_count * 12);
    if (matrix_frame_count)
        dma_copy(CHIP_CULLING(MATRIX_WORD(MATRIX_FRAME)), matrix_frame_memory, matrix_frame_count * 12);
}
