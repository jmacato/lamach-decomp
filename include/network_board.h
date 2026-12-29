#ifndef NETWORK_BOARD_H
#define NETWORK_BOARD_H

#include "m68k.h"

ALL_DATA_REGISTERS;
ALL_ADDRESS_REGISTERS;

/* The game writes the role and the packet size. The board calculates `packets_size`, the size of the packets of all players. */
typedef struct {
    s16 role;
    u16 unused02;
    u16 packet_size;
    u16 packets_size;
} LinkSettings;
enum { ROLE_MASTER, ROLE_SLAVE, ROLE_SATELLITE = -1 };

/* A number among the players, and a number among all machines. Both start at 0. */
typedef struct {
    u8 player;
    u8 machine;
} RingPlace;

/* The start of the shared memory. */
typedef struct {
    u16 role;
    u16 last;
    u16 own;
    u16 frame;
    u16 dma[4];
} SharedHeader;

/* The place of the packets in the shared memory. */
enum { PACKETS_OFFSET = 0x100 };

/* Two channels of the DMA controller: start and length of each. The low byte comes first. */
typedef struct {
    u16 receive_start;
    u16 receive_length;
    u16 send_start;
    u16 send_length;
} DmaTable;

/* Each chip has a register at each odd address. */
typedef struct {
    volatile u8 port;
    u8 unused;
} Port;

/* The link chip MB89374. */
typedef struct {
    Port mode[3], unused03[5];
    Port receive_status, unused09, receive_control, receive_interrupt;
    Port send_status, send_control, send_interrupt, unused0F[5];
    Port mode3, unused15[2];
    Port dma_mask;
} LinkChip;

/* The DMA controller 8237. Channel 0 receives, channel 1 sends. */
typedef struct {
    Port receive_start, receive_length;
    Port send_start, send_length;
    Port unused04[4];
    Port command, unused09, channel_mask, mode, clear_order, reset, clear_mask, mask;
} DmaChip;

enum { LINK_ENABLE = 0x80, LINK_RESET = 1, LINK_INTERRUPT = 0x8C, LINK_STATUS_CLEAR = 5 };
enum { DMA_OFF = 4, DMA_ON = 0x18, DMA_RECEIVE = 4, DMA_SEND = 9 };
enum { INTERRUPTS_OFF = 0x2700, INTERRUPTS_ON = 0x2200 };

enum { STATE_IDLE, STATE_SEARCH, STATE_PASS, STATE_EXCHANGE = 4 };
/* The player number in a message that came back to the master: the ring has no gap. */
enum { RING_CLOSED = 0xFF };
enum { STATUS_NO_CARRIER = 0xC000, STATUS_STARTS = 0xE000, STATUS_ERROR = 0xEEEE };

extern LinkSettings settings;
extern u8 state;
extern u8 swap_banks;
extern u8 last_player, own_player, last_machine, own_machine;
extern u8 led_copy;
extern u16 frame_count;
extern u16 unused_7080;
extern u8 unused_7082, unused_7083, unused_7084;
extern DmaTable dma_table;
/* The interrupts set these flags. */
extern u8 frame_flag, received, sent, timer_flag;
extern u16 good_messages;
extern u16 wait_count;
extern u16 timer_start;

extern SharedHeader shared_header;
extern u16 unused_87000[];
extern RingPlace place_out, place_in;
extern const u32 chip_start_values[];

extern u16 bank_select;
extern volatile u8 frame_interrupt_clear, timer_interrupt_clear;
extern u8 leds;
extern u16 timer;
extern u16 port_400e0;
extern LinkChip link_chip;
extern DmaChip dma_chip;
extern Port link_interrupt_status;
extern u16 network_detail, network_status;
/* During the exchange, the detail word has the status of both directions. */
#define DETAIL_RECEIVE (((volatile u8 *)&network_detail)[0])
#define DETAIL_SEND (((volatile u8 *)&network_detail)[1])

#define SWAP_BANKS { bank_select = ~bank_select; MEMORY_CHANGED; }
#define WAIT_FOR(flag) do { } while (flag == 0)
/* Shows a pattern on the LEDs. */
#define LEDS(pattern) (LOW_BYTE(d0) = pattern, leds = d0b, led_copy = d0b)
#define LEDS_LATE(pattern) (LOW_BYTE(d0) = pattern, led_copy = d0b, leds = d0b)

extern void start(void);
extern void message_wait(void);
extern void carrier_lost(void);
extern void message_check(void);
extern void satellite_run(void);
extern void unused_clear(void);
extern void master_run(void);
extern void chips_init(void);
extern void dma_set_relay(void);
extern void dma_set_message(void);
extern void packets_size_set(void);
extern void dma_table_set_player(void);
extern void dma_table_set_satellite(void);
extern void dma_set_packets(void);
extern void header_write(void);
extern void transfer_start(void);
extern void transfer_begin(void);
extern void packets_start(void);
extern void receive_start(void);
extern void send_start(void);
extern void receive_stop(void);
extern void memory_init(void);
extern void led_test(void);
extern void unused_87000_clear(void);
extern void delay(void);
extern void frame_wait(void);
extern void sent_wait(void);
extern void received_wait(void);
extern void exchange_count(void);
extern void status_write(void);
extern void timer_start_set(void);
extern void timer_start_set_master(void);
extern void shared_memory_test(void);
extern void shared_memory_clear(void);
extern void bus_error(void);
extern void address_error(void);
extern void illegal_instruction(void);
extern void zero_divide(void);
extern void check_exception(void);
extern void overflow_exception(void);
extern void privilege_violation(void);
extern void trace_exception(void);
extern void line_a_exception(void);
extern void line_f_exception(void);
extern void unknown_interrupt(void);
extern void error_show(void);
extern void frame_interrupt(void);
extern void receive_interrupt(void);
extern void send_interrupt(void);
extern void unused_interrupt(void);
extern void timer_interrupt(void);
#endif
