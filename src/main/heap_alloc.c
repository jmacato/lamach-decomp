#include "heap.h"

#define MIN_SIZE 8
#define MIN_REST 16

static __inline__ void unlink(Block *block, Block *head)
{
    Block *previous;

    if (block->previous == 0)
        previous = head;
    else
        previous = block->previous;
    previous->next = block->next;
    if (block->next)
        block->next->previous = block->previous;
}

void *heap_alloc(u32 size)
{
    Block *block;

    if (size < MIN_SIZE)
        size = MIN_SIZE;
    else
        size = (size + 7) & ~7;

    for (block = heap.free; block; block = block->next) {
        Block *head = (Block *)&heap;

        if ((u32)block->size >= size) {
            if ((u32)block->size >= size + MIN_REST) {
                s32 rest = block->size - 8;

                block->size = rest - size;
                BLOCK_AT(block, block->size + 4)->size = block->size + 4;
                block = BLOCK_AT(BLOCK_AT(block, block->size), 8);
            } else {
                unlink(block, head);
                size = block->size;
            }
            block->size = -size;
            BLOCK_AT(block, size + 4)->size = -(size + 4);
            block = BLOCK_AT(block, 4);
            block->size = 0;
            heap_used += size;
            break;
        }
    }
    if (block == 0)
        heap_full_stop();
    return block;
}
