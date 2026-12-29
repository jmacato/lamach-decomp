#include "network_board.h"

void transfer_start(void)
{
    received = 0;
    FALL_INTO(transfer_begin);
}

/* Receives and sends at the same time. */
void transfer_begin(void)
{
    link_chip.receive_control.port = LINK_ENABLE;
    timer = 0x7FFF;
    link_chip.send_control.port = LINK_ENABLE;
    link_chip.receive_interrupt.port = LINK_INTERRUPT;
    link_chip.send_interrupt.port = LINK_INTERRUPT;
}

/* The timer depends on the place in the ring, so all machines change their banks at the same time. */
void packets_start(void)
{
    received = 0;
    sent = 0;
    link_chip.receive_control.port = LINK_ENABLE;
    timer = timer_start;
    link_chip.send_control.port = LINK_ENABLE;
    link_chip.receive_interrupt.port = LINK_INTERRUPT;
    link_chip.send_interrupt.port = LINK_INTERRUPT;
}

void receive_start(void)
{
    link_chip.receive_control.port = LINK_ENABLE;
    link_chip.receive_interrupt.port = LINK_INTERRUPT;
}

void send_start(void)
{
    timer = 0x7FFF;
    link_chip.send_control.port = LINK_ENABLE;
    link_chip.send_interrupt.port = LINK_INTERRUPT;
}

void receive_stop(void)
{
    register volatile u8 *mask A5;

    d5b = link_interrupt_status.port;
    d5b = link_chip.receive_status.port;
    link_chip.receive_interrupt.port = 0;
    link_chip.receive_control.port = 0;
    mask = &link_chip.dma_mask.port;
    *mask = 0;
    *mask = 0x40;
    *mask = 0;
    dma_chip.channel_mask.port = 0;
    link_chip.receive_control.port = LINK_RESET;
    link_interrupt_status.port = 0;
}

void delay(void)
{
    register s16 count D1;

    count = 240;
    do {
    } while (--count != -1);
}

void frame_wait(void)
{
    frame_flag = 0;
    WAIT_FOR(frame_flag);
}

void sent_wait(void)
{
    WAIT_FOR(sent);
}

void received_wait(void)
{
    WAIT_FOR(received);
}
