#include "sound_driver.h"

/* The sounds of engines: each layer plays in a range of speeds, and the speed sets its level and its pitch. */

/* An event Ax with a number from 60. The channel is the number of the engine, and bit 3 is the chip. */
void engine_command(void)
{
    register Engine *engine A0;

    if ((s32)sound_data.engines < 0) {
        JUMP(engine_exit);
    }
    SET_STATUS(TIMERS_OFF);
    engine = ram_1.engines;
    chip = CHIP_1;
    if (d5 & 8) {
        chip = CHIP_2;
    }
    d5b &= ENGINES - 1;
    d5w <<= 4;
    ADD_WORD(a0, d5w);
    engine_offset = d5b;
    d0b &= 7;
    d0w <<= 2;
    JUMP_INTO(engine_branches, d0, a4);
}

void engine_branches(void)
{
    LONG_JUMP(engine_speed);
    LONG_JUMP(engine_pan);
    LONG_JUMP(engine_send_level);
    LONG_JUMP(engine_send_input);
    LONG_JUMP(engine_select);
    LONG_JUMP(engine_volume);
    LONG_JUMP(engine_exit);
    NO_RETURN;
}

void engine_exit(void)
{
    SET_STATUS(INTERRUPTS_ON);
}

/* Starts, changes and stops the layers for a new speed. */
void engine_speed(void)
{
    register Engine *engine A0;
    register EngineList *engines A2;
    register EngineLayer *layer A2;
    register ChipRam *ram A1;
    register Note *note A4;
    register Slot *slot A5;
    register SampleList *list A3;
    register Sample *sample A3, *now A2;
    register u8 speed D0, limit D1, pan D3;
    register u16 number D6, offset D5;
    register s16 count D7;

    d0 = 0;
    d0b = engine->number;
    engines = sound_data.engines;
    if ((s16)d0w > *(s16 *)a2) {
        JUMP(engine_exit);
    }
    d0w <<= 2;
    a2 = FIELD_AT(u8 *, engines, d0w, 2);
    speed = *a3++;
    if (speed == 0) {
        JUMP(engine_stop);
    }
    d7w = *((u16 *)a2)++;
    SKIP((u16 *)a2);
    number = 0;
next_layer:
    if (layer->from < 0) {
        goto next;
    }
    if (speed < (u8)layer->from) {
        TEST_BIT_AT(engine->layers, number, next);
        goto stop;
    }
    if ((s8)speed > (s8)layer->to) {
        goto above;
    }
    TEST_BIT_AT(engine->layers, number, play);
    d5 = 0;
    d5b = AT(u8, engine->notes, number);
    offset &= NOTES - 1;
    offset <<= 5;
    note = ram_1.notes;
    OF_CHIP(note);
    a4 += d5;
    slot = note->slot;
    engine_note_set();
    goto next;

play:
    d3 = 0;
    d3w = layer->sample;
    list = &ram_1.samples;
    d3w &= 0xFFF;
    if ((s16)d3w > (s16)list->last) {
        SET_STATUS(INTERRUPTS_ON);
        RETURN;
    }
    d3w -= *(u16 *)a3;
    SKIP((u32 *)a3);
    d3 = (u32)d3w * sizeof(Sample);
    a3 += d3;
    sample_now = sample;
    sample_place = FIRST_BYTE(sample->start);
    ram = chip;
    limit = sound_data.max_effect_notes;
    if ((s8)limit <= (s8)ram->effect_notes) {
        goto next;
    }
    PUSH("%d0/%d6-%d7");
    MEMORY_CHANGED;
    a3 = (u8 *)chip;
    note_find_free();
    POP("%d0/%d6-%d7");
    note->flags = NOTE_EFFECT;
    slot = note->slot;
    offset = (u16)(u32)slot;
    offset >>= 5;
    AT(u8, engine->notes, number) = d5b;
    SET_BIT_AT(engine->layers, number);
    note->pitch = d6b;
    note->buffer = engine_offset;
    MOVE_FF(note->channel);
    ram = chip;
    note->order = ram->effect_notes;
    note->order |= ORDER_EFFECT;
    ram->effect_notes += 1;
    if (sample_place >= 0) {
        ram->effect_streams += 1;
    }
    engine_note_set();
    /* `sample_start` calculates the time of the note with d2, but this is the key of the last note. */
    d2w = AS(u16, key_high);
    slot->stack_off = 0;
    slot->modulation = 0;
    slot->lfo = 0;
    slot->send = engine->send;
    pan = layer->pan;
    slot->direct = pan;
    engine->pan = pan;
    PUSH("%d0/%d6-%d7/%a2");
    d3 = 0;
    d3b = layer->rates;
    d0 = d3;
    d0b &= 0xF0;
    d0b >>= 3;
    d0b += 1;
    slot->envelope = d0w;
    d3b &= 15;
    d3b <<= 1;
    d3b += 1;
    AS(u16, slot->envelope_2) = d3w;
    d3w <<= 1;
    LONG_ADDRESS(a3, release_times);
    note->release = AT(u16, a3, d3w);
    now = sample_now;
    if ((s8)FIRST_BYTE(now->length) >= 0) {
        CLEAR_BIT_AT(engine->layers, number);
    }
    sample_start();
    POP("%d0/%d6-%d7/%a2");
    goto next;

above:
    TEST_BIT_AT(engine->layers, number, next);
stop:
    engine_note_stop();
next:
    layer++;
    number += 1;
    if (--count != -1) {
        goto next_layer;
    }
    AS(u8, chip_1) |= KEYS_CHANGE;
    AS(u8, chip_2) |= KEYS_CHANGE;
    SET_STATUS(INTERRUPTS_ON);
}

/* Level and pitch of a layer for the speed d0. */
void engine_note_set(void)
{
    register Engine *engine A0;
    register EngineLayer *layer A2;
    register EnginePoint *point A3;
    register Note *note A4;
    register Slot *slot A5;
    register u8 speed D0, level D0;
    register s16 product D0, slope D1;
    register s16 count D1;

    d3 = d0;
    a3 = a2;
    ADD_BYTES(a3, OFFSET_OF(EngineLayer, points));
    d1 = 3;
next:
    if ((s8)speed >= (s8)*a3) {
        goto after;
    }
    speed -= point[-1].speed;
    d0 = (u32)d0w * (u16)point->slope;
    d0w >>= 8;
    level += point[-1].volume;
    goto found;
after:
    ADD_BYTES(a3, sizeof(EnginePoint));
    if (--count != -1) {
        goto next;
    }
    level = point[-1].volume;
found:
    note->level = level;
    level >>= 1;
    a3 = (u8 *)sound_data.curves;
    ADD_WORD(a3, ((List *)a3)->offsets[0]);
    level = AT(u8, a3, d0w);
    d1 = 0;
    d1b = engine->volume;
    d1 = (u32)d1w * d0w;
    d1 >>= 8;
    d1w += 1;
    d1b = ~d1b;
    d1b >>= 1;
    slot->attenuation = d1b;

    d0 = d3;
    slope = layer->pitch_slope;
    d0 = (s32)product * slope;
    d0 >>= 8;
    d0w += layer->pitch;
    AND_LONG(d0, 0xFFFF);
    DIVIDE(d0, 192);
    d1 = d0;
    d1 = d1 << 16 | d1 >> 16;
    d1w <<= 1;
    a3 = (u8 *)pitch_register;
    d1w = AT(u16, a3, d1w);
    d0b -= 8;
    d0b &= 15;
    d0w = d0w >> 5 | d0w << 11;
    d1w |= d0w;
    slot->pitch = d1w;
    d0 = d3;
}

void engine_note_stop(void)
{
    register Engine *engine A0;
    register u16 number D6, offset D5;

    d5b = AT(u8, engine->notes, number);
    offset &= NOTES - 1;
    offset <<= 5;
    a5 = (u8 *)chip_1.slots;
    OF_CHIP(a5);
    AT(u8, a5, offset) = KEYS_CHANGE;
    a4 = (u8 *)ram_1.notes;
    OF_CHIP(a4);
    SET_FLAG_AT(AT(Note, a4, offset).flags, NOTE_COUNTS);
    CLEAR_BIT_AT(engine->layers, number);
    COPY_FIELD(Note, a4, offset, ticks, release);
}

void engine_stop(void)
{
    register Engine *engine A0;
    register u16 number D6;
    register s16 count D7;

    d7w = *((u16 *)a2)++;
    SKIP((u16 *)a2);
    d6 = 0;
next_layer:
    TEST_BIT_AT(engine->layers, number, next);
    engine_note_stop();
next:
    number += 1;
    if (--count != -1) {
        goto next_layer;
    }
    SET_STATUS(INTERRUPTS_ON);
}

void engine_pan(void)
{
    register Engine *engine A0;
    register Slot *slot A5;
    register u8 pan D0;
    register u16 number D6, offset D5;
    register s16 count D7;

    pan = *a3++;
    pan_convert();
    engine->pan &= ~31;
    engine->pan |= pan;
    pan = engine->pan;
    d7 = 7;
    d6 = 0;
    a4 = (u8 *)ram_1.notes;
    OF_CHIP(a4);
next_layer:
    TEST_BIT_AT(engine->layers, number, next);
    d5b = AT(u8, engine->notes, number);
    offset &= NOTES - 1;
    offset <<= 5;
    slot = AT(Note, a4, offset).slot;
    slot->direct = pan;
next:
    number += 1;
    if (--count != -1) {
        goto next_layer;
    }
    SET_STATUS(INTERRUPTS_ON);
}

void engine_send_level(void)
{
    register u8 value D0;

    value = *a3++;
    if (value >= 7) {
        d0 = 7;
    }
    LOW_BYTE(d7) = 0x78;
    FALL_INTO(engine_send_set);
}

/* The other part of the value, with the bits d7, does not change. */
void engine_send_set(void)
{
    register Engine *engine A0;
    register Slot *slot A5;
    register u8 value D0, send D1;
    register u16 number D6, offset D5;
    register s16 count D7;

    send = engine->send;
    send &= d7b;
    send |= value;
    engine->send = send;
    d7 = 7;
    d6 = 0;
next_layer:
    TEST_BIT_AT(engine->layers, number, next);
    d5b = AT(u8, engine->notes, number);
    offset &= NOTES - 1;
    offset <<= 5;
    a4 = (u8 *)ram_1.notes;
    OF_CHIP(a4);
    slot = AT(Note, a4, offset).slot;
    slot->send = send;
next:
    number += 1;
    if (--count != -1) {
        goto next_layer;
    }
    SET_STATUS(INTERRUPTS_ON);
}

void engine_send_input(void)
{
    register u8 value D0;

    value = *a3++;
    value &= 15;
    value <<= 3;
    LOW_BYTE(d7) = 7;
    JUMP(engine_send_set);
}

/* A new sound for the engine, if no layer plays. */
void engine_select(void)
{
    register Engine *engine A0;
    register EngineList *engines A2;

    if (engine->layers == 0) {
        d0 = 0;
        d0b = *a3++;
        engines = sound_data.engines;
        if ((s16)d0w <= *(s16 *)a2) {
            engine->number = d0b;
            engine->pan = 0;
            d0w <<= 2;
            a2 = FIELD_AT(u8 *, engines, d0w, 2);
            SKIP((u16 *)a2);
            engine->send = *a2++;
            engine->unused04 = *a2++;
            MOVE_FF(engine->volume);
        }
    }
    SET_STATUS(INTERRUPTS_ON);
}

void engine_volume(void)
{
    register Engine *engine A0;
    register Slot *slot A5;
    register u8 volume D0;
    register u16 number D6, offset D5;
    register s16 count D7;

    volume = *a3++;
    volume <<= 1;
    volume += 1;
    engine->volume = volume;
    a4 = (u8 *)ram_1.notes;
    OF_CHIP(a4);
    d7 = 7;
    d6 = 0;
next_layer:
    TEST_BIT_AT(engine->layers, number, next);
    d5b = AT(u8, engine->notes, number);
    offset &= NOTES - 1;
    offset <<= 5;
    slot = AT(Note, a4, offset).slot;
    d1 = 0;
    d1b = AT(Note, a4, offset).level;
    d1b >>= 1;
    a3 = (u8 *)sound_data.curves;
    ADD_WORD(a3, ((List *)a3)->offsets[0]);
    d1b = AT(u8, a3, d1w);
    d1 = (u32)d1w * d0w;
    d1 >>= 8;
    d1w += 1;
    d1b = ~d1b;
    d1b >>= 1;
    slot->attenuation = d1b;
next:
    number += 1;
    if (--count != -1) {
        goto next_layer;
    }
    SET_STATUS(INTERRUPTS_ON);
}
