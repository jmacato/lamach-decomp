#include "sound_driver.h"

/* A command of the game arrives here: a status byte (from 80), and then 1 or 2 data bytes. */
INTERRUPT void serial_interrupt(void)
{
    register u8 byte D0;
    register u8 left D1;
    register u8 *place A2;
    register u8 bank D0;

    PUSH("%d0-%d1/%d3/%a2");
    byte = chip_1.serial_in;
    if (echo_on) {
        chip_1.serial_out = byte;
    }
    if ((s8)byte >= 0) {
        left = message_left;
        if (left == 0) {
            left = message_length;
            if (left == 0) {
                goto end;
            }
        }
        left -= 1;
        if (left == 0) {
            goto last;
        }
        message_data = byte;
        goto wait;
    }
    if (byte == 0xFF) {
        JUMP(restart);
    }
    if (byte >= 0xF0) {
        goto end;
    }
    message_status = byte;
    d1 = 2;
    if (byte >= 0xC0) {
        if (byte < 0xE0) {
            left -= 1;
        }
    }
    message_length = left;
    goto wait;

last:
    place = (u8 *)ram_1.queue;
    d3 = queue_write;
    d3w &= 0x3FF;
    a2 += d3;
    d3b = message_length;
    d3b -= 1;
    if (d3b == 0) {
        goto short_message;
    }
    LOAD_WORD(d3, AS(u16, message_status));
    if (d3w != MESSAGE_CONTROL) {
        SHIFT_LEFT(d3, 8);
        d3b = byte;
        d3 <<= 8;
        *(u32 *)place = d3;
        goto put;
    }
    SHIFT_LEFT(d3, 8);
    d3b = byte;
    d3 <<= 8;
    *(u32 *)place = d3;
    /* The commands to stop work at once. */
    if (byte != CONTROL_STOP_ALL) {
        if (byte == CONTROL_STOP_EFFECTS) {
            goto stop_effects;
        }
        if (byte != CONTROL_STOP_SONG) {
            goto put;
        }
        ram_1.players[0].flags = 0;
        goto put;
    }
    ram_1.players[0].flags = 0;
stop_effects:
    ram_1.players[1].flags = 0;
    ram_1.players[2].flags = 0;
    ram_1.players[3].flags = 0;
    ram_1.players[4].flags = 0;
    ram_1.players[5].flags = 0;
    ram_1.players[6].flags = 0;
    ram_1.players[7].flags = 0;
    goto put;

short_message:
    *place++ = message_status;
    *place++ = byte;
    *(u16 *)place = 0;
put:
    queue_write += 4;
    queue_count += 1;
    bank = bank_turn;
    ROTATE_BYTE(bank, 1);
    bank_turn = bank;
    bank &= 15;
    d3b = bank_copy;
    d3b &= 0xF0;
    bank |= d3b;
    bank_register = bank;
    position_wait = 0;
wait:
    message_left = left;
end:
    POP("%d0-%d1/%d3/%a2");
}

/* Puts the message of d1 into the queue. */
void queue_put(void)
{
    register u32 *place A1;

    place = ram_1.queue;
    d0 = queue_write;
    d0w &= 0x3FF;
    a1 += d0;
    *place = d1;
    queue_write += 4;
    queue_count += 1;
}

/* A sequence can also go to the serial output. */
void player_send(void)
{
    register Player *player A2;

    if (player->flags & PLAYER_SERIAL) {
        if (chip_1.serial_status & SERIAL_FULL) {
            JUMP(player_send);
        }
        chip_1.serial_out = d0b;
    }
}

void player_send_status(void)
{
    register Player *player A2;

    if (player->flags & PLAYER_SERIAL) {
        if (chip_1.serial_status & SERIAL_FULL) {
            JUMP(player_send_status);
        }
        chip_1.serial_out = d1b;
    }
}
