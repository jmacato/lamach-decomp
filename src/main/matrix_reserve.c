#include "render.h"

/* Returns the number of a new matrix that stays until render_init. */
s32 matrix_reserve(void)
{
    return MATRIX_KEPT + matrix_kept_count++;
}
