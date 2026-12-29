#include "board.h"
#include "chips.h"
#include "coin.h"
#include "dma.h"
#include "gamma.h"
#include "heap.h"
#include "network.h"
#include "render.h"
#include "sound.h"
#include "tiles.h"

extern s32 first_start;

void system_init(s8 mode, s32 cold)
{
    reset_line_pulse();
    run_flags |= RUN_TILES_LOCKED | 8;
    board_state.sound = 0;
    board_state.link = 0;
    board_state.graphics = 0;
    board_state.long_chain = 0;
    board_state.short_chain = 0;
    board_state.spare = 0;
    crom_select_bank(0);
    heap_reset();
    irq_init(mode);
    board_state.tile_version = TILE_VERSION >> 24;
    tiles_init();
    coin_init(cold);
    system_flags.channels = 0;
    board_state.started = 1;
    vblank_wait();
    vblank_wait();
    dma_init();
    jtag_restart_needed = 1;
    jtag_find_chips();
    gfx_init();
    gamma_init();
    render_init();
    network_init();
    chip_check_ids();
    system_flags.channels = TEST_ALLOWED >> 24;
    board_state.running = 1;
    system_init_done();
    if (first_start) {
        first_start = 0;
        japan_warning_show();
    }
}
