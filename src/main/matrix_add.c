#include "render.h"

/* Without a matrix it takes the current one. Returns the matrix number for a node. */
s32 matrix_add(const Matrix *matrix)
{
    if (matrix == 0)
        matrix = mat_current();
    matrix_write(matrix_frame_memory[matrix_frame_count], matrix);
    return MATRIX_FRAME + matrix_frame_count++;
}
