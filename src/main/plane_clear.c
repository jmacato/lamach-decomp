#include "system.h"
#include "tiles.h"

void plane_clear(s32 plane)
{
    mem_fill_words(0, PLANE_CELLS + (plane << 12), 2048);
}
