#include "menu.h"
#include "pad.h"
#include "chips.h"
#include "render.h"
#include "system.h"
#include "text.h"

/* Instructions of the texture chip. */
enum { SUM_FIRST = 12, SUM_LAST = 15, SUM_READ = 22 };

#define MODE_SUM 0x86000
#define VROM_PAIRS 8
#define VROM_LAST 0x7FFFFF
#define VROM_HALF 0x100000
#define VROMS 16
#define CROM_BANKS 4
#define CROMS 12
#define CROM_WINDOW_SIZE 0x800000
#define FIXED_CROMS 4

char *const memory_test_vroms[] = {
    "(VROM01) IC26", "(VROM00) IC27", "(VROM03) IC28", "(VROM02) IC29", "(VROM05) IC30",
    "(VROM04) IC31", "(VROM07) IC32", "(VROM06) IC33", "(VROM11) IC34", "(VROM10) IC35",
    "(VROM13) IC36", "(VROM12) IC37", "(VROM15) IC38", "(VROM14) IC39", "(VROM17) IC40",
    "(VROM16) IC41",
};
char *const memory_test_croms[] = {
    "(CROM03) IC 1", "(CROM02) IC 2", "(CROM01) IC 3", "(CROM00) IC 4", "(CROM13) IC 5",
    "(CROM12) IC 6", "(CROM11) IC 7", "(CROM10) IC 8", "(CROM23) IC 9", "(CROM22) IC10",
    "(CROM21) IC11", "(CROM20) IC12", "(CROM33) IC13", "(CROM32) IC14", "(CROM31) IC15",
    "(CROM30) IC16",
};
char *const memory_test_fixed_croms[] = {
    " (CROM3) IC17", " (CROM2) IC18", " (CROM1) IC19", " (CROM0) IC20",
};

u16 memory_test_sums[] = {
    43299, 25019, 52995, 4215, 5562, 32206, 16665, 38678, 10992, 44469, 9017, 8004, 57567, 51526,
    21986, 4416, 4473, 8326, 23651, 19710, 11190, 53195, 27454, 28299, 31460, 57986, 24784, 50992,
    65535, 65535, 65535, 65535, 35129, 14630, 38714, 2973,
};

s32 memory_test(s32 first)
{
    u32 sums[16];
    u32 reply[2];
    u32 send[2];
    u16 *expected;
    const u16 *rom;
    u32 *out;
    u32 *p;
    u32 last;
    u32 sum3, sum2, sum1, sum0;
    s32 mode;
    u32 i, j;

    if (first) {
        expected = memory_test_sums;
        ram_test_run();
        text_locate(25, 6);
        text_printf("MEMORY TEST");
        text_transparent_set(0);
        text_locate(8, 14);
        text_print("<ROM>");

        last = VROM_LAST;
        mode = chip_write_mode(MODE_SUM, &chip_places[CHIP_VENUS]);
        out = sums;
        text_locate(20, 20);
        text_printf("VROM TESTING NOW");
        for (i = 0; i < VROM_PAIRS; i++) {
            text_printf(".");
            send[0] = (i << 24) | VROM_HALF;
            jtag_transfer(reply, send, jtag_mask_all, jtag_bypass_bits + 28,
                          0, 0, SUM_FIRST, INSTRUCTION_BITS, &chip_places[CHIP_VENUS]);
            send[0] = last - VROM_HALF;
            jtag_transfer(reply, send, jtag_mask_all, jtag_bypass_bits + 24,
                          0, 0, SUM_LAST, INSTRUCTION_BITS, &chip_places[CHIP_VENUS]);
            for (j = 0; j < 32; j++)
                vblank_wait();
            send[0] = last - VROM_HALF;
            jtag_transfer(reply, send, jtag_mask_none, jtag_bypass_bits + 32,
                          0, 0, SUM_READ, INSTRUCTION_BITS, &chip_places[CHIP_VENUS]);
            sum0 = reply[0] & 0xFFFF;
            sum1 = reply[0] >> 16;
            send[0] = (i << 24) | 0x800000;
            jtag_transfer(reply, send, jtag_mask_all, jtag_bypass_bits + 28,
                          0, 0, SUM_FIRST, INSTRUCTION_BITS, &chip_places[CHIP_VENUS]);
            send[0] = last;
            jtag_transfer(reply, send, jtag_mask_all, jtag_bypass_bits + 24,
                          0, 0, SUM_LAST, INSTRUCTION_BITS, &chip_places[CHIP_VENUS]);
            for (j = 0; j < 32; j++)
                vblank_wait();
            send[0] = last;
            jtag_transfer(reply, send, jtag_mask_none, jtag_bypass_bits + 32,
                          0, 0, SUM_READ, INSTRUCTION_BITS, &chip_places[CHIP_VENUS]);
            sum0 += reply[0] & 0xFFFF;
            sum1 += reply[0] >> 16;
            *out++ = sum0 & 0xFFFF;
            *out++ = sum1 & 0xFFFF;
        }

        chip_write_mode(mode, &chip_places[CHIP_VENUS]);
        text_locate(20, 20);
        text_printf("                      ");
        for (i = 0; i < VROMS; i++) {
            if (i & 1)
                text_locate(33, (i >> 1) + 16);
            else
                text_locate(10, (i >> 1) + 16);
            text_printf("%s ", memory_test_vroms[i]);
            if (*expected == sums[i])
                text_printf(":GOOD");
            else
                text_printf(":BAD");
            expected++;
        }

        text_locate(20, 29);
        text_printf("CROM TESTING NOW");
        for (j = 0; j < CROM_BANKS; j++) {
            text_printf(".");
            sum3 = 0;
            sum2 = 0;
            sum1 = 0;
            sum0 = 0;
            crom_select_bank(j * 2);
            p = CROM_WINDOW;
            for (i = 0; i < CROM_WINDOW_SIZE; i += 8) {
                sum0 += ((*p >> 8) & 0xFF) + (*p & 0xFF);
                sum1 += (*p >> 24) + ((*p >> 16) & 0xFF);
                p++;
                sum2 += ((*p >> 8) & 0xFF) + (*p & 0xFF);
                sum3 += (*p >> 24) + ((*p >> 16) & 0xFF);
                p++;
            }
            crom_select_bank(j * 2 + 1);
            p = CROM_WINDOW;
            for (i = 0; i < CROM_WINDOW_SIZE; i += 8) {
                sum0 += ((*p >> 8) & 0xFF) + (*p & 0xFF);
                sum1 += (*p >> 24) + ((*p >> 16) & 0xFF);
                p++;
                sum2 += ((*p >> 8) & 0xFF) + (*p & 0xFF);
                sum3 += (*p >> 24) + ((*p >> 16) & 0xFF);
                p++;
            }
            sums[j * 4] = sum1 & 0xFFFF;
            sums[j * 4 + 1] = sum0 & 0xFFFF;
            sums[j * 4 + 2] = sum3 & 0xFFFF;
            sums[j * 4 + 3] = sum2 & 0xFFFF;
        }
        text_locate(20, 29);
        text_printf("                       ");
        for (i = 0; i < CROMS; i++) {
            if (i & 1)
                text_locate(33, (i >> 1) + 25);
            else
                text_locate(10, (i >> 1) + 25);
            text_printf("%s ", memory_test_croms[i]);
            if (*expected++ == sums[i])
                text_printf(":GOOD");
            else
                text_printf(":BAD");
        }

        {
            u16 fixed[4];

            rom = ROM_SUMS;
            crc16_bank(PROGRAM_ROM, 14, 1, fixed);
            for (i = 0; i < FIXED_CROMS; i++) {
                if (i & 1)
                    text_locate(33, (i >> 1) + 34);
                else
                    text_locate(10, (i >> 1) + 34);
                if (rom[0] == 0xFFFF)
                    text_printf("%s %04x", memory_test_fixed_croms[i], sums[i]);
                else
                    text_printf("%s ", memory_test_fixed_croms[i]);
                if (rom[i] == sums[i])
                    text_printf(":GOOD");
                else
                    text_printf(":BAD");
            }
        }
        menu_draw_label(LABEL_EXIT);
    }
    if (system_pad.pressed & PAD_TEST) {
        render_init();
        text_transparent_set(1);
        return 1;
    }
    return 0;
}
