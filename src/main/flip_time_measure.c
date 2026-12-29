#include "system.h"
#include "chips.h"
#include "enemy.h"
#include "render.h"

enum { REAL3D_BUFFER = 0x2000000 };

/* Measures the time of a frame, and how long after the vertical blank the 3D board changes its buffer. */
void flip_time_measure(void)
{
    s32 start;
    s32 frame;
    s32 rest;

    vblank_wait();
    TILE_FRAME_END = byte_swap(FRAME_END);
    start = time_base();
    vblank_wait();
    frame_time = frame = time_base() - start;

    real3d_start(2);
    TILE_FRAME_END = byte_swap(FRAME_END);
    start = gfx_status_read(0) & REAL3D_BUFFER;
    while ((gfx_status_read(0) & REAL3D_BUFFER) == start) {
    }

    start = time_base();
    vblank_wait();
    TILE_FRAME_END = byte_swap(FRAME_END);
    gfx_status_read(0);
    rest = time_base() - start;
    if (rest < 32) {
        rest = 32;
    }
    vblank_to_flip_time = frame - rest;
}
