#include "system.h"
#include "tiles.h"

/* The bits of each plane in the mode register. */
const u16 plane_mode_masks[] = { 0x1103, 0x220C, 0x4430, 0x88C0 };

/* A negative value keeps the present state. */
void plane_set_mode(s32 plane, s32 colors_16, s32 front, s32 option)
{
    TileRegisters *registers = &tile_registers;
    u16 mask, old, set, bit;

    plane &= 3;
    mask = plane_mode_masks[plane];
    old = registers->mode;
    set = mask & old;
    mask = ~mask;

    bit = PLANE_16_COLORS << plane;
    if (colors_16 >= 0) {
        set &= ~bit;
        set |= colors_16 << (plane + 12);
    } else {
        mask |= bit;
    }

    bit = PLANE_FRONT << plane;
    if (front >= 0) {
        set &= ~bit;
        set |= front << (plane + 8);
    } else {
        mask |= bit;
    }

    plane *= 2;
    bit = 3 << plane;
    if (option >= 0) {
        set &= ~bit;
        set |= option << plane;
    } else {
        mask |= bit;
    }
    old &= mask;
    registers->mode = set | old;
}
