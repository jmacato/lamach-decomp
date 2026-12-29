#ifndef DMA_H
#define DMA_H

#include "types.h"

/* The chip that copies between the memories. Its words are little endian. */
#define DMA_CHIP 0xC2000000
#define DMA_SOURCE ((u32 *)0xC2000000)
#define DMA_DESTINATION ((u32 *)0xC2000004)
#define DMA_COUNT ((u32 *)0xC2000008)
#define DMA_STATUS (*(volatile u8 *)0xC200000C)
#define DMA_ACKNOWLEDGE (*(u8 *)0xC200000D)
#define DMA_SETUP (*(u8 *)0xC200000E)
#define DMA_COMMAND ((u32 *)0xC2000010)
#define DMA_DATA ((u32 *)0xC2000014)

/* The spaces of the 3D chip that DMA_COMMAND opens. */
#define CONFIG_ACCESS 0x20000000
#define REGISTER_ACCESS 0x80000000

#define DMA_BUSY 0x80
#define DMA_SWAP 0x80

extern void dma_init(void);

extern void dma_start(const void *source, u32 destination, s32 words, s32 swap);
#endif
