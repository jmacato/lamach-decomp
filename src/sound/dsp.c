#include "sound_driver.h"

/* Writes the coefficients, addresses and steps of a DSP program. The bytes from 80 are short forms of words. At its end, the function sets mixer 0. */
void dsp_unpack(void)
{
    register u8 *from A2;
    register u8 *to A0;
    register u16 *words A0;
    register const u16 *table A1;
    register u8 code D0;
    register u16 word D0;
    register s16 count D0;
    register u16 kind D1;
    register u8 output D1;
    register u16 bits D2;

    from += d0;
    SKIP((u16 *)from);
next:
    d0 = 0;
    code = *from++;
    if ((s8)code >= 0) {
        *to++ = code;
        *to++ = *from++;
        goto next;
    }
    d1 = d0;
    code &= 15;
    kind >>= 3;
    d1b &= 14;
    BRANCH_INTO(kinds, d1, a1);
kinds:
    SHORT_BRANCH(zeros);
    SHORT_BRANCH(small);
    SHORT_BRANCH(word_1n00);
    SHORT_BRANCH(word_200n);
    SHORT_BRANCH(multiply);
    SHORT_BRANCH(often);
    SHORT_BRANCH(plain);
    a2 = (u8 *)chip;
    d0 = 0;
    JUMP(mixer_set);

zeros:
    if (code == 15) {
        code = *from++;
    }
    do {
        *words++ = 0;
    } while (--count != -1);
    goto next;

small:
    *words++ = word;
    WALL(1);
    goto next;

word_1n00:
    d1w = 0x1000;
    word <<= 8;
    word |= d1w;
    *words++ = word;
    WALL(2);
    goto next;

word_200n:
    word |= 0x2000;
    *words++ = word;
    goto next;

multiply:
    *words++ = 0x2000;
    d1 = d0;
    code &= 8;
    d2 = 1;
    output &= 3;
    if (output != 0) {
        d2 = 2;
        if (output != 1) {
            d2 = 0x11;
            if (output != 2) {
                d2 = 0x12;
            }
        }
    }
    *words++ = bits;
    if (code != 0) {
        goto next;
    }
    *to++ = *from++;
    *to++ = 0;
    goto next;

often:
    table = dsp_words;
    word <<= 1;
    *words++ = AT(u16, table, word);
    goto next;

plain:
    *to++ = *from++;
    *to++ = *from++;
    goto next;
}

/* No output of the DSP goes to the speakers. */
void dsp_returns_clear(void)
{
    register u8 *memory A5;
    register u32 slot D4;
    register s16 count D7;

    slot = (u32)&chip_1;
    memory = (u8 *)chip;
    d7 = 17;
    do {
        *(memory + (s32)slot + OFFSET_OF(Slot, returned)) = 0;
        d4w += sizeof(Slot);
    } while (--count != -1);
}

void command_program(void)
{
    if (d5b == 0) {
        chip = CHIP_1;
        ram_1.mixer = 0;
        JUMP(program_select);
    }
    chip = CHIP_2;
    ram_2.mixer = 0;
    FALL_INTO(program_select);
}

void program_select(void)
{
    register u8 number D0;
    register ChipRam *ram A0;

    SET_STATUS(TIMERS_OFF);
    a3 = (u8 *)chip_1.coefficients;
    OF_CHIP(a3);
    ram = chip;
    if (number == NO_PROGRAM) {
        program_none();
        JUMP(program_exit);
    }
    if (number == ram->program) {
        JUMP(program_exit);
    }
    FALL_INTO(program_load);
}

void program_load(void)
{
    register List *programs A2;
    register u16 number D0;
    register ChipRam *ram A0;

    programs = sound_data.programs;
    d1 = (u32)programs;
    if ((s32)d1 < 0) {
        JUMP(program_exit);
    }
    if ((s16)number > (s16)LAST(programs)) {
        JUMP(program_exit);
    }
    d1 = d0;
    number <<= 1;
    d0w = FIELD_AT(u16, programs, number, 2);
    FAR;
    dsp_clear();
    ram = chip;
    ram->program = d1b;
    a0 += (u32)chip_1.coefficients;
    dsp_unpack();
    FALL_INTO(program_exit);
}

void program_exit(void)
{
    SET_STATUS(INTERRUPTS_ON);
}

void program_none(void)
{
    register ChipRam *ram A0;

    MOVE_FF(ram->program);
    FALL_INTO(dsp_clear);
}

/* Clears the registers of the DSP, and the ring buffer. */
void dsp_clear(void)
{
    register u32 *registers A3;
    register u32 *ring A1;
    register s16 count D7;

    dsp_returns_clear();
    registers = (u32 *)chip_1.coefficients;
    OF_CHIP(registers);
    LOW_WORD(d7) = 79;
    do {
        *registers++ = 0;
        *registers++ = 0;
        *registers++ = 0;
        *registers++ = 0;
    } while (--count != -1);
    ring = ram_1.dsp_ring;
    OF_CHIP(ring);
    count = 0xFFF;
    do {
        *ring++ = RING_ZERO;
        *ring++ = RING_ZERO;
        *ring++ = RING_ZERO;
        *ring++ = RING_ZERO;
    } while (--count != -1);
}

void command_mixer(void)
{
    if (d5b == 0) {
        chip = CHIP_1;
        JUMP(mixer_set);
    }
    chip = CHIP_2;
    FALL_INTO(mixer_set);
}

/* Writes the values of a mixer into the DSP. The kind of a module gives its number of values. */
void mixer_set(void)
{
    register ChipRam *ram A5;
    register Mixers *mixers A2, *head A3;
    register u16 *values A1;
    register u16 *registers A0;
    register u16 offset D5;
    register u8 kind D5;
    register u16 value D0;
    register u16 delay D4;
    register s16 count D6;
    register s16 modules D1;

    ram = chip;
    mixers_find();
    mixers = (Mixers *)a1;
    head = (Mixers *)a1;
    if ((s8)d0b > (s8)mixers->last) {
        JUMP(mixer_exit);
    }
    ram->mixer = d0b;
    d2 = *a2;
    d2w += 2;
    d2w <<= 2;
    a1 += d2;
    d1 = mixers->size;
    d0 = (u32)value * d1w;
    a1 += d0;
    d1 = *a2;
    d1w -= 1;
next_module:
    registers = chip_1.coefficients;
    OF_CHIP(registers);
    LOAD_BYTE(d5, mixers->kind);
    kind &= 31;
    if (kind == 1) {
        LOW_BYTE(d5) = mixers->coefficients;
        AT(u16, registers, offset) = *values++;
    } else if (kind == 2) {
        LOW_BYTE(d5) = mixers->coefficients;
        d6 = 9;
        do {
            AT(u16, registers, offset) = *values++;
            offset += 2;
        } while (--count != -1);
        registers = chip_1.addresses;
        OF_CHIP(registers);
        LOAD_BYTE(d5, mixers->addresses);
        d4 = 0;
        if (mixers->kind & MODULE_DELAY) {
            delay = head->delay_base;
        }
        d6 = 6;
        do {
            value = *values++;
            value += delay;
            AT(u16, registers, offset) = value;
            offset += 2;
        } while (--count != -1);
    } else if (kind == 4) {
        LOW_BYTE(d5) = mixers->coefficients;
        AT(u16, registers, offset) = *values++;
        FIELD_AT(u16, registers, offset, 2) = *values++;
        FIELD_AT(u16, registers, offset, 4) = *values++;
        registers = chip_1.addresses;
        OF_CHIP(registers);
        LOAD_BYTE(d5, mixers->addresses);
        d4 = 0;
        if (mixers->kind & MODULE_DELAY) {
            delay = head->delay_base;
        }
        value = *values++;
        value += delay;
        AT(u16, registers, offset) = value;
        value = *values++;
        value += delay;
        FIELD_AT(u16, registers, offset, 2) = value;
    } else if (kind == 14 || LONG(kind == 16)) {
        LOW_BYTE(d5) = mixers->coefficients;
        d6 = 4;
        do {
            AT(u16, registers, offset) = *values++;
            offset += 2;
        } while (--count != -1);
    } else if (LONG(kind == 22)) {
        LOW_BYTE(d5) = mixers->coefficients;
        d6 = 37;
        do {
            AT(u16, registers, offset) = *values++;
            offset += 2;
        } while (--count != -1);
        registers = chip_1.addresses;
        OF_CHIP(registers);
        LOAD_BYTE(d5, mixers->addresses);
        d4 = 0;
        if (mixers->kind & MODULE_DELAY) {
            delay = head->delay_base;
        }
        value = *values++;
        value += delay;
        AT(u16, registers, offset) = value;
    } else {
        if (kind != 13) {
            FAR;
            JUMP(mixer_error);
        }
        LOW_BYTE(d5) = mixers->coefficients;
        AT(u16, registers, offset) = *values++;
        FIELD_AT(u16, registers, offset, 2) = *values++;
    }
    ADD_BYTES(mixers, MODULE_SIZE);
    if (--modules != -1) {
        goto next_module;
    }
    FALL_INTO(returns_set);
}

/* Level and pan of each output of the DSP. In mono, all outputs have level 7 and the pan in the middle. */
void returns_set(void)
{
    register ChipRam *ram A5;
    register Mixers *mixers A2;
    register u8 *pairs A1;
    register u16 slot D0;
    register u8 level D2;
    register s16 count D7;

    FAR;
    mixers_find();
    mixers = (Mixers *)a1;
    d2 = *a2;
    d2w += 2;
    d2w <<= 2;
    pairs += d2;
    d0 = ram->mixer;
    d1 = mixers->size;
    d0 = (u32)d0w * d1w;
    pairs += d0;
    d0 = mixers->returns;
    pairs += d0;
    d7w = *((u16 *)pairs)++;
    a5 += (u32)&chip_1;
    do {
        d0 = 0;
        d0b = *pairs++;
        slot <<= 5;
        level = *pairs++;
        if (mono) {
            level = 0xE0;
        }
        FIELD_AT(u8, a5, slot, OFFSET_OF(Slot, returned)) = level;
    } while (--count != -1);
    FALL_INTO(mixer_exit);
}

void mixer_exit(void)
{
}

void mixer_error(void)
{
    JUMP(restart);
}

/* The mixers of the program that the chip uses. Without a program, the caller ends too. */
void mixers_find(void)
{
    register List *programs A1;
    register ChipRam *ram A5;
    register u16 offset D1;

    programs = sound_data.programs;
    d1 = (u32)programs;
    if ((s32)d1 >= 0) {
        d1 = 0;
        d1b = ram->program;
        if ((s8)d1b >= 0) {
            offset <<= 1;
            offset = FIELD_AT(u16, programs, offset, 2);
            a1 += d1;
            offset = *(u16 *)a1;
            a1 += d1;
            return;
        }
    }
    LEAVE_CALLER;
}

void command_input_level(void)
{
    a5 = (u8 *)&ram_1;
    input_level_set();
    a5 = (u8 *)CHIP_2;
    FALL_INTO(input_level_set);
}

/* Sets the level of the DSP input with the number d5. */
void input_level_set(void)
{
    register Mixers *mixers A1;
    register u16 *registers A0;
    register s16 count D7;

    mixers_find();
    d7 = *a1;
    d7w -= 3;
    d5b &= 15;
    do {
        if (mixers->kind_2 == 1 && d5b == mixers->input_2) {
            registers = chip_1.coefficients;
            registers = (u16 *)((u8 *)registers + (u32)a5);
            LOAD_BYTE(d2, mixers->coefficients_2);
            a1 = (u8 *)dsp_input_level;
            d1 = d0;
            d1b <<= 1;
            asm("movew %a1@(0,%d1:w),%a0@(0,%d2:w)");
            return;
        }
        ADD_BYTES(mixers, MODULE_SIZE);
    } while (--count != -1);
}

void command_return_pan(void)
{
    d3 = d0;
    a5 = (u8 *)&chip_1;
    return_pan_set();
    d0 = d3;
    a5 = (u8 *)((u32)CHIP_2 + 0x100000);
    FALL_INTO(return_pan_set);
}

void return_pan_set(void)
{
    register Slot *slot A5;

    if (mono) {
        return;
    }
    d2 = d5;
    d2b &= 15;
    d2w <<= 5;
    a5 += d2;
    slot->returned &= 0xE0;
    pan_convert();
    slot->returned |= d0b;
}
