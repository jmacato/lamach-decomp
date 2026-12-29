#ifndef HEAP_H
#define HEAP_H

#include "types.h"

/*
 * A free block. The size of a block in use is negative.
 * The word after a block holds its size + 4 with the same sign.
 */
typedef struct Block {
    s32 size;
    struct Block *previous;
    struct Block *next;
} Block;

/* The block, or the last word of a block, that is offset bytes behind a block. */
#define BLOCK_AT(block, offset) ((Block *)((u8 *)(block) + (offset)))

typedef struct {
    Block *first;
    Block *last;
    Block *free;
} Heap;

extern Heap heap;

extern void *heap_alloc(u32 size);
extern void heap_free(const void *memory);

/* Symbols of the linker. The address of heap_size is the number of bytes. */
extern u8 heap_start[];
extern u8 heap_size[];
#define HEAP_SIZE ((s32)heap_size)
extern s32 heap_used;

extern void heap_full_stop(void);

extern void heap_free_nothing(void);

extern void heap_reset(void);

extern void heap_init(Block *block, s32 size);
#endif
