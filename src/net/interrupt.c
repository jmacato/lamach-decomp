#include "network_board.h"

/* Comes once in each frame of the game. */
INTERRUPT void frame_interrupt(void)
{
    register u16 count D0;

    DISABLE_INTERRUPTS;
    PUSH("%d0-%sp");
    frame_flag = 0xFF;
    frame_interrupt_clear = 0xFF;
    wait_count = 0;
    timer_flag = 0;
    count = frame_count;
    asm("rolw #8,%0" : "=d"(count) : "0"(count));
    shared_header.frame = count;
    if (swap_banks == 1) {
        SWAP_BANKS;
    }
    POP("%d0-%sp");
    asm("andiw #-513,%sr");
}

INTERRUPT void receive_interrupt(void)
{
    register u8 *now A6;

    PUSH("%d5/%a5-%fp");
    now = &state;
    if (*now == STATE_PASS) {
        port_400e0 = 0;
    }
    if (*now == STATE_EXCHANGE) {
        DETAIL_RECEIVE = link_chip.receive_status.port;
    }
    receive_stop();
    received = 0xFF;
    if (*now == STATE_SEARCH) {
        place_out.player = RING_CLOSED;
    }
    POP("%d5/%a5-%fp");
}

INTERRUPT void send_interrupt(void)
{
    register volatile u8 *status A5;

    PUSH("%d5/%a5");
    if (state == STATE_EXCHANGE) {
        DETAIL_SEND = link_chip.send_status.port;
    }
    d5b = link_interrupt_status.port;
    status = &link_chip.send_status.port;
    d5b = *status;
    *status = LINK_STATUS_CLEAR;
    link_chip.send_control.port = 0;
    link_chip.dma_mask.port = 0x82;
    link_chip.send_interrupt.port = 0;
    link_interrupt_status.port = 0;
    sent = 0xFF;
    POP("%d5/%a5");
}

INTERRUPT void unused_interrupt(void)
{
}

/* All packets are here. The game gets this bank, and the board the other one. */
INTERRUPT void timer_interrupt(void)
{
    PUSH("%d0-%sp");
    timer_interrupt_clear = 0xFF;
    timer_flag = 0xFF;
    SWAP_BANKS;
    POP("%d0-%sp");
}
