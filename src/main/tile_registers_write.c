#include "system.h"
#include "tiles.h"

/* A plane register holds the scroll position with the low byte first, and the enable bits. */
#define PLANE(n) ( \
    registers->scroll[n].y >> 24 & 1 \
    | (registers->scroll[n].y >> 16 & 0xFF) << 8 \
    | (registers->planes & 1 << (n)) << (7 - (n)) \
    | (registers->scroll[n].x >> 24 & 1) << 16 \
    | (registers->scroll[n].x >> 16 & 0xFF) << 24 \
    | (registers->planes & 16 << (n)) << (19 - (n)))

void tile_registers_write(void)
{
    if (!(run_flags & RUN_TILES_LOCKED)) {
        TileRegisters *registers = &tile_registers;

        TILE_CHIP->plane[0] = PLANE(0);
        TILE_CHIP->plane[1] = PLANE(1);
        TILE_CHIP->plane[2] = PLANE(2);
        TILE_CHIP->plane[3] = PLANE(3);
        TILE_CHIP->mode = byte_swap(registers->mode);
    }
}
