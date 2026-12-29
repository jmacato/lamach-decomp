#include "system.h"
#include "network.h"
#include "sound.h"

#define PENDING(number) (BOARD->irq_pending & (mask >> (number) & 1) << (number) + 24)

/* Runs the handler of each interrupt that is pending, and waits until the hardware has removed it. */
void irq_run(void)
{
    s32 mask;

    mask = system_state.irq_mask;
    if (PENDING(0)) {
        irq0_handler();
        do {
            TILE_IRQ_CLEAR = HIGH_BYTE(IRQ_0);
        } while (BOARD->irq_pending & HIGH_BYTE(IRQ_0));
    }
    if (PENDING(1)) {
        vblank_run();
        do {
            TILE_IRQ_CLEAR = HIGH_BYTE(IRQ_VBLANK);
        } while (BOARD->irq_pending & HIGH_BYTE(IRQ_VBLANK));
        system_state.frames_left--;
    }
    if (PENDING(2)) {
        irq2_run();
        do {
            TILE_IRQ_CLEAR = HIGH_BYTE(IRQ_2);
        } while (BOARD->irq_pending & HIGH_BYTE(IRQ_2));
    }
    if (PENDING(3)) {
        irq3_run();
        do {
            TILE_IRQ_CLEAR = HIGH_BYTE(IRQ_3);
        } while (BOARD->irq_pending & HIGH_BYTE(IRQ_3));
    }
    if (PENDING(4)) {
        network_handler();
        NETWORK_IRQ_CLEAR = -1;
        do {
        } while (BOARD->irq_pending & HIGH_BYTE(IRQ_NETWORK));
    }
    if (PENDING(5)) {
        irq5_handler();
        do {
        } while (BOARD->irq_pending & HIGH_BYTE(IRQ_5));
    }
    if (PENDING(6)) {
        sound_port_run();
    }
    if (PENDING(7)) {
        irq7_handler();
        do {
        } while (BOARD->irq_pending & HIGH_BYTE(IRQ_7));
    }
}
