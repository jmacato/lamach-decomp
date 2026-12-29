#include "pad.h"
#include "ram.h"
#include "special.h"
#include "chips.h"
#include "menu.h"
#include "render.h"
#include "text.h"
#include "tiles.h"

/* RomBank.bank of the program ROM. */
#define BANK_PROGRAM 4

/* The pairs of words from PROGRAM_ROM_END to the end. */
#define PROGRAM_END_PAIRS 0x1FFE0

typedef struct {
    u8 chip;
    u16 sum;
} RomChip;

extern Chip chip_test_ram_results[];
extern RomChip chip_test_rom_results[];
extern u32 chip_test_ram_count;
extern u32 chip_test_rom_count;

extern void crc16_bank(const u32 *, s32, s32, u16 *);

static const char *const good_text = "GOOD";
static const char *const bad_text = "BAD ";

const Ram chip_test_ram_banks[] = {
    { { 17, 18 }, PALETTE, 0x8000, 0xFF000000, 0xFFFF0000, 2 },
    { { 94 }, TILE_PIXELS, 0x40000, 0xFFFFFFFF, 0xFFFFFFFF, 1 },
    { { 0 } },
};

void chip_test_show(void)
{
    const u16 *sums = ROM_SUMS;
    s32 empty;
    u32 i;

    text_locate(8, 10);
    text_print("<ROM>");
    text_locate(8, 24);
    text_print("<RAM>");

    text_locate(10, 12);
    empty = 0;
    if (chip_test_rom_count == 0)
        return;
    for (i = 0; i < chip_test_rom_count; i++) {
        /* Without stored sums the screen shows the sums that were read. */
        if ((i & 3) == 0)
            empty = -(sums[i] == 0xFFFF && sums[i + 1] == sums[i] && sums[i + 2] == sums[i + 1]
                      && sums[i + 3] == sums[i + 2]);
        text_printf("IC%2d ", chip_test_rom_results[i].chip);
        if (empty)
            text_printf("%04x  ", chip_test_rom_results[i].sum);
        else
            text_printf("%s  ", sums[i] == chip_test_rom_results[i].sum ? good_text : bad_text);
        if ((i & 3) == 3)
            text_print("\n\n");
    }

    text_locate(10, 26);
    for (i = 0; i < chip_test_ram_count; i++) {
        text_printf("IC%02d %s  ", chip_test_ram_results[i].number,
            chip_test_ram_results[i].good ? good_text : bad_text);
        if ((i & 3) == 3)
            text_print("\n\n");
    }
}

void chip_test_run_rom(void)
{
    const RomBank *banks;
    u16 sum[2][4];
    u32 count;
    u32 i;
    u32 k;
    u32 *start;
    u32 size;
    u32 length;
    u8 bank;
    const u8 *chip;

    count = 0;
    i = 0;
    banks = ROM_TABLE;
    for (; banks[i].chip[0]; i++) {
        chip = banks[i].chip;
        bank = banks[i].bank;
        if (bank == BANK_PROGRAM) {
            bank = 0;
            if (banks[i].size == 16) {
                start = PROGRAM_ROM;
                length = size = 14;
            } else {
                start = PROGRAM_ROM_SMALL;
                length = size = 6;
            }
        } else {
            start = CROM_WINDOW;
            length = size = banks[i].size;
        }
        if (size > 16) {
            length = 16;
            bank <<= 1;
        }
        length <<= 16;

        crom_select_bank(bank);
        text_locate(10, i * 2 + 10);
        text_printf("IC %d - %d : TESTING", banks[i].chip[0], banks[i].chip[3]);
        crc16_bank(start, length, 1, sum[0]);
        if (size > 16) {
            crom_select_bank(++bank);
            crc16_bank(start, length, 1, sum[1]);
            for (k = 0; k < 4; k++)
                sum[0][k] += sum[1][k];
        } else if (banks[i].bank == BANK_PROGRAM) {
            crc16_bank(PROGRAM_ROM_END, PROGRAM_END_PAIRS, 1, sum[1]);
            for (k = 0; k < 4; k++)
                sum[0][k] += sum[1][k];
        }

        for (k = 0; k < 4; k++) {
            chip_test_rom_results[count].sum = sum[0][3 - k];
            chip_test_rom_results[count].chip = *chip++;
            count++;
        }
        text_locate(10, i * 2 + 10);
        text_printf("IC %d - %d : DONE   ", banks[i].chip[0], banks[i].chip[3]);
    }
    chip_test_rom_count = count;
}

/* Returns one bit for each bad chip of the bank. */
u8 chip_test_ram_bank(u8 id)
{
    u8 bad = 0;
    u32 lanes = chip_test_ram_banks[id].lanes;
    s32 count = chip_test_ram_banks[id].count;
    u32 pattern = 0x76543210;
    u32 bits = chip_test_ram_banks[id].bits;
    u32 *base = chip_test_ram_banks[id].base;
    u32 lane = chip_test_ram_banks[id].lane;
    s32 i, k;
    u32 *p, value, diff, mask, n;

    for (i = 15; i >= 0; i--) {
        p = base;
        pattern <<= 4;
        value = pattern | i;
        pattern = value;
        for (k = count - 1; k >= 0; k--) {
            *p++ = value;
            value += PATTERN_STEP;
        }

        p = base;
        value = pattern;
        for (k = count - 1; k >= 0; k--) {
            diff = (value ^ *p++) & bits;
            if (diff) {
                mask = lane;
                for (n = 0; n < lanes; n++) {
                    if (diff & mask) {
                        bad |= 1 << n;
                        bits &= ~mask;
                    }
                    mask >>= 8;
                }
                if (bits == 0)
                    return bad;
            }
            value += PATTERN_STEP;
        }
        if (bits == 0)
            break;
    }
    return bad;
}

void chip_test_run_ram(void)
{
    u8 i, j, n, bad;

    n = 0;
    i = 0;
    if (chip_test_rom_count) {
        while (chip_test_ram_banks[i].chips[0]) {
            bad = chip_test_ram_bank(i);
            for (j = 0; j < chip_test_ram_banks[i].lanes; j++) {
                chip_test_ram_results[n].number = chip_test_ram_banks[i].chips[j];
                if ((bad >> j & 1) == 0)
                    chip_test_ram_results[n].good = 1;
                else
                    chip_test_ram_results[n].good = 0;
                n++;
            }
            i++;
        }
    }
    chip_test_ram_count = n;
}

/* Sets if color 0 of the first four text palettes shows the picture behind the text. */
__inline__ void text_transparent_set(s32 on)
{
    u32 color = (on & 1) << 15;
    u32 *out = PALETTE;
    u32 i;

    for (i = 0; i <= 3; i++) {
        store_le(color, out);
        out += 16;
    }
}

s32 chip_test_page(s32 init)
{
    if (init) {
        menu_draw_label(LABEL_MEMORY_TEST);
        text_transparent_set(0);
        chip_test_run_rom();
        chip_test_run_ram();
        gfx_init();
        tiles_init();
        render_init();
        menu_draw_label(LABEL_MEMORY_TEST);
        chip_test_show();
        menu_draw_label(LABEL_EXIT);
        return 0;
    }
    return system_pad.pressed & PAD_TEST ? 1 : 0;
}
