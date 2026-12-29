#include "system.h"
#include "pad.h"
#include "tiles.h"

/* The lamp shows the time that this takes. */
void vblank_run(void)
{
    set_decrementer(vblank_to_flip_time);
    irq2_time_measure();
    interrupt_select(LAMP_VBLANK, ~LAMP_VBLANK & 0xFF);
    tile_registers_write();
    vblank_handler();
    system_buttons_read(&system_pad);
    bookkeeping_update();
    system_state.vblanks = system_state.vblanks + 1;
    interrupt_select(0, ~LAMP_VBLANK & 0xFF);
}
