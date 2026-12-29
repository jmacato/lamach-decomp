#include "sound_driver.h"

/* Finds the record of sample d1. For a negative number it is in the sound data, for the others in the RAM of the chip. */
void sample_find(void)
{
    register SampleList *list A1;
    register Sample *sample A1;

    if ((s16)d1w < 0) {
        goto wave;
    }
    list = &ram_1.samples;
    OF_CHIP(list);
    if ((s16)d1w <= (s16)list->last) {
        goto in_list;
    }
    LEAVE_CALLER;
    RETURN;
wave:
    sample = sound_data.wave_samples;
    d1w &= 0x3FF;
    goto found;
in_list:
    d1w -= *(u16 *)a1;
    SKIP((u32 *)a1);
found:
    d1 = (u32)d1w * sizeof(Sample);
    a1 += d1;
    sample_now = sample;
    sample_place = FIRST_BYTE(sample->start);
    if (sample_place >= 0 && sound_data.max_stream_notes == 0) {
        FAR;
        JUMP(caller_exit);
    }
}

#define STREAM AT(Stream, a3, offset)
#define COPY_36 \
    asm("moveml %a1@+,%d0-%d7/%a3\n\tmoveml %d0-%d7/%a3,%a2@"); \
    ADD_BYTES(a2, 36)
#define COPY_252 COPY_36; COPY_36; COPY_36; COPY_36; COPY_36; COPY_36; COPY_36

/* Starts a sample from the ROM. The note gets a free buffer, and the first 1024 bytes of the sample go there. */
void sample_start(void)
{
    register ChipRam *ram A3;
    register Note *note A4;
    register Slot *slot A5;
    register Sample *sample A2;
    register u32 start D7, rest D7;
    register u32 buffer D0, loop D0;
    register u32 used D1, length D1;
    register u32 bit D3;
    register u32 last D2;
    register u16 offset D5;
    register s16 count D6;

    ram = chip;
    start = sample->start;
    if ((s32)start < 0) {
        FAR;
        JUMP(sample_start_ram);
    }
    buffer = (u32)CHIP_1->dsp_ring - STREAM_BUFFER;
    buffer += (u32)chip;
    used = ram->used_buffers;
    CLEAR(bit);
    RAISE_BIT(bit, 31);
    d6 = 31;
next:
    SHIFT_OUT(used, found);
    buffer -= STREAM_BUFFER;
    bit >>= 1;
    if (--count != -1) {
        goto next;
    }
    FAR;
    JUMP(plain_exit);

found:
    ram->used_buffers |= bit;
    note->buffer = d6b;
    AS(u32, slot->loop_start) = STREAM_BUFFER - 1;
    a3 = (u8 *)ram_1.streams;
    OF_CHIP(a3);
    d5 = (u32)note;
    offset &= (NOTES - 1) * sizeof(Stream);
    STREAM.from = start;
    STREAM.to = (u32 *)buffer;
    STREAM.buffer = (u32 *)buffer;
    STREAM.flags = 0;
    OR_LONG(buffer, SLOT_LOOP);
    if ((s8)FIRST_BYTE(sample->loop_start) >= 0) {
        OR_LONG(buffer, SLOT_8_BITS);
    }
    slot->start = buffer;
    length = sample->length;
    TAKE_BIT_31(length, no_loop);
    AND_LONG(start, 0x00FFFFFF);
    loop = sample->loop_start;
    DROP_BIT(loop, 31);
    LOAD_BYTE(d2, FIRST_BYTE(sample->start));
    d2b &= BANK_UPPER;
    STREAM.loop_start = loop;
    CHANGE(FIRST_BYTE(STREAM.loop_start), |= d2b);
    loop -= start;
    rest = length;
    rest -= loop;
    last = length;
    AND_LONG(last, STREAM_BUFFER - 1);
    if ((s32)last >= (s32)rest) {
        /* The complete loop is in the last buffer. */
        AND_LONG(loop, STREAM_BUFFER - 1);
        STREAM.loop_start = loop;
        if ((s16)d1w > STREAM_HALF) {
            if ((s16)d2w <= STREAM_HALF) {
                FIRST_BYTE(STREAM.loop_start) = 0x80;
            }
        }
        LOW_HALF(STREAM.loop_length) = d2w;
        FIRST_BYTE(STREAM.loop_length) = 0x80;
    } else {
        rest -= STREAM_STEP;
        STREAM.loop_length = rest;
    }
    SET_FLAG_AT(STREAM.flags, STREAM_LOOPS);
    CLEAR_FLAG(note->flags, NOTE_ONE_SHOT);
    goto start;

no_loop:
    /* The time of the note: d2 is the speed of the sample. */
    d0 = length;
    d0 -= 1;
    d2w >>= 5;
    d6 = d2;
    d6w >>= 3;
    d2 -= d6;
    DIVIDE_TEST(d0, d2, not_0);
    d0 = 1;
not_0:
    note->ticks = d0w;
    length -= STREAM_STEP;
    SET_FLAG(note->flags, NOTE_COUNTS);
start:
    length -= STREAM_FIRST;
    STREAM.left = length;
    STREAM.phase = 0x20;
    SET_FLAG(note->flags, NOTE_STREAM);
    SET_FLAG_AT(STREAM.flags, STREAM_ON);
    a2 = (u8 *)STREAM.to;
    d0 = STREAM.from;
    AND_LONG(d0, 0x00FFFFFF);
    a1 = (u8 *)d0;
    d1b = bank_turn;
    d1b &= 15;
    d1b |= sound_data.bank_bits;
    d1b |= FIRST_BYTE(STREAM.from);
    bank_copy = d1b;
    bank_register = d1b;
    CHANGE(STREAM.from, += STREAM_FIRST);
    CHANGE(AS(u32, STREAM.to), += STREAM_FIRST);
    COPY_252;
    COPY_252;
    COPY_252;
    COPY_252;
    asm("moveml %a1@+,%d0-%d3\n\tmoveml %d0-%d3,%a2@");
    FAR;
    JUMP(slot_start);
}

/* The time of a release in note ticks, for each release rate. */
const u16 release_times[] = {
    1, 6656, 4352, 3216, 2464, 1712, 1104, 704, 512, 352, 256, 168, 120, 80, 56, 44,
    38, 35, 32, 29, 26, 23, 20, 17, 14, 11, 8, 6, 4, 3, 2, 1
};

/* Starts a sample in the RAM of the chip. */
void sample_start_ram(void)
{
    register Note *note A4;
    register Slot *slot A5;
    register Sample *sample A2;
    register u32 start D7;
    register u32 last D5;

    AND_LONG(start, 0x000FFFFF);
    d0 = start;
    last = sample->length;
    last -= 1;
    if ((s32)last < 0) {
        OR_LONG(start, SLOT_LOOP);
        if ((s8)FIRST_BYTE(sample->loop_start) >= 0) {
            OR_LONG(start, SLOT_8_BITS);
        }
        slot->start = start;
        slot->loop_end = d5w;
        d1 = sample->loop_start;
        DROP_BIT(d1, 31);
        d1 -= d0;
        slot->loop_start = d1w;
        CLEAR_FLAG(note->flags, NOTE_ONE_SHOT);
        JUMP(slot_start);
    }
    OR_LONG(start, SLOT_8_BITS);
    slot->start = start;
    AND_LONG(last, 0x0000FFFF);
    AS(u32, slot->loop_start) = last;
    d2w >>= 5;
    d0 = d2;
    d0w >>= 3;
    d2 -= d0;
    DIVIDE(last, d2);
    note->ticks = d5w;
    SET_FLAG(note->flags, NOTE_COUNTS);
    FALL_INTO(slot_start);
}

/* Marks the slot to play. The marked slots start together at the write of KEYS_CHANGE. */
void slot_start(void)
{
    register Note *note A4;
    register Slot *slot A5;

    FIRST_BYTE(slot->lfo) &= 0x7F;
    d0w = (u16)(u32)a0;
    d0w -= (u16)(u32)CHIP_1->parts;
    d0w /= sizeof(Part);
    note->part = d0b;
    SET_FLAG(note->flags, NOTE_PLAYS);
    FIRST_BYTE(slot->start) |= KEY_ON;
    FALL_INTO(note_exit);
}

void note_exit(void)
{
}

void caller_exit(void)
{
    LEAVE_CALLER;
    FALL_INTO(plain_exit);
}

void plain_exit(void)
{
}
