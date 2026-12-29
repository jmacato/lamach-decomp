#include "render.h"

/* Without a matrix it takes the current one. Returns the place of the matrix in the send memory. */
u32 *matrix_set(u32 number, const Matrix *matrix)
{
    u32 *to;

    if (matrix == 0)
        matrix = mat_current();
    if (number < MATRIX_KEPT) {
        to = layer_matrices[number];
        matrix_write(to, matrix);
    } else if (number < MATRIX_FRAME) {
        u32 row = number - MATRIX_KEPT;

        to = matrix_kept_memory[row];
        matrix_write(to, matrix);
    } else {
        u32 row = number - MATRIX_FRAME;

        to = matrix_frame_memory[row];
        matrix_write(to, matrix);
    }
    return to;
}
