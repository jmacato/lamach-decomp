#include "matrix.h"
#include "layer.h"
#include "render.h"

static __inline__ void set_matrix(s32 index, const Matrix *matrix)
{
    matrix_write(layer_matrices[index], matrix);
}

void layer_set_matrix(const Matrix *matrix)
{
    if (matrix == 0) {
        matrix = mat_current();
    }
    layer_current->node.mode &= ~NODE_AT_POSITION;
    set_matrix(layer_number + 1, matrix);
}
