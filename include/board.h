#ifndef BOARD_H
#define BOARD_H

#include "types.h"

/* The registers of the main board hold their byte in the high part of a word. */
#define HIGH_BYTE(value) ((value) << 24)

typedef struct {
    s32 unused00[3];
    u32 jtag_out, jtag_in;
    volatile u32 irq_mask;
    volatile u32 irq_pending;
    u32 link;
} BoardRegisters;

#define BOARD ((BoardRegisters *)0xFE100000)

/* What the start of the system has found. */
typedef struct {
    u8 region, tile_version, running, started, spare;
    u8 graphics, short_chain, long_chain, link, sound;
} BoardState;

extern BoardState board_state;

/* The RAM with a battery. A word holds two bytes, the low one first. */
#define BACKUP_RAM 0xFE0C0000
#define BACKUP_WORD(address) ((u32 *)(BACKUP_RAM + ((address) >> 1 << 2)))

/* The bank that crom_select_bank selects, and the program ROM with 16 or 8 megabytes. */
#define CROM_WINDOW ((u32 *)0xFF000000)
#define PROGRAM_ROM ((u32 *)0xFF800000)
#define PROGRAM_ROM_SMALL ((u32 *)0xFFC00000)

/* The last megabyte of the program ROM starts with a table of all ROM chips and with their sums. */
typedef struct {
    u8 chip[4];
    u8 bank;
    u8 size;
} RomBank;

#define ROM_TABLE ((const RomBank *)0xFFF00000)
#define ROM_SUMS ((const u16 *)0xFFF00030)
#define PROGRAM_ROM_END ((u32 *)0xFFF00100)

/* The devices behind the PCI bridge, and the registers that each of them has. */
enum { LINK_DEVICE = 11, DMA_DEVICE = 13 };
enum { PCI_ID = 0, PCI_COMMAND = 4, PCI_LATENCY = 12, PCI_BASE = 16, PCI_BASE_2 = 20 };
#endif
