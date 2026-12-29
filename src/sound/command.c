#include "sound_driver.h"

/* An event Ax: a command from the game or from a sequence. The numbers 10 to 5F are the banks of the sequences. */
void event_command(void)
{
    register List *banks A4;
    register List *sequences A4;
    register u16 number D0;

    d0 = 0;
    d0b = *a3++;
    d2 = d0;
    if (d0b >= COMMAND_ENGINES) {
        JUMP(engine_command);
    }
    if ((s8)d0b < LIMIT(COMMAND_BANKS)) {
        JUMP(driver_command);
    }
    number -= COMMAND_BANKS;
    banks = sound_data.sequences;
    if ((s16)number > (s16)LAST(banks)) {
        JUMP(command_exit);
    }
    a2 = (u8 *)banks;
    number <<= 1;
    number = FIELD_AT(u16, banks, number, 2);
    if (number == 0xFFFF) {
        JUMP(command_exit);
    }
    a4 += d0;
    d0 = 0;
    d0b = *a3++;
    if ((s16)number > (s16)LAST(sequences)) {
        JUMP(command_exit);
    }
    number <<= 1;
    LOAD_WORD(d1, FIELD_AT(u16, sequences, number, 2));
    a2 += d1;
    SET_STATUS(INTERRUPTS_OFF);
    d3b = *a2++;
    if ((s8)d3b < 0) {
        FAR;
        JUMP(effect_start);
    }
    JUMP(song_request);
}

void command_exit(void)
{
    SET_STATUS(INTERRUPTS_ON);
}

/* Channel 0 starts the song at once. With another channel, the song waits for the command 00 15 on the same channel. If no song plays, it starts at once too. */
void song_request(void)
{
    if (d5b != 0) {
        JUMP(song_wait);
    }
    FALL_INTO(song_start);
}

void song_start(void)
{
    register Player *player A4;
    register u32 *from A2;

    if (clock_on) {
        chip_1.serial_out = SERIAL_SONG;
    }
    AS(u16, next_song_command) = 0xFFFF;
    player = ram_1.players;
    player_clear();
    a2 += 2;
    d0b = *a2++;
    d0b &= PLAYER_OPTIONS;
    player->flags |= d0b;
    fade_out_ticks = 0;
    player->event = (u8 *)*from++;
    player->list = (u8 **)from;
    player->ticks = 1;
    player->flags |= PLAYER_ON | PLAYER_LIST;
    SET_STATUS(INTERRUPTS_ON);
}

void song_wait(void)
{
    register u16 number D0;

    if (ram_1.players[0].flags == 0) {
        JUMP(song_start);
    }
    next_song_channel = d5b;
    next_song_command = d2b;
    number >>= 1;
    next_song_number = d0b;
    SET_STATUS(INTERRUPTS_ON);
}

/* An effect can ask for the player with its number. If not, it gets the first free one. */
void effect_start(void)
{
    register Player *player A4;
    register u8 number D3;
    register s16 count D7, left D6;

    player = &ram_1.players[1];
    d7 = PLAYERS - 2;
    d6w = d7w;
    d0b = number;
    if (d3 & EFFECT_FIXED_PLAYER) {
        number &= 15;
        do {
            if (number == player->number) {
                goto found;
            }
            player++;
        } while (--count != -1);
        player = &ram_1.players[1];
        goto free;
    }
    number &= 15;
free:
    do {
        if ((s8)player->flags >= 0) {
            goto found;
        }
        player++;
    } while (--left != -1);
    SET_STATUS(INTERRUPTS_ON);
    RETURN;

found:
    player_clear();
    player->number = number;
    player->event = a2;
    player->ticks = 1;
    d0b &= PLAYER_OPTIONS;
    player->flags |= d0b;
    SET_FLAG(player->flags, PLAYER_ON);
    SET_STATUS(INTERRUPTS_ON);
}

void player_clear(void)
{
    register u32 *place A4;
    register s16 count D7;

    d7 = 3;
    do {
        *place++ = 0;
    } while (--count != -1);
    a4 -= FULL(0x00000010);
}

/* The commands below 10. */
void driver_command(void)
{
    d0 = 0;
    d0b = *a3++;
    d2w <<= 1;
    JUMP_BY_TABLE(commands, d2);
}

#define COMMAND(function) TABLE_ENTRY(commands, function)
asm(TABLE(commands)
    COMMAND(command_control)
    COMMAND(command_volume)
    COMMAND(command_none)
    COMMAND(command_fade_out)
    COMMAND(command_fade_in)
    COMMAND(command_ram_set)
    COMMAND(command_none)
    COMMAND(setup_select)
    COMMAND(command_program)
    COMMAND(command_input_level)
    COMMAND(command_return_pan)
    COMMAND(command_mixer)
    COMMAND(command_none)
    COMMAND(command_direct_level)
    COMMAND(command_none)
    COMMAND(command_none));

void command_none(void)
{
}

/* Changes the direct level (0 to 7) of all new notes by -7 to 7. */
void command_direct_level(void)
{
    if ((s8)d0b >= LIMIT(64 + 7)) {
        LOW_BYTE(d0) = 64 + 7;
    } else if ((s8)d0b <= 64 - 7) {
        LOW_BYTE(d0) = 64 - 7;
    }
    d0b -= 64;
    direct_change = d0b;
}

/* Command 00: its value is the number of a function. */
void command_control(void)
{
    if ((s8)d0b >= LIMIT(28)) {
        JUMP(control_none);
    }
    d0w <<= 1;
    JUMP_BY_TABLE(controls, d0);
}

#define CONTROL(function) TABLE_ENTRY(controls, function)
asm(TABLE(controls)
    CONTROL(control_none)
    CONTROL(control_stop_all)
    CONTROL(control_stop_song)
    CONTROL(control_stop_effects)
    CONTROL(control_pause)
    CONTROL(control_reset)
    CONTROL(control_stereo)
    CONTROL(control_mono)
    CONTROL(control_key_up)
    CONTROL(control_key_down)
    CONTROL(control_none)
    CONTROL(control_none)
    CONTROL(control_fast_on)
    CONTROL(control_fast_off)
    CONTROL(control_unused_0E)
    CONTROL(control_none)
    CONTROL(control_stop_streams)
    CONTROL(control_unused_11)
    CONTROL(control_unused_12)
    CONTROL(control_echo_on)
    CONTROL(control_echo_off)
    CONTROL(control_next_song)
    CONTROL(control_clock_on)
    CONTROL(control_clock_off)
    CONTROL(control_tick_longer)
    CONTROL(control_tick_shorter)
    CONTROL(control_pan_notes_on)
    CONTROL(control_pan_notes_off));

void control_none(void)
{
}

void control_clock_on(void)
{
    MOVE_FF(clock_on);
}

void control_clock_off(void)
{
    clock_on = 0;
}

void control_tick_longer(void)
{
    tick_change = 1;
}

void control_tick_shorter(void)
{
    MOVE_FF(tick_change);
}

void control_pan_notes_on(void)
{
    MOVE_FF(pan_notes);
}

void control_pan_notes_off(void)
{
    pan_notes = 0;
}

void control_unused_11(void)
{
}

void control_unused_12(void)
{
}

/* The events come without their times. */
void control_fast_on(void)
{
    MOVE_FF(fast_mode);
}

void control_fast_off(void)
{
    fast_mode = 0;
}

void control_key_up(void)
{
    d1 = 1;
    FALL_INTO(parts_transpose);
}

void parts_transpose(void)
{
    register Part *part A1;
    register s16 count D7;

    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        if (!(*a1 & PART_EFFECT)) {
            part->transpose += d1b;
        }
        part++;
    } while (--count != -1);
}

void control_key_down(void)
{
    d1 = 0xFFFFFFFF;
    JUMP(parts_transpose);
}

void control_unused_0E(void)
{
}

void control_stereo(void)
{
    mono = 0;
    JUMP(returns_update);
}

void control_mono(void)
{
    mono = 1;
    FALL_INTO(returns_update);
}

void returns_update(void)
{
    a5 = (u8 *)&ram_1;
    returns_set();
    a5 = (u8 *)CHIP_2;
    JUMP(returns_set);
}

/* The first call starts a pause, the second one ends it. The pause silences only the slots of chip 1, and stops only the song. */
void control_pause(void)
{
    register u16 offset D4;
    register u16 place D2;
    register s16 count D7;

    if (pause_state != 0) {
        goto go_on;
    }
    fade_out_paused = fade_out_ticks;
    fade_out_ticks = 0;
    d7 = SLOTS - 1;
    d4 = 0;
    a5 = (u8 *)&chip_1;
    do {
        CHANGE(AT(u8, a5, offset), |= SLOT_SILENT);
        offset += sizeof(Slot);
    } while (--count != -1);
    pause_state = 0x80;
    asm("bclr #7,%0\n\tjne %l1" : "=m"(ram_1.players[0].flags) : "i"(&&song_plays));
    pause_state = 0x10;
song_plays:
    LOAD_WORD(d0, sound_data.pause_command);
send:
    d0 <<= 8;
    d0 |= FULL(0xA0000000);
    a1 = (u8 *)ram_1.queue;
    place = queue_write;
    d2 &= FULL(0x000003FF);
    AT(u32, a1, place) = d0;
    queue_write += 4;
    queue_count += 1;
    SET_STATUS(INTERRUPTS_ON);
    RETURN;

go_on:
    /* The test of `pause_state` above is still valid. */
    asm("jpl %l0" : : "i"(&&no_song));
    SET_FLAG(ram_1.players[0].flags, PLAYER_ON);
no_song:
    pause_state = 0;
    fade_out_ticks = fade_out_paused;
    d7 = SLOTS - 1;
    d4 = 0;
    a5 = (u8 *)&chip_1;
    do {
        CHANGE(AT(u8, a5, offset), &= 0x1F & ~SLOT_SILENT);
        offset += sizeof(Slot);
    } while (--count != -1);
    LOAD_WORD(d0, sound_data.resume_command);
    goto send;
}

void control_echo_on(void)
{
    echo_on = 1;
}

void control_echo_off(void)
{
    echo_on = 0;
}

/* Starts the song that waits, if the channel is the same. */
void control_next_song(void)
{
    register List *banks A4;
    register List *sequences A4;
    register u16 number D0;

    if (next_song_command < 0) {
        return;
    }
    if (d5b != next_song_channel) {
        return;
    }
    banks = sound_data.sequences;
    a2 = (u8 *)banks;
    d0 = (u8)next_song_command;
    number -= COMMAND_BANKS;
    number <<= 1;
    number = FIELD_AT(u16, banks, number, 2);
    if (number == 0xFFFF) {
        JUMP(command_exit);
    }
    a4 += d0;
    d0 = next_song_number;
    if ((s16)number > (s16)LAST(sequences)) {
        JUMP(command_exit);
    }
    number <<= 1;
    LOAD_WORD(d1, FIELD_AT(u16, sequences, number, 2));
    a2 += d1;
    SET_STATUS(INTERRUPTS_OFF);
    d3b = *a2++;
    JUMP(song_start);
}
