#include "sound_driver.h"

/* A song has a setup: volume, DSP programs, RAM sets and parts. The parts of the effects stay. */
void setup_select(void)
{
    register List *setups A0;
    register Setup *setup A0;
    register u16 number D0;
    register u8 *from A0;
    register Part *part A3, *change A2;
    register u32 *place A3;
    register s16 count D6, parts D7;
    register s16 bytes D1;
    register u16 level D2;

    setups = sound_data.setups;
    if ((s16)number > (s16)LAST(setups)) {
        return;
    }
    number <<= 1;
    number = FIELD_AT(u16, setups, number, 4);
    a0 += d0;
    d0 = 0;
    d0b = *a0;
    if ((s8)d0b >= 0) {
        d0b <<= 1;
        d0b += 1;
        volume_scale();
        song_volume = d0b;
    }

    CLEAR(d0);
    d3 = 0;
    d0b = setup->program;
    d3b = setup->mixer;
    if ((s8)d3b >= 0) {
        PUSH("%a0");
        chip = CHIP_1;
        program_select();
        d0 = d3;
        mixer_set();
        POP("%a0");
    }
    CLEAR(d0);
    d3 = 0;
    d0b = setup->program_2;
    d3b = setup->mixer_2;
    if ((s8)d3b >= 0) {
        PUSH("%a0");
        chip = CHIP_2;
        program_select();
        d0 = d3;
        mixer_set();
        POP("%a0");
        LONG_BRANCH(ram_sets);
    }
ram_sets:
    d0 = 0;
    d0b = setup->ram_set;
    if ((s8)d0b >= 0) {
        PUSH("%a0");
        chip = CHIP_1;
        ram_set_load();
        POP("%a0");
    }
    d0 = 0;
    d0b = setup->ram_set_2;
    if ((s8)d0b >= 0) {
        PUSH("%a0");
        chip = CHIP_2;
        ram_set_load();
        POP("%a0");
    }

    ADD_BYTES(setup, 7);
    CLEAR(d7);
    d7b = *from++;
    if (d7b == 0) {
        return;
    }
    part = ram_1.parts;
    d6 = PARTS - 1;
    do {
        if (!(*a3 & PART_EFFECT)) {
            *a3 = 0;
        }
        part++;
    } while (--count != -1);
    part = ram_1.parts;
    d6w = d7w;
    d7w -= 1;
    do {
        d1 = 15;
        do {
            *a3++ = *from++;
        } while (--bytes != -1);
        *place++ = 0;
        *place++ = 0;
        *place++ = 0;
        *place++ = 0;
    } while (--parts != -1);
    d6w -= 1;
    change = ram_1.parts;
    do {
        LOAD_BYTE(d1, change->volume);
        level = 0xFF;
        if (!(change->flags & PART_EFFECT)) {
            d2b = song_volume;
        }
        d2 = (u32)d2w * d1w;
        level >>= 8;
        if (level != 0) {
            d2b += 1;
        }
        change->level = d2b;
        change++;
    } while (--count != -1);
}

void command_ram_set(void)
{
    d5b &= 1;
    if (d5b == 0) {
        chip = CHIP_1;
        JUMP(ram_set_load);
    }
    chip = CHIP_2;
    FALL_INTO(ram_set_load);
}

#define COPY_16 asm("moveml %a0@+,%d1-%d4\n\tmoveml %d1-%d4,%a4@\n\tlea %a4@(16),%a4")
#define COPY_64 COPY_16; COPY_16; COPY_16; COPY_16

/* Copies samples from the ROM into the sound RAM. The sample list gets the new addresses, and `saved_samples` keeps the old ones. */
void ram_set_load(void)
{
    register ChipRam *ram A5;
    register u8 number D0;
    register Sample *sample A2;
    register u32 *saved A1, *save A2;
    register u32 start D1, now D3;
    register u16 place D2, index D1;
    register s16 count D7;
    register List *sets A1;
    register u16 *set A1;
    register u8 *samples A3;
    register u8 bank D6;
    register u32 from D2, length D6, blocks D5;
    register u16 *words A0, *to A4;
    register s16 block D5, rest D6;

    SET_STATUS(TIMERS_OFF);
    ram = chip;
    if (number == ram->ram_set) {
        goto end;
    }
    d7 = 0;
    d7b = ram->ram_set_count;
    if (d7b != 0) {
        ram->ram_set_count = 0;
        d2 = 0;
        d7b -= 1;
        a2 = (u8 *)&ram_1.samples;
        a2 += (u32)ram;
        a1 = (u8 *)ram_1.saved_samples;
        a1 += (u32)ram;
        SKIP((u32 *)a2);
        do {
        next:
            if ((s8)*a2 >= 0) {
                sample++;
                goto next;
            }
            start = AT(u32, saved, place);
            now = sample->start;
            sample->start = start;
            DROP_BIT(d1, 28);
            sample->loop_start += start;
            DROP_BIT(d3, 31);
            sample->loop_start -= now;
            place += 4;
            sample++;
        } while (--count != -1);
    }

    ram->ram_set = number;
    if (number == NO_SET) {
        goto end;
    }
    sets = sound_data.ram_sets;
    if ((s16)d0w > (s16)LAST(sets)) {
        goto end;
    }
    d0w <<= 1;
    d0w = FIELD_AT(u16, sets, d0w, 2);
    a1 += d0;
    d7w = *set++;
    d7w &= 63;
    d0 = sound_data.ram_samples_to;
    d0 += (u32)chip;
    samples = (u8 *)&ram_1.samples;
    samples += (u32)ram;
    SKIP((u32 *)samples);
    save = ram_1.saved_samples;
    a2 += (u32)ram;
    do {
        LOAD_WORD(d1, *set++);
        d1 = (u32)d1w * sizeof(Sample);
        from = AT(u32, samples, index);
        *save++ = from;
        from &= FULL(0x00FFFFFF);
        bank = bank_turn;
        bank &= 15;
        bank |= sound_data.bank_bits;
        bank |= AT(u8, samples, index);
        bank_register = bank;
        AT(u32, samples, index) = d0;
        CHANGE(AT(u32, samples, index), |= 1 << 31);
        ram->ram_set_count += 1;
        CHANGE(FIELD_AT(u32, samples, index, 8), -= from);
        CHANGE(FIELD_AT(u32, samples, index, 8), += d0);
        length = FIELD_AT(u32, samples, index, 4);
        DROP_BIT(d6, 31);
        a4 = (u8 *)d0;
        a0 = (u8 *)from;
        CLEAR(d1);
        d1b = d6b;
        d1b &= 1;
        d0 += length;
        d0 += d1;
        blocks = length;
        blocks >>= 8;
        do {
            COPY_64;
            COPY_64;
            COPY_64;
            COPY_64;
        } while (--block != -1);
        length &= FULL(0x000000FF);
        length >>= 1;
        do {
            *to++ = *words++;
        } while (--rest != -1);
    } while (--count != -1);
end:
    SET_STATUS(INTERRUPTS_ON);
}
