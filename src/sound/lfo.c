#include "sound_driver.h"

/* The value `lfo` of a part: rate and wave for the pitch in the first byte, depths and wave for the level in the second one. */

void controller_pitch_wave(void)
{
    register Part *part A0;
    register u8 value D0, channel D5;
    register s16 count D7;

    if ((s8)value >= LIMIT(3)) {
        return;
    }
    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        if (part->flags && channel == part->channel) {
            FIRST_BYTE(part->lfo) &= ~3;
            FIRST_BYTE(part->lfo) |= value;
            notes_lfo_set();
        }
        part++;
    } while (--count != -1);
}

void controller_level_wave(void)
{
    register Part *part A0;
    register u8 value D0, channel D5;
    register s16 count D7;

    if ((s8)value >= LIMIT(4)) {
        return;
    }
    value <<= 3;
    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        if (part->flags && channel == part->channel) {
            SECOND_BYTE(part->lfo) &= ~0x18;
            SECOND_BYTE(part->lfo) |= value;
            notes_lfo_set();
        }
        part++;
    } while (--count != -1);
}

void controller_lfo_rate(void)
{
    register Part *part A0;
    register u8 value D0, channel D5;
    register s16 count D7;

    if ((s8)value > 31) {
        d0 = 31;
    }
    value <<= 2;
    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        if (part->flags && channel == part->channel) {
            FIRST_BYTE(part->lfo) &= ~0x7C;
            FIRST_BYTE(part->lfo) |= value;
            notes_lfo_set();
        }
        part++;
    } while (--count != -1);
}

/* The first layer of the voice limits the depth, and it can add a depth of its own. */
void controller_pitch_depth(void)
{
    register Part *part A0;
    register List *voices A1;
    register u8 value D0, channel D5;
    register u8 depth D3, more D1;
    register u16 offset D3;
    register s16 count D7;

    value <<= 1;
    value &= 0xE0;
    velocity_level = value;
    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        if (part->flags && channel == part->channel) {
            value = velocity_level;
            CLEAR(d3);
            d3b = part->voice;
            voices = sound_data.voices_to;
            DOUBLE_SIGNED(d3);
            offset = FIELD_AT(u16, voices, offset, 2);
            if ((s16)offset < 0) {
                return;
            }
            a1 += d3;
            if ((s8)*a1 < 0) {
                FAR;
                if (*((u16 *)a1)++ != VOICE_FM << 8) {
                    goto set;
                }
            }
            depth = a1[1];
            more = depth;
            depth &= 0xE0;
            if (depth <= value) {
                value = depth;
            }
            more &= 7;
            more <<= 5;
            ADD_AND_BRANCH(value, more, "jcc", set);
            LOW_BYTE(d0) = 0xE0;
        set:
            depth = SECOND_BYTE(part->lfo);
            depth &= 0xE0;
            if (depth == value) {
                return;
            }
            SECOND_BYTE(part->lfo) &= 31;
            SECOND_BYTE(part->lfo) |= value;
            notes_lfo_set();
        }
        part++;
    } while (--count != -1);
}

void controller_level_depth(void)
{
    register Part *part A0;
    register u8 value D0, channel D5;
    register u8 depth D3;
    register s16 count D7;

    value >>= 4;
    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        if (part->flags && channel == part->channel) {
            depth = SECOND_BYTE(part->lfo);
            depth &= 7;
            if (depth == value) {
                return;
            }
            SECOND_BYTE(part->lfo) &= ~7;
            SECOND_BYTE(part->lfo) |= value;
            notes_lfo_set();
        }
        part++;
    } while (--count != -1);
}

/* Writes the value to the slots of the part. */
void notes_lfo_set(void)
{
    register Note *note A4;

    d1 = (u32)a0;
    d1 -= (u32)CHIP_1->parts;
    d1w >>= 5;
    note = ram_1.notes;
    d6 = NOTES - 1;
    notes_lfo_set_chip();
    note = ram_2.notes;
    d6 = NOTES - 1;
    FALL_INTO(notes_lfo_set_chip);
}

void notes_lfo_set_chip(void)
{
    register Part *part A0;
    register Note *note A4;
    register Slot *slot A5;
    register u8 number D1;
    register u16 lfo D3;
    register s16 count D6;

    do {
        if (number == note->part) {
            slot = note->slot;
            lfo = part->lfo;
            lfo &= 0x7FFF;
            slot->lfo = lfo;
        }
        note++;
    } while (--count != -1);
}
