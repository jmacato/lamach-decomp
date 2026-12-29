#include "sound_driver.h"

/* Bit 7 of the last byte of an event: the next event comes at the same time. */
#define CHAIN(name) { TAKE_BIT_7(name, last); SET_FLAG(player->flags, PLAYER_CHAIN); last: ; }
/* The 68000 compares with the subtraction. GCC adds a test. */
#define COUNT_DOWN(ticks, label) asm("subqw #1,%0\n\tjgt %l1" : "=m"(ticks) : "i"(&&label))
#define RUN_AT_ZERO(ticks, function) asm("subqw #1,%0\n\tjle %a1" : "=m"(ticks) : "i"(function))

/* One tick of all sequences. If a tick comes while the driver changes notes, the driver only counts it. The next tick gives it to the song, but not to the effects. */
INTERRUPT void tick_interrupt(void)
{
    register Player *player A2;

    PUSH("%d0-%d1/%a0-%a3");
    LOAD_WORD(d0, sound_data.timer);
    if (tick_change != 0) {
        if (tick_change >= 0) {
            tick_change = 0;
            d0w -= 48;
        } else {
            tick_change = 0;
            d0w += 48;
        }
    }
    chip_1.timers[0] = d0w;
    chip_1.interrupts_clear = TIMER_A;
    if (busy != 0) {
        goto late;
    }
    if (queue_count < 252) {
        busy = BUSY_PLAYERS;
        player = ram_1.players;
    song:
        if (clock_on) {
            CHANGE(clock_count, -= 1);
            if (clock_count == 0) {
                clock_count = CLOCK_TICKS;
                chip_1.serial_out = SERIAL_CLOCK;
            }
        }
        SET_STATUS(INTERRUPTS_OFF);
        if ((s8)player->flags < 0) {
            if (fade_out_ticks != 0) {
                song_fade_out();
            }
            if (fade_in_ticks != 0) {
                song_fade_in();
            }
            if (!fast_mode) {
                COUNT_DOWN(player->ticks, waits);
            }
            player_run();
        waits: ;
        }
        if (late_ticks != 0) {
            late_ticks -= 1;
            goto song;
        }
        SET_STATUS(INTERRUPTS_ON);
        player++;
        player_tick();
        player++;
        player_tick();
        player++;
        player_tick();
        player++;
        player_tick();
        player++;
        player_tick();
        player++;
        player_tick();
        player++;
        player_tick();
        position_wait = 0;
        busy = 0;
    }
    POP("%d0-%d1/%a0-%a3");
    RETURN;

late:
    late_ticks += 1;
    POP("%d0-%d1/%a0-%a3");
}

void player_tick(void)
{
    register Player *player A2;

    if ((s8)player->flags < 0) {
        goto active;
    }
    RETURN;
active:
    if (fast_mode) {
        JUMP(player_run);
    }
    RUN_AT_ZERO(player->ticks, player_run);
}

void player_run(void)
{
    register Player *player A2;

    a3 = player->event;
    FALL_INTO(player_event);
}

/* Reads one event. Without a new status byte, the last one is still valid. */
void player_event(void)
{
    register Player *player A2;
    register u8 status D1;

    d0 = (u32)a1;
    DROP_BIT(d0, 10);
    a1 = (u8 *)d0;
    d0 = (u32)a3;
    if ((s32)d0 < 0) {
        FAR;
        JUMP(player_step);
    }
    CLEAR_FLAG(player->flags, PLAYER_CHAIN);
    d1 = 0;
    status = *a3++;
    if ((s8)status >= 0) {
        status = player->status;
        a3 -= 1;
    }
    player->status = status;
    d0b = status;
    d0b >>= 2;
    d0w &= 0x1C;
    JUMP_INTO(player_branches, d0, a0);
}

/* One branch for each kind of status, from 80 to F0. */
void player_branches(void)
{
    LONG_JUMP(player_note_off);
    LONG_JUMP(player_two_bytes);
    LONG_JUMP(player_command);
    LONG_JUMP(player_two_bytes);
    LONG_JUMP(player_program);
    LONG_JUMP(player_long_key);
    LONG_JUMP(player_bend);
    LONG_JUMP(player_system);
    NO_RETURN;
}

/* During a fade, a volume command becomes the command 00 00, which does nothing. Its value byte stays in the sequence, and `player_next` reads it as the time. The command to start the next song ends this one. */
void player_command(void)
{
    register Player *player A2;

    d0b = d1b;
    player_send();
    d1 <<= 8;
    d0b = *a3++;
    player_send();
    d1b |= d0b;
    d1 <<= 8;
    if (d0b == 1 && (fade_out_ticks != 0 || fade_in_ticks != 0)) {
        d1 &= FULL(0xFFFF00FF);
        d0 = 0;
    } else {
        d0b = *a3++;
    }
    CHAIN(d0);
    player_send();
    d1b |= d0b;
    d1 <<= 8;
    d1b |= FROM_SEQUENCE;
    queue_put();
    if (next_song_command >= 0) {
        d0 = d1;
        d1 &= FULL(0xF0FFFFFF);
        if (d1 == MESSAGE_NEXT_SONG) {
            d0 = d0 << 8 | d0 >> 24;
            d0b &= 15;
            if (d0b == next_song_channel) {
                player->flags = 0;
            }
        }
    }
    JUMP(player_next);
}

void player_two_bytes(void)
{
    d0b = d1b;
    player_send();
    d1 <<= 8;
    d0b = *a3++;
    player_send();
    d1b |= d0b;
    d1 <<= 8;
    FALL_INTO(player_last_byte);
}

void player_last_byte(void)
{
    register Player *player A2;

    d0b = *a3++;
    CHAIN(d0);
    player_send();
    d1b |= d0b;
    d1 <<= 8;
    queue_put();
    JUMP(player_next);
}

void player_bend(void)
{
    d0b = d1b;
    player_send();
    d1 <<= 8;
    d0b = 0;
    player_send();
    d1 <<= 8;
    JUMP(player_last_byte);
}

void player_program(void)
{
    register Player *player A2;

    d0b = d1b;
    player_send();
    d1 <<= 8;
    d0b = *a3++;
    CHAIN(d0);
    d1b |= d0b;
    d1 <<= 8;
    player_send();
    d0 = 0;
    JUMP(player_put);
}

void player_note_off(void)
{
    register Player *player A2;

    d0b = d1b;
    player_send();
    d1 <<= 8;
    d0b = *a3++;
    CHAIN(d0);
    player_send();
    d1b |= d0b;
    d1 <<= 8;
    LOW_BYTE(d1) = 127;
    d0b = d1b;
    player_send();
    d1 <<= 8;
    queue_put();
    JUMP(player_next);
}

/* A key of 14 bits. The queue gets the event as a normal start of a note. */
void player_long_key(void)
{
    register Player *player A2;

    d1b &= 0x9F;
    d0b = d1b;
    player_send();
    d1 <<= 8;
    d0b = *a3++;
    player_send();
    d1b |= d0b;
    d1 <<= 8;
    d0b = *a3++;
    player_send();
    d1b |= d0b;
    d1 <<= 8;
    d0b = *a3++;
    CHAIN(d0);
    d1b |= d0b;
    queue_put();
    JUMP(player_next);
}

/* Bytes only for the serial output, or the end of the pattern. */
void player_system(void)
{
    register s16 count D0;

    if (d1b != MIDI_SYSEX_NEXT && d1b != MIDI_SYSEX) {
        if (d1b == MIDI_META) {
            JUMP(player_meta);
        }
        FAR;
        JUMP(player_pattern_end);
    }
    player_send_status();
    player_length();
    do {
        d1b = *a3++;
        player_send_status();
    } while (--count != -1);
    JUMP(player_next);
}

/* Reads a length: 7 bits of each byte, the last byte has bit 7 = 0. */
void player_length(void)
{
    d0 = 0;
next:
    d1b = *a3++;
    if ((s8)d1b < 0) {
        d1b &= 127;
        d0b |= d1b;
        d0 <<= 7;
        goto next;
    }
    d0b |= d1b;
    d0 -= 1;
}

void player_meta(void)
{
    if (*a3++ == META_TRACK_END) {
        JUMP(player_pattern_end);
    }
    d1 = 0;
    d1b = *a3++;
    a3 += d1;
    JUMP(player_next);
}

void player_put(void)
{
    d1b |= d0b;
    d1 <<= 8;
    queue_put();
    FALL_INTO(player_next);
}

/* The time to the next event has 1 or 2 bytes. */
void player_next(void)
{
    register Player *player A2;
    register u16 ticks D1;

    if (player->flags & PLAYER_CHAIN) {
        JUMP(player_event);
    }
    d1 = 0;
    d1b = *a3++;
    if (d1b == 0) {
        JUMP(player_event);
    }
    TAKE_BIT_7(d1, one_byte);
    ticks <<= 7;
    d1b |= *a3++;
one_byte:
    player->ticks = ticks;
    player->event = a3;
}

void player_pattern_end(void)
{
    register Player *player A2;
    register u8 **list A0;

    if (!(player->flags & PLAYER_LIST)) {
        JUMP(player_stop);
    }
    list = player->list;
    a3 = *list++;
    d0 = (u32)a3;
    FALL_INTO(player_step);
}

/* A step of the list: a driver command, a pattern, a loop, or the end. */
void player_step(void)
{
    register Player *player A2;
    register u8 **list A0;

    d0 &= FULL(0xFF000000);
    if (d0 == LIST_MESSAGE) {
        d1 = (u32)a3;
        d1 <<= 8;
        d1b |= FROM_SEQUENCE;
        FAR;
        queue_put();
        list = player->list;
        FAR;
        JUMP(player_pattern);
    }
    if ((u32)a3 == LIST_END) {
        JUMP(player_stop);
    }
    if ((u32)a3 == LIST_REPEAT) {
        JUMP(player_repeat);
    }
    if ((u32)a3 == LIST_STOP_ALL) {
        JUMP(players_stop);
    }
    player->list = list;
    JUMP(player_event);
}

void player_stop(void)
{
    register Player *player A2;

    player->flags = 0;
}

void player_repeat(void)
{
    a0 = *(u8 **)a0;
    FALL_INTO(player_pattern);
}

void player_pattern(void)
{
    register Player *player A2;
    register u8 **list A0;

    a3 = *list++;
    player->list = list;
    JUMP(player_event);
}

void players_stop(void)
{
    register u32 *place A0;
    register s16 count D0;

    place = (u32 *)ram_1.players;
    d0 = 31;
    do {
        *place++ = 0;
    } while (--count != -1);
}
