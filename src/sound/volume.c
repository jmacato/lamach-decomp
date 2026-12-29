#include "sound_driver.h"

/* Command 01: channel 0 sets the volume of the song, the others set the master volume. */
void command_volume(void)
{
    if (d5b != 0) {
        master_volume = d0b;
        d0b = song_volume_unscaled;
    } else {
        d0b <<= 1;
        if (d0b != 0) {
            d0b += 1;
        }
    }
    volume_scale();
    FALL_INTO(song_volume_set);
}

void song_volume_set(void)
{
    register Part *part A1;
    register u8 volume D0;
    register u16 level D1;
    register s16 count D7;

    song_volume = volume;
    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        if (part->flags && !(part->flags & PART_EFFECT)) {
            LOAD_BYTE(d1, part->volume);
            d1 = (u32)level * d0w;
            level >>= 8;
            if (level != 0) {
                d1b += 1;
            }
            part->level = d1b;
            a4 = (u8 *)ram_1.notes;
            d6 = NOTES - 1;
            notes_volume_set();
            a4 = (u8 *)ram_2.notes;
            d6 = NOTES - 1;
            notes_volume_set();
        }
        part++;
    } while (--count != -1);
}

/* Gives the notes of a part the new level. */
void notes_volume_set(void)
{
    register Note *note A4;
    register Part *part A1;
    register Slot *slot A5;
    register u8 channel D4;
    register u16 level D5;
    register s16 count D6;

    do {
        if (note->flags) {
            channel = part->channel;
            if (channel == note->channel) {
                d4 = 0;
                CLEAR(d5);
                d4b = note->level;
                d5b = part->level;
                d5 = (u32)level * d4w;
                slot = note->slot;
                level >>= 8;
                if (level != 0) {
                    d5b = ~d5b;
                    d5b >>= 1;
                } else {
                    d5 = 0xFFFFFFFF;
                }
                slot->attenuation = d5b;
            }
        }
        note++;
    } while (--count != -1);
}

/* Multiplies the volume of the song with the master volume. 64 is the normal one. */
void volume_scale(void)
{
    register u16 volume D0;
    register u16 over D7;

    song_volume_unscaled = d0b;
    d7 = master_volume;
    d7w <<= 2;
    d0 = (u32)volume * d7w;
    d0 >>= 8;
    over = volume;
    over &= 0xFF00;
    if (over != 0) {
        LOW_BYTE(d0) = 0xFF;
    }
}

void command_fade_out(void)
{
    register u8 value D0;

    if (fade_out_ticks != 0 || fade_in_ticks != 0) {
        return;
    }
    fade_out_ticks = value;
    fade_count = value;
    value = song_volume;
    fade_target = value;
    value >>= 1;
    fade_volume = value;
}

void command_fade_in(void)
{
    register u8 value D0;

    if (fade_out_ticks != 0 || fade_in_ticks != 0) {
        return;
    }
    fade_in_ticks = value;
    fade_count = value;
    value = song_volume;
    value >>= 1;
    fade_target = value;
    fade_volume = 0;
    unused_0EF3 = 0;
}

/* The fades put volume commands into the queue. At the end of a fade out, the song stops. */
void song_fade_out(void)
{
    register Player *player A2;
    register u8 volume D0;

    CHANGE(fade_count, -= 1);
    if (fade_count != 0) {
        return;
    }
    fade_count = fade_out_ticks;
    volume = fade_volume;
    volume -= 4;
    if ((s8)volume >= 0) {
        fade_volume = volume;
        d1 = MESSAGE_VOLUME;
        d0w <<= 8;
        HIDE_DATA(d1);
        d1w |= d0w;
        JUMP(queue_put);
    }
    d1 = MESSAGE_STOP_SONG;
    queue_put();
    song_volume = fade_target;
    player->flags = 0;
    fade_out_ticks = 0;
}

void song_fade_in(void)
{
    register u8 volume D0;

    CHANGE(fade_count, -= 1);
    if (fade_count != 0) {
        return;
    }
    fade_count = fade_in_ticks;
    volume = fade_volume;
    volume += 4;
    if (volume < fade_target) {
        fade_volume = volume;
        d1 = MESSAGE_VOLUME;
        d0w <<= 8;
        HIDE_DATA(d1);
        d1w |= d0w;
        JUMP(queue_put);
    }
    fade_in_ticks = 0;
    d1 = MESSAGE_VOLUME;
    HIDE_DATA(d1);
    volume = fade_target;
    d0w <<= 8;
    d1w |= d0w;
    JUMP(queue_put);
}
