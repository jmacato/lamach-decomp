#include "sound_driver.h"

/* Counts the time of the notes, and moves the FM sounds. */
INTERRUPT void note_interrupt(void)
{
    register Note *note A4;
    register u8 state D7;

    PUSH("%d2/%d6-%d7/%a1/%a4");
    chip_saved = chip;
    chip_1.timers[1] = NOTE_TIMER;
    chip_1.interrupts_clear = TIMER_B;
    state = busy;
    state &= BUSY_NOTES | BUSY_NOTE_TIMER;
    if (state == 0) {
        busy |= BUSY_NOTE_TIMER;
        position_wait = 0;
        note = ram_1.notes;
        d7 = NOTES - 1;
        chip = CHIP_1;
        notes_tick();
        note = ram_2.notes;
        d7 = NOTES - 1;
        chip = CHIP_2;
        notes_tick();
        busy &= ~BUSY_NOTE_TIMER;
    }
    chip = chip_saved;
    POP("%d2/%d6-%d7/%a1/%a4");
}

/* Counts the time of each note and frees the note at 0. Then moves the FM steps: ticks (0), step (1), time (2) and next step (3). */
void notes_tick(void)
{
    register Note *note A4;
    register u16 offset D6;
    register u8 step D2;
    register s16 count D7;

    do {
        if (note->flags & NOTE_COUNTS) {
            CHANGE(note->ticks, -= 1);
            if (note->ticks == 0) {
                note_free();
            }
        }
        if ((s8)note->flags < 0) {
            LOAD_WORD(d6, LOW_HALF(note->slot));
            offset >>= 3;
            a1 = (u8 *)ram_1.fm_steps;
            OF_CHIP(a1);
            CHANGE(AT(u8, a1, offset), -= 1);
            if (AT(u8, a1, offset) == 0) {
                step = FIELD_AT(u8, a1, offset, 2);
                if (step == 0) {
                    CLEAR_FLAG(note->flags, NOTE_STEPS);
                    goto next;
                }
                AT(u8, a1, offset) = step;
                step = FIELD_AT(u8, a1, offset, 3);
                if (step != 0) {
                    FIELD_AT(u8, a1, offset, 1) = step;
                    FIELD_AT(u8, a1, offset, 2) = 0;
                    goto change;
                }
                NEGATE(FIELD_AT(u8, a1, offset, 1));
            }
            step = FIELD_AT(u8, a1, offset, 1);
        change:
            d2w = (s8)step;
            d6b >>= 1;
            a1 = (u8 *)chip_1.stack;
            OF_CHIP(a1);
            CHANGE(AT(u16, a1, offset), += d2w);
        }
    next:
        note++;
    } while (--count != -1);
}

/* Stops a note. The notes that started after it move up in the order. */
void note_free(void)
{
    register Note *note A4;
    register Slot *slot A1;
    register ChipRam *ram A1;
    register u8 *others A1;
    register u8 order D2;
    register s16 count D6;

    slot = note->slot;
    slot->envelope_end = 31;
    FIRST_BYTE(slot->start) = KEYS_CHANGE;
    ram = chip;
    if (note->flags & NOTE_STREAM) {
        STREAM_STOP(note);
        d2b = note->buffer;
        d6 = ~1;
        HIDE_DATA(d2);
        HIDE_DATA(d6);
        ROTATE_LEFT(d6, d2);
        ram->used_buffers &= d6;
    }
    d6b = note->flags;
    AS(u16, note->flags) = 0x00FF;
    AS(u32, note->release) = 0;
    note->priority = 0;
    note->group = 0;
    order = note->order;
    if ((s8)order >= 0) {
        note->order = 0;
        ram->song_notes -= 1;
        if (d6 & NOTE_STREAM) {
            ram->song_streams -= 1;
        }
        ADD_LONG(others, &CHIP_1->notes[0].order);
        d6 = NOTES - 1;
        do {
            if ((s8)*others >= 0 && order < *others) {
                *others -= 1;
            }
            others += sizeof(Note);
        } while (--count != -1);
        return;
    }
    ram->effect_notes -= 1;
    if (d6 & NOTE_STREAM) {
        ram->effect_streams -= 1;
    }
    note->order = 0;
    ADD_LONG(others, &CHIP_1->notes[0].order);
    d6 = NOTES - 1;
    do {
        if ((s8)*others < 0 && order < *others) {
            *others -= 1;
        }
        others += sizeof(Note);
    } while (--count != -1);
}

/* Takes one message from the queue. */
void event_run(void)
{
    register u8 waiting D0;
    register u8 status D0;

    waiting = queue_count;
    if (waiting >= queue_count_max) {
        queue_count_max = waiting;
    }
    queue_count -= 1;
    a3 = (u8 *)ram_1.queue;
    d0w = queue_read;
    d0 &= FULL(0x000003FF);
    a3 += d0;
    queue_read += 4;
    d0 = 0;
    status = *a3++;
    d5 = d0;
    d5b &= 15;
    status >>= 2;
    d0w &= 0x1C;
    JUMP_INTO(event_branches, d0, a1);
}

/* One branch for each kind of status, from 80 to E0. */
void event_branches(void)
{
    LONG_JUMP(event_note_off);
    LONG_JUMP(event_note_on);
    LONG_JUMP(event_command);
    LONG_JUMP(event_controller);
    LONG_JUMP(event_program);
    LONG_BRANCH(none);
    LONG_JUMP(event_bend);
none:
    ;
}

void event_note_on(void)
{
    register Part *part A0;
    register s16 count D7;

    d3 = 0;
    d3b = *a3++;
    AS(u16, key_high) = d3w;
    velocity = *a3++;
    key_high = *a3;
    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        if (part->flags && d5b == part->channel) {
            PUSH("%d5/%d7");
            busy |= BUSY_NOTES;
            chip = CHIP_1;
            if (part->flags & PART_CHIP_2) {
                chip = CHIP_2;
            }
            note_start();
            busy &= ~BUSY_NOTES;
            POP("%d5/%d7");
        }
        part++;
    } while (--count != -1);
    AS(u8, chip_1) |= KEYS_CHANGE;
    AS(u8, chip_2) |= KEYS_CHANGE;
}

/* Finds the sound for the key: a tone of a kit, or a layer. Then the note gets a slot of the chip. */
void note_start(void)
{
    register ChipRam *ram A3;
    register Part *part A0;
    register List *voices A2, *curves A1;
    register Tone *tone A2;
    register Layer *layer A2;
    register Note *note A4, *oldest A1;
    register u16 key D3;
    register u8 low_key D3;
    register u8 group D0;
    register u8 priority D0, order D1, left D2;
    register u8 streams D0;
    register s16 count D7;

    if (velocity == 0) {
        JUMP(note_off_key);
    }
    ram = chip;
    d3 = key_low;
    d4 = key_high;
    d0 = 0;
    CLEAR(d1);
    d0b = velocity;
    curves = sound_data.curves;
    d1b = part->curve;
    d1w <<= 1;
    d1w = FIELD_AT(u16, curves, d1w, 2);
    a1 += d1;
    velocity_level = AT(u8, a1, d0w);
    d0b = part->voice;
    voices = sound_data.voices_to;
    DOUBLE_SIGNED(d0);
    d0w = FIELD_AT(u16, voices, d0w, 2);
    if ((s16)d0w < 0) {
        JUMP(note_exit);
    }
    a2 += d0;
    if (*a2 != VOICE_KIT) {
        goto layers;
    }
    if (a2[1] != 0) {
        d0 = 0;
        SKIP((u16 *)a2);
        d4w <<= 7;
        key += d4w;
        if ((s16)key > *((s16 *)a2)++) {
            JUMP(note_exit);
        }
        d3 = (u32)key * sizeof(Tone);
        WALL(1);
    } else {
        d0 = 0;
        SKIP((u16 *)a2);
        d0b = *a2++;
        if ((s8)d0b > (s8)low_key) {
            JUMP(note_exit);
        }
        if (low_key >= *a2++) {
            JUMP(note_exit);
        }
        low_key -= d0b;
        d3 = (u32)key * sizeof(Tone);
    }
    a2 += d3;
    layer_now = (Layer *)a2;
    d1 = (u32)a2;
    part->layer = d1w;
    d1w = tone->sample;
    if ((s16)d1w < 0) {
        JUMP(note_exit);
    }
    sample_find();

    /* A new tone can stop a tone of the same group, or the old tone goes on. */
    group = tone->group;
    if (group == 0) {
        goto no_group;
    }
    if ((s8)group < 0) {
        group &= 127;
        note = ram_1.notes;
        OF_CHIP(note);
        d7 = NOTES - 1;
    next_same:
        if (d5b == note->channel && group == note->group) {
            SEPARATE;
            FAR;
            JUMP(note_exit);
        }
        note++;
        if (--count != -1) {
            goto next_same;
        }
        goto no_group;
    }
    if (group != 127) {
        note = ram_1.notes;
        OF_CHIP(note);
        d7 = NOTES - 1;
    next_old:
        if (d5b == note->channel && group == note->group) {
        replace:
            note_free();
            JUMP(note_set);
        }
        note++;
        if (--count != -1) {
            goto next_old;
        }
        goto no_group;
    }
    note = ram_1.notes;
    OF_CHIP(note);
    d2w = AS(u16, key_high);
    d7 = NOTES - 1;
next_key:
    if (d5b == note->channel && group == note->group && d2w == note->key) {
        note_free();
        JUMP(note_set);
    }
    note++;
    if (--count != -1) {
        goto next_key;
    }

no_group:
    if (!(part->flags & PART_EFFECT)) {
        FAR;
        JUMP(note_begin);
    }
    d3b = sample_place;
    if ((s8)d3b >= 0) {
        streams = ram->effect_streams;
        if ((s8)streams >= (s8)sound_data.max_effect_streams) {
            goto full;
        }
        streams += ram->song_streams;
        FAR;
        if ((s8)streams >= (s8)sound_data.max_stream_notes) {
            note_take_stream();
            JUMP(note_set);
        }
        d3b |= 0x80;
    }
    d0b = sound_data.max_effect_notes;
    if ((s8)d0b > (s8)ram->effect_notes) {
        JUMP(note_begin);
    }

full:
    /* Too many effects: the oldest one with the largest priority value stops. */
    note = ram_1.notes;
    OF_CHIP(note);
    d0 = 0;
    order = sound_data.max_effect_notes;
    d2 = d1;
    order |= ORDER_EFFECT;
    d7 = NOTES - 1;
    if ((s8)d3b >= 0) {
        left = sound_data.max_effect_streams;
    }
next_effect:
        if ((s8)note->order >= 0) {
            goto next;
        }
        if ((s8)d3b >= 0 && !(note->flags & NOTE_STREAM)) {
            goto next;
        }
        if ((s8)priority <= (s8)note->priority) {
            if (priority != note->priority) {
                priority = note->priority;
                order = note->order;
                oldest = note;
                WALL(3);
            } else if ((s8)order >= (s8)note->order) {
                order = note->order;
                oldest = note;
            }
        }
        left -= 1;
        if (left == 0) {
            if (priority < tone->priority) {
                JUMP(note_exit);
            }
            WALL(2);
            goto stop_oldest;
        }
    next:
        note++;
    if (--count != -1) {
        goto next_effect;
    }
    JUMP(note_exit);
stop_oldest:
    note = oldest;
    goto replace;

layers:
    low_key += part->transpose;
    if ((s8)low_key < 0) {
        JUMP(note_exit);
    }
    d7 = 127;
    d1 = 0;
    LOW_BYTE(d1) = LAYER_SIZE;
    if ((s8)*a2 < 0) {
        SKIP((u16 *)a2);
        LOW_BYTE(d1) = FM_LAYER_SIZE;
    }
    do {
        if (low_key <= layer->top_key) {
            goto found;
        }
        a2 += d1;
    } while (--count != -1);
    JUMP(plain_exit);
found:
    layer_now = layer;
    d1 = (u32)a2;
    part->layer = d1w;
    low_key += layer->shift;
    a1 = (u8 *)key_pitch;
    note_pitch = AT(u8, a1, key);
    d1w = layer->sample;
    sample_find();
    FAR;
    JUMP(note_begin);
}

void note_begin(void)
{
    note_find_free();
    d4 = (u32)a4;
    if (d4 == 0) {
        JUMP(note_exit);
    }
    FALL_INTO(note_set);
}

/* Writes the registers of the slot: pan, sends, level, pitch and envelope. */
void note_set(void)
{
    register ChipRam *ram A3;
    register Part *part A0;
    register Note *note A4;
    register Slot *slot A5;
    register Tone *tone A2;
    register Layer *layer A2, *now A1;
    register u8 pitch D2;
    register u16 speed D2;
    register u8 level D6;
    register u16 octave D0;
    register u8 time D0;
    register u8 step D5, next_step D6;
    register u16 offset D1;

    ram = chip;
    d4 = 0;
    slot = note->slot;
    if (LONG(part->flags & PART_KIT)) {
        note->priority = tone->priority;
        d0b = tone->group;
        d0b &= 127;
        note->group = d0b;
        note->fine = tone->fine;
        d0b = tone->pan;
        if ((s8)tone->send < 0) {
            d0b = part->pan;
        }
        note_direct_set();
        d0b = tone->send;
        d3b = d0b;
        d3b &= 127;
        if (d3b == 0) {
            d0b = part->send;
        }
        d0b &= 127;
        slot->send = d0b;
        pitch = tone->pitch;
        SET_FLAG(note->flags, NOTE_ONE_SHOT);
        if (part->flags & PART_EFFECT) {
            note->order = ram->effect_notes;
            note->order |= ORDER_EFFECT;
            ram->effect_notes += 1;
            SET_FLAG(note->flags, NOTE_EFFECT);
            if (sample_place >= 0) {
                ram->effect_streams += 1;
            }
            goto counted;
        }
    } else {
        pitch = note_pitch;
        note->priority = 0;
        note->fine = layer->fine;
        d0b = part->pan;
        note_direct_set();
        slot->send = part->send;
    }
    note->order = ram->song_notes;
    ram->song_notes += 1;
    if (sample_place >= 0) {
        ram->song_streams += 1;
    }

counted:
    note->key = AS(u16, key_high);
    note->pitch = pitch;
    note->channel = part->channel;
    note->part_fine = part->fine;
    d0 = 0;
    CLEAR(d6);
    d0b = velocity_level;
    note->level = d0b;
    level = part->level;
    d6 = (u32)d6w * d0w;
    d6w >>= 8;
    if (d6w != 0) {
        level = ~level;
        level >>= 1;
    } else {
        d6 = 0xFFFFFFFF;
    }
    if (mono) {
        ADD_AND_BRANCH(level, pan_attenuation, "jcs", silent);
        ADD_AND_BRANCH(level, 3, "jcc", heard);
    silent:
        d6 = 0xFFFFFFFF;
    }
heard:
    slot->attenuation = level;

    a1 = (u8 *)ram_1.bends;
    d5w <<= 1;
    d5w = AT(u16, a1, d5w);
    note_pitch_set();
    d6 = (s16)d6w;
    d6 <<= 5;
    d6 = d6 << 16 | d6 >> 16;
    d0b = pitch;
    octave &= 0xF0;
    octave >>= 4;
    octave += d6w;
    if (octave == 0) {
        goto shift;
    }
    if (octave >= 8) {
    shift:
        a1 = (u8 *)pitch_speed;
        speed = AT(u16, a1, d5w);
        LOW_BYTE(d3) = 16;
        d3b -= d0b;
        d3b &= 15;
        asm("lsrw %1,%0" : "=d"(speed) : "d"(d3), "0"(speed));
    } else {
        speed = 0x7FFF;
    }

    slot->lfo = part->lfo;
    now = layer_now;
    AS(u32, slot->envelope) = AS(u32, now->envelope[0]);
    d5b = SECOND_BYTE(now->envelope[1]);
    d5w &= 31;
    d5w <<= 1;
    LONG_ADDRESS(a2, release_times);
    note->release = AT(u16, a2, d5w);
    if (part->flags & PART_FM) {
        slot->stack_off = STACK_OFF;
        FIRST_BYTE(slot->modulation) = now->depth;
        d1 = (u32)slot;
        d1w >>= 4;
        d1w += OFFSET_OF(SoundChip, stack);
        a3 = (u8 *)d1;
        AS(u16, *a3) = now->inputs[0];
        AS(u16, a3[64]) = now->inputs[1];
        time = now->step_time;
        if (time != 0) {
            SET_FLAG(note->flags, NOTE_STEPS);
            step = now->step;
            next_step = now->next_step;
            offset = (u16)(u32)slot;
            offset >>= 3;
            a1 = (u8 *)ram_1.fm_steps;
            OF_CHIP(a1);
            AT(u8, a1, offset) = time;
            FIELD_AT(u8, a1, offset, 1) = step;
            FIELD_AT(u8, a1, offset, 3) = next_step;
            if (next_step != 0) {
                if (next_step == FM_STOP) {
                    d0w = 0;
                }
            }
            FIELD_AT(u8, a1, offset, 2) = time;
        }
    } else {
        slot->modulation = 0;
    }
    a2 = (u8 *)sample_now;
    FALL_INTO(sample_start);
}

/* Direct level and pan from d0. The levels are from 0 to 7. */
void note_direct_set(void)
{
    register Slot *slot A5;
    register u8 direct D0, pan D3;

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
    if (mono) {
        pan_attenuation = direct;
        pan_attenuation &= 15;
        direct &= 0xE0;
    }
    slot->direct = direct;
}

/* Looks for a free note. The search starts after the last one. */
void note_find_free(void)
{
    register ChipRam *ram A3;
    register Note *note A4;
    register u8 used D0;
    register u16 place D0;
    register s16 count D7;

    if (sample_place >= 0) {
        used = ram->effect_streams;
        used += ram->song_streams;
        if ((s8)used >= (s8)sound_data.max_stream_notes) {
            FAR;
            JUMP(note_take_stream);
        }
    }
    used = ram->song_notes;
    used += ram->effect_notes;
    if (used == NOTES) {
        JUMP(note_take);
    }
    note = ram->next_note;
    d7 = NOTES - 1;
    do {
        place = (u16)(u32)note;
        if (place == (u16)(u32)CHIP_1->queue) {
            note = ram_1.notes;
            OF_CHIP(note);
        }
        if (note->flags == 0) {
            goto found;
        }
        note++;
    } while (--count != -1);
    JUMP(plain_exit);
found:
    d0 = (u32)note;
    d0w += sizeof(Note);
    ram->next_note = (Note *)d0;
}

void note_take_stream(void)
{
    d0 = 0;
    FALL_INTO(note_take);
}

/* Stops the oldest note of a song that is already released, or the oldest one. If there is none, `note` is 0. With d0 = 0, only notes with a sample from the ROM. */
void note_take(void)
{
    register Note *note A4, *oldest A1, *released A3;
    register u8 order D1, released_order D6;
    register s16 count D7;

    note = ram_1.notes;
    OF_CHIP(note);
    d7 = 0;
    HIDE_DATA(d7);
    a1 = (u8 *)d7;
    d7 = NOTES - 1;
    d6 = NOTES;
    d1 = d6;
    do {
        if (note->flags == 0) {
            goto next;
        }
        if (d0b == 0 && sample_place >= 0 && !(note->flags & NOTE_STREAM)) {
            goto next;
        }
        if (order >= note->order) {
            order = note->order;
            oldest = note;
        }
        if (note->flags & NOTE_RELEASED && released_order >= note->order) {
            released_order = note->order;
            released = note;
        }
    next:
        note++;
    } while (--count != -1);
    note = released;
    if (released_order == NOTES) {
        d7w = (u16)(u32)oldest;
        if (d7w == 0) {
            note = oldest;
            RETURN;
        }
        note = oldest;
    }
    note_free();
}

void event_note_off(void)
{
    register Part *part A0;
    register s16 count D6;

    part = ram_1.parts;
    d6 = PARTS - 1;
    do {
        if (part->flags && d5b == part->channel) {
            busy |= BUSY_NOTES;
            chip = CHIP_1;
            if (part->flags & PART_CHIP_2) {
                chip = CHIP_2;
            }
            PUSH("%a3");
            note_off();
            POP("%a3");
            busy &= ~BUSY_NOTES;
        }
        part++;
    } while (--count != -1);
}

void note_off(void)
{
    d3 = 0;
    d3b = *a3++;
    SKIP(a3);
    FALL_INTO(note_off_key);
}

/* Releases the notes that play this key and are not released. A tone without a loop plays to its end. */
void note_off_key(void)
{
    register Note *note A4;
    register u8 flags D0;
    register s16 count D7;

    d0 = *a3;
    d0w <<= 8;
    d3w |= d0w;
    note = ram_1.notes;
    OF_CHIP(note);
    d7 = NOTES - 1;
    do {
        flags = note->flags;
        flags &= NOTE_PLAYS | NOTE_RELEASED | NOTE_ONE_SHOT | NOTE_HELD;
        flags ^= NOTE_PLAYS;
        if (flags == 0 && d3w == note->key && d5b == note->channel) {
            note_release();
        }
        note++;
    } while (--count != -1);
}

/* While the pedal is down, the note goes on. */
void note_release(void)
{
    register Part *part A0;
    register Note *note A4;
    register Slot *slot A5;
    register u16 time D0;

    if (part->flags & PART_PEDAL) {
        SET_FLAG(note->flags, NOTE_HELD);
        RETURN;
    }
    slot = note->slot;
    FIRST_BYTE(slot->start) = KEYS_CHANGE;
    SET_FLAG(note->flags, NOTE_COUNTS);
    SET_FLAG(note->flags, NOTE_RELEASED);
    time = note->release;
    if (time != 0) {
        if (note->ticks == 0 || time < note->ticks) {
            note->ticks = time;
        }
        RETURN;
    }
    AS(u32, note->release) = FULL(0x00000001);
}

/* The bend is a number of semitones (upper byte) and 1/16 semitones (lower byte). */
void event_bend(void)
{
    register Part *part A0;
    register u8 low D2;
    register u16 value D2, high D0, up D1;
    register s16 count D7;

    part = ram_1.parts;
    d7 = PARTS - 1;
next_part:
    if (part->flags && d5b == part->channel) {
        WALL(4);
        goto found;
    }
    part++;
    if (--count != -1) {
        goto next_part;
    }
    RETURN;

found:
    d0 = 0;
    CLEAR(d2);
    low = *a3++;
    d0b = *a3;
    high <<= 7;
    value |= high;
    value >>= 5;
    d1 = d2;
    up &= 0x100;
    if (up == 0) {
        low = -low;
        if (low == 0) {
            low -= 1;
        }
    }
    d0 = 0;
    d0b = part->bend;
    if (d0b == 0) {
        FAR;
        JUMP(bend_exit);
    }
    value &= 0xFF;
    d0 = (u32)high * value;
    high >>= 8;
    low = d0b;
    high &= 0xF0;
    d0b >>= 4;
    if (up == 0) {
        d0b = -d0b;
    }
    high <<= 8;
    value &= 15;
    if (up == 0) {
        low = -low;
    }
    value |= high;
    bend = value;
    d1 = part->channel;
    d1b <<= 1;
    a4 = (u8 *)ram_1.bends;
    AT(u16, a4, up) = value;
    up >>= 1;
    a4 = (u8 *)ram_1.notes;
    chip = CHIP_1;
    d7 = NOTES - 1;
    notes_bend();
    a4 = (u8 *)ram_2.notes;
    chip = CHIP_2;
    d7 = NOTES - 1;
    FALL_INTO(notes_bend);
}

void notes_bend(void)
{
    register Note *note A4;
    register s16 count D7;

    do {
        if (d1b == note->channel && note->flags) {
            note_bend();
        }
        note++;
    } while (--count != -1);
    FALL_INTO(bend_exit);
}

void bend_exit(void)
{
}

void note_bend(void)
{
    register Note *note A4;

    d5w = bend;
    d2b = note->pitch;
    FALL_INTO(note_pitch_set);
}

/* The pitch d2 (octave and semitone) with the bend d5. An octave has 192 steps. */
void note_pitch_set(void)
{
    register Note *note A4;
    register Slot *slot A5;
    register u16 semitones D4, octave D4;
    register u8 fine D3;
    register u16 step D0;

    semitones = d5w;
    semitones &= 0xFF00;
    semitones >>= 8;
    d5w &= 0xFF;
    fine = note->fine;
    fine += note->part_fine;
    fine += d5b;
    d3w = (s8)fine;
    HIDE_DATA(d3);
    d3 = (s16)d3w;
    d3 <<= 1;
    d0b = d2b;
    d0w &= 15;
    d0b += d4b;
    d0w = (s8)d0b;
    d0 = (s16)d0w;
    d4 = 0;
    d0 <<= 5;
    d0 += d3;
    if ((s32)d0 < 0) {
        step += 384;
        asm("addiw #-2048,%d4");
    } else if (d0 >= FULL(0x00000180)) {
        step -= 384;
        octave = 0x800;
    }
    d5w = step;
    d6w = octave;
    a1 = (u8 *)pitch_register;
    d3w = AT(u16, a1, step);
    d0b = d2b;
    step &= 0xF0;
    step <<= 7;
    step += octave;
    step += d3w;
    step &= 0x7BFF;
    slot = note->slot;
    slot->pitch = step;
}
