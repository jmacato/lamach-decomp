#include "network_board.h"

/* Writes the shared header in both banks. The second one has no numbers of the machines. */
void header_write(void)
{
    register u16 *from A1;
    register u16 *to A2;
    register u16 value D0;
    register u8 low D0;

    from = (u16 *)&dma_table;
    to = shared_header.dma;
    *to++ = *from++;
    *to++ = *from++;
    *to++ = *from++;
    *to++ = *from++;
    shared_header.role = settings.role;
    low = last_player;
    value <<= 8;
    low = last_machine;
    shared_header.last = value;
    low = own_player;
    value <<= 8;
    low = own_machine;
    shared_header.own = value;
    SWAP_BANKS;
    from = (u16 *)&dma_table;
    to = shared_header.dma;
    *to++ = *from++;
    *to++ = *from++;
    *to++ = *from++;
    *to++ = *from++;
    shared_header.role = settings.role;
    low = last_player;
    value <<= 8;
    shared_header.last = value;
    low = own_player;
    value <<= 8;
    shared_header.own = value;
}

/* Switches the LEDs on one after the other. */
void led_test(void)
{
    register u8 pattern D0;
    register s16 count D1;
    register s16 wait D2;

    MOVE_ZERO(network_detail);
    MOVE_ZERO(network_status);
    LOW_BYTE(d0) = 0xFF;
    LOW_WORD(d1) = 7;
    do {
        leds = pattern;
        wait = 0xC000;
        do {
            NOP;
        } while (--wait != -1);
        pattern <<= 1;
    } while (--count != -1);
}

/* Each exchange moves the pattern of the LEDs. */
void exchange_count(void)
{
    register u8 pattern D3;

    pattern = led_copy;
    ROTATE_BYTE(pattern, 2);
    led_copy = pattern;
    leds = pattern;
    frame_count += 1;
}

void status_write(void)
{
    register u8 *status A2;

    status = (u8 *)&network_status;
    *status++ = last_player;
    *status = own_player;
}

void timer_start_set(void)
{
    register u16 offset D0;
    register u8 distance D0;
    register u8 own D1;

    offset = 0;
    distance = last_machine;
    own = own_machine;
    distance -= own;
    offset += offset;
    asm("movew %%pc@(dat_00001214,%1:w),%0" : "=m"(timer_start) : "d"(offset));
}

void timer_start_set_master(void)
{
    timer_start = 0x6C78;
}
