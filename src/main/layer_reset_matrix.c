#include "matrix.h"
#include "layer.h"
#include "render.h"

void layer_reset_matrix(void)
{
    s32 index = layer_number + 1;

    layer_current->node.mode |= NODE_AT_POSITION;
    matrix_write(layer_matrices[index], &layer_unit_matrix);
}
