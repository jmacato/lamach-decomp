#include "sound_driver.h"

/* The controllers of an FM voice change its first layer. The inputs, the depth and the selected input also change the notes of the channel that play now. */

#define INPUT AT(u16, layer->inputs, offset)
#define BYTE AT(u8, &layer->step_time, offset)

/* If the voice of the part is not an FM voice, the controller has no effect. */
void fm_layer_find(void)
{
    register Part *part A0;
    register List *voices A1;
    register u16 offset D1;

    voices = sound_data.voices_to;
    d1 = 0;
    d1b = part->voice;
    DOUBLE_SIGNED(d1);
    offset = FIELD_AT(u16, voices, offset, 2);
    a1 += d1;
    if (*((u16 *)a1)++ != VOICE_FM << 8) {
        LEAVE_CALLER;
    }
}

/* The first part of the channel. If there is none, the controller has no effect. */
void part_find(void)
{
    register Part *part A0;
    register u8 channel D5;
    register s16 count D7;

    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        if (part->flags && channel == part->channel) {
            RETURN;
        }
        part++;
    } while (--count != -1);
    LEAVE_CALLER;
}

void controller_fm_input_1_low(void)
{
    register u16 offset D2;

    part_find();
    offset = 0;
    FALL_INTO(fm_input_low_set);
}

void fm_input_low_set(void)
{
    register Layer *layer A1;
    register u8 value D0;
    register u16 offset D2;

    fm_layer_find();
    CHANGE(SECOND_BYTE(INPUT), &= 0x80);
    CHANGE(SECOND_BYTE(INPUT), |= value);
    JUMP(fm_notes_set);
}

void controller_fm_input_1_high(void)
{
    register u16 offset D2;

    part_find();
    offset = 0;
    FALL_INTO(fm_input_high_set);
}

void fm_input_high_set(void)
{
    register Layer *layer A1;
    register u16 value D0, input D1;
    register u16 offset D2;

    fm_layer_find();
    input = INPUT;
    input &= 127;
    value <<= 7;
    input |= value;
    INPUT = input;
    FALL_INTO(fm_notes_set);
}

void fm_notes_set(void)
{
    register Part *part A0;
    register Note *note A4;
    register u8 channel D5;

    channel = part->channel;
    note = ram_1.notes;
    d7 = NOTES - 1;
    fm_notes_set_chip();
    note = ram_2.notes;
    d7 = NOTES - 1;
    FALL_INTO(fm_notes_set_chip);
}

void fm_notes_set_chip(void)
{
    register Layer *layer A1;
    register Note *note A4;
    register Slot *slot A5;
    register u8 channel D5;
    register s16 count D7;

    do {
        if (channel == note->channel && note->flags) {
            slot = note->slot;
            FIRST_BYTE(slot->modulation) = layer->depth;
            d4 = (u32)slot;
            d4w >>= 4;
            d4 += OFFSET_OF(SoundChip, stack);
            a5 = (u8 *)d4;
            AS(u16, *a5) = layer->inputs[0];
            AS(u16, a5[64]) = layer->inputs[1];
        }
        note++;
    } while (--count != -1);
}

void controller_fm_input_2_low(void)
{
    part_find();
    d2 = 2;
    JUMP(fm_input_low_set);
}

void controller_fm_input_2_high(void)
{
    part_find();
    d2 = 2;
    JUMP(fm_input_high_set);
}

void controller_fm_depth(void)
{
    register Layer *layer A1;
    register u8 value D0;

    part_find();
    fm_layer_find();
    value <<= 4;
    layer->depth &= FM_SECOND_INPUT;
    layer->depth |= value;
    JUMP(fm_notes_set);
}

void controller_fm_input_select(void)
{
    register Layer *layer A1;
    register u8 value D0;

    part_find();
    fm_layer_find();
    if (value == 0) {
        SET_FLAG(layer->depth, FM_SECOND_INPUT);
        JUMP(fm_notes_set);
    }
    CLEAR_FLAG(layer->depth, FM_SECOND_INPUT);
    JUMP(fm_notes_set);
}

/* The time and the steps have 8 bits. One controller sets bit 7, and another one the lower bits. */
void controller_fm_time_high(void)
{
    part_find();
    d2 = 0;
    FALL_INTO(fm_bit_7_set);
}

void fm_bit_7_set(void)
{
    register Layer *layer A1;
    register u8 value D0;
    register u16 offset D2;

    fm_layer_find();
    if (value != 0) {
        SET_BIT_AT(BYTE, 7);
        RETURN;
    }
    CLEAR_BIT_AT(BYTE, 7);
}

void controller_fm_time_low(void)
{
    part_find();
    d2 = 0;
    FALL_INTO(fm_bits_set);
}

void fm_bits_set(void)
{
    register Layer *layer A1;
    register u8 value D0;
    register u16 offset D2;

    fm_layer_find();
    CHANGE(BYTE, &= 0x80);
    CHANGE(BYTE, |= value);
}

void controller_fm_step_high(void)
{
    part_find();
    LOW_WORD(d2) = OFFSET_OF(Layer, step) - OFFSET_OF(Layer, step_time);
    JUMP(fm_bit_7_set);
}

void controller_fm_step_low(void)
{
    part_find();
    LOW_WORD(d2) = OFFSET_OF(Layer, step) - OFFSET_OF(Layer, step_time);
    JUMP(fm_bits_set);
}

void controller_fm_next_high(void)
{
    part_find();
    LOW_WORD(d2) = OFFSET_OF(Layer, next_step) - OFFSET_OF(Layer, step_time);
    JUMP(fm_bit_7_set);
}

void controller_fm_next_low(void)
{
    part_find();
    LOW_WORD(d2) = OFFSET_OF(Layer, next_step) - OFFSET_OF(Layer, step_time);
    JUMP(fm_bits_set);
}

void controller_fm_wave(void)
{
    register Layer *layer A1;
    register u8 value D0;

    part_find();
    fm_layer_find();
    if (value < sound_data.wave_limit) {
        SECOND_BYTE(layer->sample) = value;
    }
}
