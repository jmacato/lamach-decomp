#include "sound_driver.h"

/* Program start. After a restart, the value of command 0D stays. */
void start(void)
{
    register s16 count D7;
    register s16 quarter D6;
    register s16 chips D2;
    register u8 bank D0, bits D1;
    register u8 level D4;
    register u32 *to A0;

    SET_STATUS(INTERRUPTS_OFF);
    CLEAR(d0);
    CLEAR(d1);
    CLEAR(d2);
    CLEAR(d3);
    CLEAR(d4);
    CLEAR(d5);
    CLEAR(d6);
    CLEAR(d7);
    a0 = (u8 *)d0;
    a1 = (u8 *)d0;
    a2 = (u8 *)d0;
    a3 = (u8 *)d0;
    a4 = (u8 *)d0;
    a5 = (u8 *)d0;
    a6 = (u8 *)d0;
    a5 = (u8 *)&chip_1;
    FIRST_BYTE(chip_1.volume) = 0;
    FIRST_BYTE(chip_2.volume) = 0;
    d0 = 0;
    bank |= sound_data.bank_bits;
    bank_register = bank;
    count = 0x4000;
    do {
        d1 = d1 >> 8 | d1 << 24;
    } while (--count != -1);
    AS(u16, chip_1.control) = CONTROL_RAM_4_MBIT | CONTROL_18_BITS;
    AS(u16, chip_2.control) = CONTROL_RAM_4_MBIT | CONTROL_18_BITS;
    NOP;
    NOP;
    NOP;
    NOP;
    chip_1.ring = RING_64_KB | RING_AT_70000;
    chip_2.ring = RING_64_KB | RING_AT_70000;
    d4 = 0;
    if (restart_mark[0] == 'Erro' && restart_mark[1] == 'rSet') {
        level = direct_change;
    }

    to = (u32 *)&ram_1;
    d2 = 1;
    do {
        d6 = 3;
        bank = 0xF0;
        do {
            count = 0x6FFF;
            do {
                *to++ = 0;
            } while (--count != -1);
            bank >>= 1;
            bits = bank;
            bits &= 15;
            bits |= sound_data.bank_bits;
            bank_register = bits;
        } while (--quarter != -1);
        to = (u32 *)&ram_2;
    } while (--chips != -1);

    direct_change = level;
    master_volume = 64;
    vectors_copy();
    chips_init();
    chip = CHIP_1;
    dsp_clear();
    chip = CHIP_2;
    dsp_clear();
    notes_init();
    streams_init();
    samples_copy();
    driver_init();
    waves_copy();
    voices_copy();
    chip_1.volume = 15;
    chip_2.volume = 15;
    driver_ok = 'OK';
    next_song_command = -1;
    clock_count = CLOCK_TICKS;
    d0 = 0;
    bank |= sound_data.bank_bits;
    bank_register = bank;
    bank_copy = bank;
    d0b = chip_1.serial_in;
    d0b = chip_1.serial_in;
    d0b = chip_1.serial_in;
    d0b = chip_1.serial_in;
    SET_STATUS(INTERRUPTS_ON);
    a6 = (u8 *)ram_1.streams;
    JUMP(stream_check_1);
}

void chips_init(void)
{
    register const u16 *from A1;
    register u16 *to A0;
    register s16 count D7;

    a0 = (u8 *)&chip_1;
    slots_init();
    a0 = (u8 *)&chip_2;
    slots_init();
    to = chip_1.timers;
    from = common_start_values;
    d7 = 9;
    do {
        *to++ = *from++;
    } while (--count != -1);
}

/* Stops the 32 slots of a chip. The inner loop writes all inputs to the same slot, so each slot ends with input 15 and level 0. */
void slots_init(void)
{
    register Slot *slot A0;
    register u8 input D2;
    register s16 inputs D6;
    register s16 count D7;

    d0 = KEYS_CHANGE;
    d1 = 0xFFFFFFFF;
    d7 = SLOTS - 1;
    do {
        d6 = 15;
        d2 = 0;
        do {
            slot->send = input;
            input += 8;
        } while (--inputs != -1);
        AS(u32, slot->stack_off) = 0;
        AS(u32, slot->lfo) = 0;
        slot->envelope_end = d1b;
        slot->attenuation = d1b;
        FIRST_BYTE(slot->start) = d0b;
        slot++;
    } while (--count != -1);
}

void vectors_copy(void)
{
    register u32 *from A0;
    register u32 *to A1;
    register s16 count D7;

    to = ram_1.vectors;
    from = program_vectors;
    d7 = 63;
    do {
        *to++ = *from++;
    } while (--count != -1);
}

/* The engine sounds and the parts of the effects. Then setup 0 gives the other parts. */
void driver_init(void)
{
    register u32 *place A2;
    register Engine *engine A2;
    register Part *part A2;
    register EngineList *engines A3;
    register EngineSound *sound A4;
    register u8 *from A1;
    register s16 count D7;
    register u16 parts D7;
    register u16 number D0;
    register s16 bytes D6;

    place = (u32 *)ram_1.engines;
    d7 = 31;
    do {
        *place++ = 0;
    } while (--count != -1);
    engines = sound_data.engines;
    d7 = (u32)engines;
    if ((s32)d7 >= 0) {
        engine = ram_1.engines;
        from = sound_data.engine_starts;
        d7 = ENGINES - 1;
        do {
            d0 = 0;
            d0b = *from++;
            if ((s8)d0b >= 0) {
                engine->number = d0b;
                number <<= 2;
                sound = FIELD_AT(EngineSound *, engines, number, 2);
                engine->send = sound->send;
                engine->unused04 = sound->unused03;
                MOVE_FF(engine->volume);
            }
            engine++;
        } while (--count != -1);
    }
    part = ram_1.parts;
    from = (u8 *)sound_data.setups;
    d0 = AS(List, *from).offsets[0];
    from += d0;
    d7 = 0;
    parts = *((u16 *)from)++;
    if (parts != 0) {
        number = parts;
        parts <<= 5;
        CLEAR(d6);
        d6w = PARTS * sizeof(Part);
        d6w -= parts;
        a2 += d6;
        parts = number;
        parts -= 1;
        do {
            d6 = 15;
            do {
                *a2++ = *from++;
            } while (--bytes != -1);
            *place++ = 0;
            *place++ = 0;
            *place++ = 0;
            *place++ = 0;
        } while (--count != -1);
    }
    ram_1.next_note = ram_1.notes;
    ram_2.next_note = ram_2.notes;
    MOVE_FF(song_volume);
    d0 = 0;
    JUMP(setup_select);
}

void notes_init(void)
{
    a4 = (u8 *)ram_1.notes;
    d0 = (u32)&chip_1;
    notes_init_chip();
    a4 = (u8 *)ram_2.notes;
    d0 = (u32)&chip_2;
    notes_init_chip();
    d1 = 0xFFFFFFFF;
    d0b = sound_data.max_stream_notes;
    d1 >>= d0;
    ram_1.used_buffers = d1;
    ram_2.used_buffers = d1;
    bank_turn = 0x77;
    ram_1.ram_set = NO_SET;
    ram_2.ram_set = NO_SET;
    MOVE_FF(ram_1.program);
    MOVE_FF(ram_2.program);
}

/* Note n uses slot n. */
void notes_init_chip(void)
{
    register Note *note A4;
    register s16 count D7;

    d7 = NOTES - 1;
    do {
        *(u32 *)note = d0;
        note++;
        d0w += sizeof(Slot);
    } while (--count != -1);
}

/* The value for `watch` that selects the slot of the next stream. The driver writes it before it goes to that stream, because the chip needs time to show the position. */
void streams_init(void)
{
    register Stream *stream A1;
    register u8 number D2;
    register s16 count D7;

    stream = ram_1.streams;
    LOW_BYTE(d2) = 8;
    d7 = NOTES - 1;
    do {
        stream->next_watch = number;
        number += 8;
        stream++;
    } while (--count != -1);
    stream = ram_2.streams;
    LOW_BYTE(d2) = 8;
    d7 = NOTES - 1;
    do {
        stream->next_watch = number;
        number += 8;
        stream++;
    } while (--count != -1);
}

void waves_copy(void)
{
    register const u32 *from A0;
    register u32 *to A1;
    register s16 count D7;

    from = memory_waves;
    MOVE_ADDRESS(to, CHIP_1->waves);
    count = 0x1FF;
    do {
        *to++ = *from++;
        *to++ = *from++;
    } while (--count != -1);
    from = memory_waves;
    MOVE_ADDRESS(to, CHIP_2->waves);
    count = 0x1FF;
    do {
        *to++ = *from++;
        *to++ = *from++;
    } while (--count != -1);
}

void samples_copy(void)
{
    register u32 *from A0;
    register u32 *to A1;
    register s16 count D7;

    if ((s8)FIRST_BYTE(sound_data.samples) < 0) {
        return;
    }
    from = (u32 *)sound_data.samples;
    d7 = *from;
    to = (u32 *)&ram_1.samples;
    *to++ = *from++;
    do {
        *to++ = *from++;
        *to++ = *from++;
        *to++ = *from++;
    } while (--count != -1);
    from = (u32 *)sound_data.samples;
    d7 = *from;
    to = (u32 *)&ram_2.samples;
    *to++ = *from++;
    do {
        *to++ = *from++;
        *to++ = *from++;
        *to++ = *from++;
    } while (--count != -1);
}

/* The controllers change the copy of the voices. */
void voices_copy(void)
{
    register u8 *from A0;
    register u8 *to A1;
    register s16 count D7;

    from = sound_data.voices;
    to = (u8 *)sound_data.voices_to;
    d7 = sound_data.voices_size;
    do {
        *to++ = *from++;
    } while (--count != -1);
}

void bus_error(void)
{
    d0 = 8;
    JUMP(error_restart);
}

void address_error(void)
{
    d0 = 9;
    JUMP(error_restart);
}

void other_error(void)
{
    d0 = 4;
    FALL_INTO(error_restart);
}

void error_restart(void)
{
    SET_STATUS(INTERRUPTS_OFF);
    JUMP(restart);
}

void restart(void)
{
    SET_STACK(ram_1.waves);
    restart_mark[0] = 'Erro';
    restart_mark[1] = 'rSet';
    JUMP(start);
}
