#ifndef NETWORK_H
#define NETWORK_H

#include "types.h"

/* The program of the network board. The settings behind it are little endian. */
typedef struct {
    u8 code[0x400];
    u32 mode;
    u32 unused404;
    u32 packet_size;
} NetworkProgram;

/* The memory that the board shares starts with a header. The packets are at NETWORK_PACKETS, one for each machine. */
#define NETWORK_BOARD 0xC0000000
#define NETWORK_MEMORY ((u8 *)NETWORK_BOARD)
#define NETWORK_HEADER ((volatile s32 *)NETWORK_BOARD)
#define NETWORK_IRQ_CLEAR (*(volatile s32 *)0xC0010080)
#define NETWORK_DETAIL (*(volatile s32 *)0xC0010110)
#define NETWORK_STATUS (*(volatile s32 *)0xC0010114)
#define NETWORK_RUN (*(u8 *)0xC0010180)
#define NETWORK_PROGRAM ((NetworkProgram *)0xC0020000)

/* The link setting: the part of this machine in the network. */
enum { LINK_MASTER, LINK_SLAVE, LINK_SATELLITE, LINK_NONE };

enum { NETWORK_PACKETS = 0x100 };
enum { NETWORK_NO_CARRIER = 0xC000, NETWORK_STARTS = 0xE000, NETWORK_ERROR = 0xEEEE };

extern const u8 network_program[];
extern const s32 network_program_size;

extern s32 network_detail_read(void);

extern s32 network_status_read(void);

extern void network_stop(void);

extern void network_reset(void);

extern void network_init(void);
#endif
