#ifndef SYSTEM_H
#define SYSTEM_H
/* The tile chip, the interrupts and the state of the system. */

#include "types.h"
#include "audit.h"
#include "board.h"
#include "special.h"

/* The registers of the tile chip. */
typedef struct {
    s32 control;
    s32 unused04;
    s32 flip_line;
    s32 frame_end;
    u8 acknowledge, unused11[15];
    s32 mode;
    s32 unused24[7];
    s32 pair_color[2];
    s32 unused48[6];
    s32 plane[4];
} TileChip;

#define TILE_CHIP ((TileChip *)0xF1180000)
#define TILE_VERSION (*(volatile u32 *)&TILE_CHIP->control)
#define TILE_FRAME_END (*(volatile s32 *)&TILE_CHIP->frame_end)
#define TILE_IRQ_CLEAR (*(volatile s32 *)&TILE_CHIP->acknowledge)
enum { FRAME_END = 7 };
#define TILE_PIXELS ((u32 *)0xF1000000)
#define TILE_PATTERN(tile) (TILE_PIXELS + (tile) * 8)
#define PLANE_LINE_SCROLLS ((u32 *)0xF10F6000)
#define PLANE_WINDOWS ((u32 *)0xF10F7000)
#define PLANE_CELLS ((u16 *)0xF10F8000)
#define PALETTE ((u32 *)0xF1100000)
#define PALETTE_HIGH ((u32 *)0xF1110000)

/* The contents of the plane registers. tile_registers_write copies them into the chip. */
typedef struct { s32 x, y; } Scroll;
typedef struct {
    Scroll scroll[4];
    u16 mode;
    u16 width, height;
    u8 planes;
} TileRegisters;

enum { TILE_CHIP_640 = 2 };
enum { PLANE_FRONT = 0x100, PLANE_16_COLORS = 0x1000 };
extern TileRegisters tile_registers;

typedef struct {
    u32 : 2;
    u32 line_scroll : 1, enabled : 1, colors_16 : 1, front : 1, option : 2;
    u32 : 24;
} PlaneStatus;

/* A copy that transfers_run does. The flags are an offset into transfer_routines. */
typedef struct {
    u8 *from, *to;
    u16 size;
    u8 count;
    u8 flags;
} Transfer;

enum { TRANSFERS = 20, TRANSFER_FROM_LITTLE = 4, TRANSFER_TO_LITTLE = 8 };

/* The boards on the PCI bus are little endian. */
#define PCI_START ((u8 *)0x80000000)
#define PCI_END   ((u8 *)0xFF000000)

typedef struct {
    u8 interval;
    volatile u8 frames_left;
    volatile u16 vblanks;
    Transfer *transfers;
    volatile u8 transfer_count;
    volatile u8 irq_mask;
} SystemState;

extern SystemState system_state;

enum { RUN_TILES_LOCKED = 0x20 };
extern u8 run_flags;

/* The low four bits of channels tell which play timers run. */
typedef union {
    struct { u32 play_running : 1, in_test : 1, test_allowed : 1, test_requested : 1, : 28; } bit;
    u8 channels;
    u32 word;
} SystemFlags;

enum { TEST_REQUESTED = 0x10000000, TEST_ALLOWED = 0x20000000, TEST_MODE = 0x40000000 };
extern SystemFlags system_flags;

enum {
    IRQ_0 = 1,
    IRQ_VBLANK = 2,
    IRQ_2 = 4,
    IRQ_3 = 8,
    IRQ_NETWORK = 0x10,
    IRQ_5 = 0x20,
    IRQ_SOUND = 0x40,
    IRQ_7 = 0x80
};

typedef void Handler(void);

extern Handler *irq0_handler, *vblank_handler, *network_handler, *irq5_handler, *irq7_handler;
extern Handler *wait_handler, *flip_handler, *test_handler;
extern Handler irq_handler_empty;

/* The decrementer interrupt gives the time of the flip. */

/* The channel is the number of the player. */
typedef struct {
    Time start;
    s32 unused08;
    u8 channel;
    u8 state;
    u8 unused0E[2];
} PlayTimer;

enum { PLAY_TIMER_STOPPED, PLAY_TIMER_RUNNING, PLAY_TIMER_RESUMED, PLAY_TIMER_READY };
enum { PLAY_CHANNELS = 4, PLAY_RUNNING = 0x80 };

extern Time play_start_time;
extern u8 coins_shared;

/* The ports hold their byte in the high part of a word. A button that is down gives a 0. */
typedef struct {
    u32 bank;
    u32 system;
    u32 player[2];
    u32 unused10, output;
    u32 dip_switches;
    u32 unused1C[8];
    u32 analog;
} InputPorts;

#define INPUTS ((volatile InputPorts *)0xFE040000)

/* The lamps on the main board. */
enum { LAMP_VBLANK = 0x40, LAMP_INPUTS = 0x80 };

extern void interrupts_off(void);
extern void interrupts_on(void);
extern void mem_copy();

extern void busy_wait(s32);

extern void busy_wait_long(void);

extern void interrupt_select(s32, s32);

extern s32 byte_swap(s32);
extern void flip_time_measure(void);
extern volatile u32 flip_count;
extern volatile s32 vblank_to_flip_time;

extern void store_swapped();

extern void mem_fill_words();

extern void mem_copy_half_swapped();

extern void test_mode_enter(void);

extern void crom_select_bank();

extern void reset_line_pulse(void);

extern void frames_to_time();

extern u32 float_to_fixed(f32 value, s32 has_sign, s32 whole, s32 fraction);

extern s32 play_timer_start(u32 count, PlayTimer *timer, u32 first);

extern s32 play_timer_resume(u32 count, PlayTimer *timer);

extern s32 play_timer_stop(u32 count, PlayTimer *timer);

extern void mem_move();

extern s32 mem_compare();

extern u8 *mem_find(u8 *memory, s32 byte, u32 size);

extern void irq3_time_measure(void);

extern void irq2_time_measure(void);

extern void irq3_run(void);

extern void vblank_run(void);

extern void irq2_run(void);

extern void system_init_done(void);

extern void irq0_set_handler(Handler *handler);

extern void vblank_set_handler(Handler *handler);

extern void handlers_reset(void);

extern void frame_set_interval(s32 frames);

extern void irq_init(s32 interval);
#endif
