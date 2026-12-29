#include "sound_driver.h"

#define CLEAR_4(place) { *place++ = 0; *place++ = 0; *place++ = 0; *place++ = 0; }
#define CLEAR_LAST_4(place) { *place++ = 0; *place++ = 0; *place++ = 0; *place = 0; }

/* Before one of the loops below: all notes of a chip. */
#define ALL_NOTES(ram, this_chip) { note = ram.notes; d7 = NOTES - 1; chip = this_chip; }

/* The functions with `notes` in the name do the work for one chip. */
void control_stop_streams(void)
{
    register Note *note A4;

    ALL_NOTES(ram_1, CHIP_1);
    stream_notes_stop();
    ALL_NOTES(ram_2, CHIP_2);
    FALL_INTO(stream_notes_stop);
}

void stream_notes_stop(void)
{
    register Note *note A4;
    register s16 count D7;

    do {
        if (note->flags & NOTE_STREAM) {
            note_free();
        }
        note++;
    } while (--count != -1);
}

void control_reset(void)
{
    unused_0EFE = 0x8000;
    FALL_INTO(control_stop_all);
}

/* A command from a sequence (with the last byte 80) does not stop the players. */
void control_stop_all(void)
{
    register Note *note A4;
    register Part *part A4;
    register u32 *place A4;
    register s16 count D7;

    SET_STATUS(TIMERS_OFF);
    if (*a3 != FROM_SEQUENCE) {
        engines_stop();
        place = (u32 *)ram_1.players;
        d7 = 31;
        do {
            *place++ = 0;
        } while (--count != -1);
    }
    ALL_NOTES(ram_1, CHIP_1);
    notes_stop();
    ALL_NOTES(ram_2, CHIP_2);
    notes_stop();
    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        part->flags &= ~PART_PEDAL;
        part++;
    } while (--count != -1);

    /* Loads the DSP programs again. The driver keeps the number of the mixer in a place that is free now. */
    SET_STATUS(TIMERS_OFF);
    LOAD_BYTE(d0, ram_1.program);
    FIRST_BYTE(layer_now) = ram_1.mixer;
    chip = CHIP_1;
    MEMORY_CHANGED;
    a3 = (u8 *)chip_1.coefficients;
    OF_CHIP(a3);
    program_load();
    d0b = FIRST_BYTE(layer_now);
    mixer_set();
    SET_STATUS(TIMERS_OFF);
    LOAD_BYTE(d0, ram_2.program);
    FIRST_BYTE(layer_now) = ram_2.mixer;
    chip = CHIP_2;
    MEMORY_CHANGED;
    a3 = (u8 *)chip_1.coefficients;
    OF_CHIP(a3);
    program_load();
    d0b = FIRST_BYTE(layer_now);
    mixer_set();
    SET_STATUS(INTERRUPTS_ON);
}

void notes_stop(void)
{
    register Note *note A4;
    register ChipRam *ram A4;
    register u32 *place A4;
    register s16 count D7;

    do {
        if (note->flags) {
            note_free();
        }
        note++;
    } while (--count != -1);
    ram = chip;
    AS(u32, ram->song_notes) = 0;
    a4 += (u32)CHIP_1->bends;
    CLEAR_4(place);
    CLEAR_LAST_4(place);
}

void control_stop_song(void)
{
    register Note *note A4;
    register Part *part A4;
    register u32 *place A4;
    register s16 count D7;

    SET_STATUS(TIMERS_OFF);
    if (*a3 != FROM_SEQUENCE) {
        place = (u32 *)ram_1.players;
        CLEAR_LAST_4(place);
    }
    ALL_NOTES(ram_1, CHIP_1);
    song_notes_stop();
    ALL_NOTES(ram_2, CHIP_2);
    song_notes_stop();
    place = (u32 *)ram_1.bends;
    CLEAR_4(place);
    CLEAR_LAST_4(place);
    place = (u32 *)ram_2.bends;
    CLEAR_4(place);
    CLEAR_LAST_4(place);
    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        part->flags &= ~PART_PEDAL;
        part++;
    } while (--count != -1);
    d0 = song_volume;
    song_volume_set();
    SET_STATUS(INTERRUPTS_ON);
}

void song_notes_stop(void)
{
    register Note *note A4;
    register s16 count D7;

    do {
        if (note->flags && (s8)note->order >= 0) {
            note_channel_reset();
            note_free();
        }
        note++;
    } while (--count != -1);
}

void control_stop_effects(void)
{
    register Note *note A4;
    register u32 *place A4;
    register s16 count D7;

    SET_STATUS(TIMERS_OFF);
    if (*a3 != FROM_SEQUENCE) {
        engines_stop();
    }
    place = (u32 *)&ram_1.players[1];
    d7 = 27;
    do {
        *place++ = 0;
    } while (--count != -1);
    ALL_NOTES(ram_1, CHIP_1);
    effect_notes_stop();
    ALL_NOTES(ram_2, CHIP_2);
    effect_notes_stop();
    SET_STATUS(INTERRUPTS_ON);
}

void effect_notes_stop(void)
{
    register Note *note A4;
    register s16 count D7;

    do {
        if (note->flags & NOTE_EFFECT) {
            note_channel_reset();
            note_free();
        }
        note++;
    } while (--count != -1);
}

/* The channel of a note gets its normal pitch, without LFO. */
void note_channel_reset(void)
{
    register Note *note A4;
    register u16 offset D5;

    d5 = 0;
    d5b = note->channel;
    if ((s8)d5b < 0) {
        return;
    }
    a2 = (u8 *)ram_1.bends;
    HIDE_DATA(d5);
    offset <<= 1;
    AT(u16, a2, offset) = 0;
    d5 = note->part;
    offset <<= 5;
    a0 = (u8 *)ram_1.parts;
    CHANGE(FIELD_AT(u16, a0, offset, OFFSET_OF(Part, lfo)), &= LFO_RATE_AND_WAVES);
}

void engines_stop(void)
{
    register Engine *engine A4;
    register s16 count D7;

    if ((s32)sound_data.engines < 0) {
        return;
    }
    engine = ram_1.engines;
    d7 = ENGINES - 1;
    do {
        *a4 = 0;
        engine++;
    } while (--count != -1);
    unused_0EFC = 0;
}
