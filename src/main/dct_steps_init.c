#include "render.h"
#include "dct.h"

/* Values far from the first corner of a block have larger steps. */
void dct_steps_init(s32 step, s32 first)
{
    s32 i, j;

    for (i = 0; i < 8; i++) {
        for (j = 0; j < 8; j++)
            dct_steps[i][j] = (first + i + j) * step + 1;
    }
    dct_zero_count = dct_unused = 0;
}
