#include "sound_driver.h"

/* An event Bx: a controller with a number and a value. */
void event_controller(void)
{
    d0 = 0;
    d0b = *a3++;
    if ((s8)d0b > 80) {
        JUMP(controller_none);
    }
    d2 = d0;
    d0b = *a3;
    d2w <<= 1;
    JUMP_BY_TABLE(controllers, d2);
}

#define CONTROLLER(function) TABLE_ENTRY(controllers, function)
#define NONE CONTROLLER(controller_none)
asm(TABLE(controllers)
    /* 0 */
    NONE
    CONTROLLER(controller_pitch_depth)
    CONTROLLER(controller_level_depth)
    NONE NONE NONE NONE
    CONTROLLER(controller_volume)
    NONE NONE
    /* 10 */
    CONTROLLER(controller_pan)
    NONE NONE NONE NONE NONE NONE
    CONTROLLER(controller_transpose)
    CONTROLLER(controller_fine)
    CONTROLLER(controller_bend)
    /* 20 */
    CONTROLLER(controller_pitch_wave)
    CONTROLLER(controller_level_wave)
    NONE NONE
    CONTROLLER(controller_lfo_rate)
    CONTROLLER(controller_direct_level)
    NONE NONE NONE NONE
    /* 30 */
    NONE NONE NONE NONE NONE NONE NONE NONE NONE NONE
    /* 40 */
    NONE NONE
    CONTROLLER(controller_send_level)
    CONTROLLER(controller_send_input)
    NONE NONE NONE NONE
    CONTROLLER(controller_attack)
    CONTROLLER(controller_decay_level)
    /* 50 */
    CONTROLLER(controller_decay_1)
    CONTROLLER(controller_decay_2)
    CONTROLLER(controller_release)
    NONE
    CONTROLLER(controller_layer_fine)
    CONTROLLER(controller_curve)
    NONE NONE NONE NONE
    /* 60 */
    NONE NONE NONE NONE
    CONTROLLER(controller_pedal)
    CONTROLLER(controller_fm_input_1_low)
    CONTROLLER(controller_fm_input_1_high)
    CONTROLLER(controller_fm_input_2_low)
    CONTROLLER(controller_fm_input_2_high)
    CONTROLLER(controller_fm_depth)
    /* 70 */
    CONTROLLER(controller_fm_input_select)
    CONTROLLER(controller_fm_time_high)
    CONTROLLER(controller_fm_time_low)
    CONTROLLER(controller_fm_step_high)
    CONTROLLER(controller_fm_step_low)
    CONTROLLER(controller_fm_next_high)
    CONTROLLER(controller_fm_next_low)
    CONTROLLER(controller_fm_wave)
    NONE NONE
    /* 80 */
    CONTROLLER(controller_reset));

void controller_none(void)
{
}

void controller_transpose(void)
{
    register u8 value D0;

    value -= 64;
    LOW_WORD(d3) = OFFSET_OF(Part, transpose);
    FALL_INTO(part_value_set);
}

/* Writes a byte to all parts of the channel. */
void part_value_set(void)
{
    register Part *part A0;
    register u8 value D0, channel D5;
    register u16 offset D3;
    register s16 count D7;

    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        if (part->flags && channel == part->channel) {
            AT(u8, part, offset) = value;
        }
        part++;
    } while (--count != -1);
}

void controller_fine(void)
{
    register u8 value D0;

    value -= 64;
    LOW_WORD(d3) = OFFSET_OF(Part, fine);
    JUMP(part_value_set);
}

/* The largest bend is 12 semitones. */
void controller_bend(void)
{
    register u8 value D0;

    if ((s8)value >= LIMIT(12)) {
        d0 = 12;
    }
    value <<= 4;
    LOW_WORD(d3) = OFFSET_OF(Part, bend);
    JUMP(part_value_set);
}

void controller_direct_level(void)
{
    register Part *part A0;
    register u8 value D0, channel D5;
    register s16 count D7;

    if ((s8)value > 7) {
        d0 = 7;
    }
    value <<= 5;
    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        if (part->flags && channel == part->channel) {
            part->pan &= 31;
            part->pan |= value;
        }
        part++;
    } while (--count != -1);
}

void controller_curve(void)
{
    register List *curves A0;

    curves = sound_data.curves;
    if ((s16)d0w > (s16)LAST(curves)) {
        return;
    }
    LOW_WORD(d3) = OFFSET_OF(Part, curve);
    JUMP(part_value_set);
}

void controller_volume(void)
{
    register Part *part A0;
    register Note *note A4;
    register u8 value D0, channel D5;
    register u16 level D0;
    register s16 count D7;

    value <<= 1;
    if (value != 0) {
        value += 1;
    }
    d1 = d0;
    d3 = -1;
    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        if (part->flags && channel == part->channel) {
            d3 = (u32)part;
            d0 = d1;
            part->volume = value;
            if (value != 0) {
                d2w = 255;
                if (!(part->flags & PART_EFFECT)) {
                    d2b = song_volume;
                }
                d0 = (u32)level * d2w;
                level >>= 8;
                if (level != 0) {
                    value += 1;
                }
            }
            part->level = value;
        }
        part++;
    } while (--count != -1);
    if ((s32)d3 < 0) {
        RETURN;
    }
    a0 = (u8 *)d3;
    note = ram_1.notes;
    d7 = NOTES - 1;
    notes_level_set();
    note = ram_2.notes;
    d7 = NOTES - 1;
    FALL_INTO(notes_level_set);
}

/* The new level of the part for the notes that play. */
void notes_level_set(void)
{
    register Note *note A4;
    register Slot *slot A5;
    register u8 channel D5, level D6;
    register s16 count D7;

    do {
        if (channel == note->channel && note->flags) {
            slot = note->slot;
            d6 = 0;
            level = note->level;
            d6 = (u32)d6w * d0w;
            if (d6 != 0) {
                d6w >>= 8;
                level = ~level;
                level >>= 1;
            } else {
                d6 = 0xFFFFFFFF;
            }
            slot->attenuation = level;
        }
        note++;
    } while (--count != -1);
}

void controller_pan(void)
{
    register Part *part A0;
    register Note *note A4;
    register u8 value D0, channel D5;
    register s16 count D7;

    if (mono) {
        goto exit;
    }
    pan_convert();
    d3 = -1;
    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        if (part->flags && channel == part->channel) {
            d3 = (u32)part;
            part->pan &= ~31;
            part->pan |= value;
        }
        part++;
    } while (--count != -1);
    if (pan_notes < 0 && (s32)d3 >= 0) {
        goto set;
    }
exit:
    RETURN;

set:
    a0 = (u8 *)d3;
    d3 -= (u32)CHIP_1->parts;
    d3w >>= 5;
    note = ram_1.notes;
    d7 = NOTES - 1;
    notes_pan_set();
    note = ram_2.notes;
    d7 = NOTES - 1;
    FALL_INTO(notes_pan_set);
}

/* The new pan of the part for the notes that play. */
void notes_pan_set(void)
{
    register Part *part A0;
    register Note *note A4;
    register Slot *slot A5;
    register u8 direct D0, pan D1, number D3;
    register s16 count D7;

    do {
        if (number == note->part) {
            slot = note->slot;
            direct = part->pan;
            pan = direct;
            direct &= 0xE0;
            direct >>= 5;
            direct += direct_change;
            if ((s8)direct < 0) {
                direct = 0;
            } else if ((s8)direct > 7) {
                d0 = 7;
            }
            direct <<= 5;
            pan &= 31;
            direct |= pan;
            slot->direct = direct;
        }
        note++;
    } while (--count != -1);
}

/* From 0 (left) to 127 (right), to the pan of the chip: bit 4 is the side, bits 0 to 3 make the other side quieter. */
void pan_convert(void)
{
    register u8 value D0;

    value >>= 2;
    if (value < 16) {
        value = -value;
        value -= 1;
        value &= 31;
        RETURN;
    }
    value &= 15;
}

void controller_send_level(void)
{
    register Part *part A0;
    register u8 value D0, channel D5;
    register s16 count D7;

    if ((s8)value > 7) {
        d0 = 7;
    }
    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        if (part->flags && channel == part->channel) {
            part->send &= 0x78;
            part->send |= value;
        }
        part++;
    } while (--count != -1);
}

void controller_send_input(void)
{
    register Part *part A0;
    register u8 value D0, channel D5;
    register s16 count D7;

    value <<= 3;
    value &= 0x78;
    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        if (part->flags && channel == part->channel) {
            part->send &= 7;
            part->send |= value;
        }
        part++;
    } while (--count != -1);
}

void controller_pedal(void)
{
    register Part *part A0;
    register Note *note A4;
    register u8 value D0, channel D5;
    register s16 count D7;

    busy |= BUSY_NOTES;
    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        if (part->flags && channel == part->channel) {
            if (value != sound_data.pedal_up) {
                SET_FLAG(part->flags, PART_PEDAL);
            } else {
                CLEAR_FLAG(part->flags, PART_PEDAL);
            }
        }
        part++;
    } while (--count != -1);
    note = ram_1.notes;
    d7 = NOTES - 1;
    pedal_notes_release();
    note = ram_2.notes;
    d7 = NOTES - 1;
    FALL_INTO(pedal_notes_release);
}

/* Releases the notes that only the pedal held. */
void pedal_notes_release(void)
{
    register Note *note A4;
    register Slot *slot A5;
    register u8 channel D5;
    register u16 time D0;
    register s16 count D7;

    do {
        if (LONG(channel == note->channel)) {
            if (note->flags & NOTE_HELD) {
                slot = note->slot;
                FIRST_BYTE(slot->start) = KEYS_CHANGE;
                time = note->release;
                if (time != 0) {
                    if (note->ticks == 0 || time < note->ticks) {
                        note->ticks = time;
                    }
                } else {
                    AS(u32, note->release) = FULL(0x00000001);
                }
                SET_FLAG(note->flags, NOTE_COUNTS);
                SET_FLAG(note->flags, NOTE_RELEASED);
            }
        }
        note++;
    } while (--count != -1);
    busy &= ~BUSY_NOTES;
}

/* Stops the notes of the channel, and sets pedal, bend and LFO back. */
void controller_reset(void)
{
    register Part *part A0;
    register Note *note A4;
    register u8 channel D5;
    register u16 offset D5;
    register s16 count D7;

    busy |= BUSY_NOTES;
    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        if (part->flags && channel == part->channel) {
            part->flags &= ~PART_PEDAL;
            part->lfo &= LFO_RATE_AND_WAVES;
        }
        part++;
    } while (--count != -1);
    a2 = (u8 *)ram_1.bends;
    offset <<= 1;
    AT(u16, a2, offset) = 0;
    offset >>= 1;
    note = ram_1.notes;
    chip = CHIP_1;
    d7 = NOTES - 1;
    channel_notes_free();
    note = ram_2.notes;
    chip = CHIP_2;
    d7 = NOTES - 1;
    FALL_INTO(channel_notes_free);
}

void channel_notes_free(void)
{
    register Note *note A4;
    register u8 channel D5;
    register s16 count D7;

    do {
        if (note->flags && channel == note->channel) {
            note_free();
        }
        note++;
    } while (--count != -1);
    busy &= ~BUSY_NOTES;
}

/* An event Cx: a new voice for the parts of the channel. */
void event_program(void)
{
    register Part *part A0;
    register List *voices A1;
    register u8 channel D5;
    register u16 offset D0;
    register u8 lfo D0;
    register s16 count D7;

    d0b = *a3;
    d1 = d0;
    voices = sound_data.voices_to;
    if ((s16)d0w > (s16)LAST(voices)) {
        return;
    }
    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        if (part->flags && channel == part->channel) {
            voices = sound_data.voices_to;
            d0 = d1;
            part->flags &= ~PART_KINDS;
            DOUBLE_SIGNED(d0);
            offset = FIELD_AT(u16, voices, offset, 2);
            if ((s16)offset < 0) {
                goto layers;
            }
            a1 += d0;
            if (*a1 == VOICE_KIT) {
                SET_FLAG(part->flags, PART_KIT);
                part->lfo &= LFO_RATE_AND_WAVES;
                FIRST_BYTE(part->lfo) |= LFO_RESET;
            } else {
                if (*a1 == VOICE_FM) {
                    SET_FLAG(part->flags, PART_FM);
                    SKIP((u16 *)a1);
                }
            layers:
                part->lfo &= LFO_RATE_AND_WAVES;
                lfo = a1[1];
                if (lfo & LAYER_LFO_RESET) {
                    FIRST_BYTE(part->lfo) |= LFO_RESET;
                }
                lfo <<= 5;
                SECOND_BYTE(part->lfo) |= lfo;
            }
            part->voice = d1b;
        }
        part++;
    } while (--count != -1);
}
