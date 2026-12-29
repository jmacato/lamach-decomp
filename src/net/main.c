#include "network_board.h"

/* A message goes around the ring once: each machine receives it, and then sends it to the next one. */
#define MESSAGE_RECEIVE { dma_set_message(); received = 0; receive_start(); received_wait(); }
#define MESSAGE_SEND { sent = 0; send_start(); sent_wait(); }

/* The machine is a part of the ring now. */
#define RING_READY(table_set, timer_set) \
    { \
        status_write(); \
        LEDS(0xFE); \
        state = STATE_EXCHANGE; \
        swap_banks = 1; \
        packets_size_set(); \
        table_set(); \
        header_write(); \
        timer_set(); \
    }

/* Program start. The master counts the machines of the ring, the others wait for its message. */
void start(void)
{
    SET_STATUS(INTERRUPTS_OFF);
    chips_init();
    memory_init();
    SET_STATUS(INTERRUPTS_ON);
    unused_87000_clear();
    state = STATE_IDLE;
    swap_banks = 0;
    *(u32 *)&place_out = 0;
    *(u32 *)&place_in = 0;
    SWAP_BANKS;
    *(u32 *)&place_out = 0;
    *(u32 *)&place_in = 0;
    led_test();
    good_messages = 0;
    if (settings.role == ROLE_MASTER) {
        JUMP(master_run);
    }
    LEDS(0x2A);
    state = STATE_PASS;
    FALL_INTO(message_wait);
}

/* Waits for a message of the machine before this one. */
void message_wait(void)
{
    register u8 pattern D0;
    register u16 count D6;

    pattern = led_copy;
    pattern = pattern >> 2 | pattern << 6;
    led_copy = pattern;
    leds = pattern;
    dma_set_relay();
    received = 0;
    receive_start();
    d6 = 0;
    for (;;) {
        wait_count += 1;
        count += 1;
        if (received) {
            JUMP(message_check);
        }
        MEMORY_CHANGED;
    }
}

/* No code calls this function. */
void carrier_lost(void)
{
    network_status = STATUS_NO_CARRIER;
    frame_wait();
    for (;;) {
        frame_flag = 0;
        unused_clear();
        DISABLE_INTERRUPTS;
        receive_stop();
        dma_set_relay();
        sent = 0;
        transfer_start();
        ENABLE_INTERRUPTS;
        sent_wait();
        do {
            asm("tstb %0\n\tjne %a1" : : "m"(received), "i"(message_wait));
        } while (frame_flag == 0);
    }
}

/* A message is good if it arrives less than 2 loops after a frame interrupt. From the 64th good message, the board sends each good message on. The message RING_CLOSED starts the count. */
void message_check(void)
{
    register u8 number D0;

    network_detail = wait_count;
    if (wait_count >= 2) {
        JUMP(message_wait);
    }
    good_messages += 1;
    if (good_messages < 64) {
        JUMP(message_wait);
    }
    MESSAGE_SEND;
    if (place_in.player != RING_CLOSED) {
        JUMP(message_wait);
    }
    LEDS(7);
    if (settings.role < 0) {
        JUMP(satellite_run);
    }

    state = STATE_PASS;
    MESSAGE_RECEIVE;
    MESSAGE_SEND;
    MOVE_ZERO(state);
    LEDS(0xBF);
    dma_set_message();
    received = 0;
    receive_start();
    WAIT_FOR(received);
    number = place_in.player;
    number += 1;
    place_in.player = number;
    own_player = number;
    place_out.player = number;
    number = place_in.machine;
    number += 1;
    place_in.machine = number;
    place_out.machine = number;
    own_machine = number;
    MESSAGE_SEND;

    LEDS(0xDF);
    dma_set_message();
    receive_start();
    received = 0;
    received_wait();
    number = place_in.player;
    last_player = number;
    place_out.player = number;
    number = place_in.machine;
    last_machine = number;
    place_out.machine = number;
    MESSAGE_SEND;

    RING_READY(dma_table_set_player, timer_start_set);
    for (;;) {
        state = STATE_PASS;
        MESSAGE_RECEIVE;
        MESSAGE_SEND;
        state = STATE_EXCHANGE;
        dma_set_packets();
        packets_start();
        received_wait();
        sent_wait();
        exchange_count();
    }
}

/* A satellite is not a player. It sends the player number on without a change, and adds 1 only to the machine number. */
void satellite_run(void)
{
    register u8 number D0;

    state = STATE_PASS;
    MESSAGE_RECEIVE;
    MESSAGE_SEND;
    MOVE_ZERO(state);
    LEDS(0xBF);
    dma_set_message();
    received = 0;
    receive_start();
    WAIT_FOR(received);
    number = place_in.player;
    place_out.player = number;
    number |= 0x80;
    own_player = number;
    number = place_in.machine;
    number += 1;
    place_in.machine = number;
    place_out.machine = number;
    own_machine = number;
    MESSAGE_SEND;

    LEDS(0xDF);
    dma_set_message();
    receive_start();
    received = 0;
    received_wait();
    number = place_in.player;
    last_player = number;
    place_out.player = number;
    number = place_in.machine;
    last_machine = number;
    place_out.machine = number;
    MESSAGE_SEND;

    RING_READY(dma_table_set_satellite, timer_start_set);
    for (;;) {
        state = STATE_PASS;
        MESSAGE_RECEIVE;
        MESSAGE_SEND;
        state = STATE_EXCHANGE;
        dma_set_packets();
        packets_start();
        received_wait();
        sent_wait();
        exchange_count();
    }
}

/* Sends messages until the RING_CLOSED of `receive_interrupt` comes back through the ring. Then it sends the numbers 0, and gets the numbers of the last player and the last machine. */
void master_run(void)
{
    register u8 pattern D0;
    register u8 number D0;

    LEDS(0x2A);
    frame_wait();
    state = STATE_SEARCH;
    do {
        pattern = led_copy;
        pattern = pattern >> 2 | pattern << 6;
        led_copy = pattern;
        leds = pattern;
        dma_set_message();
        transfer_begin();
        frame_flag = 0;
        WAIT_FOR(frame_flag);
        receive_stop();
    } while (place_in.player != RING_CLOSED);
    MOVE_ZERO(state);
    LEDS_LATE(0x38);
    dma_set_message();
    transfer_start();
    WAIT_FOR(received);

    LEDS_LATE(0x30);
    delay();
    MOVE_ZERO(place_out.player);
    dma_set_message();
    transfer_start();
    WAIT_FOR(received);
    delay();

    LEDS_LATE(0x20);
    number = place_in.player;
    last_player = number;
    place_out.player = number;
    number = place_in.machine;
    last_machine = number;
    place_out.machine = number;
    MOVE_ZERO(own_player);
    MOVE_ZERO(own_machine);
    dma_set_message();
    transfer_start();
    WAIT_FOR(received);

    RING_READY(dma_table_set_player, timer_start_set_master);
    for (;;) {
        frame_wait();
        dma_set_message();
        transfer_start();
        WAIT_FOR(received);
        dma_set_packets();
        packets_start();
        received_wait();
        sent_wait();
        exchange_count();
    }
}

void unused_clear(void)
{
    unused_7080 = 0;
    unused_7082 = 0;
    unused_7083 = 0;
    unused_7084 = 0;
}
