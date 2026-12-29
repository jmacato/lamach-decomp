#include "heap.h"

#define UNLINK(block) { \
    if ((block)->previous == 0) \
        heap.free = (block)->next; \
    else \
        (block)->previous->next = (block)->next; \
    if ((block)->next != 0) \
        (block)->next->previous = (block)->previous; \
}

void heap_free(const void *address)
{
    const u8 *memory = address;
    Block *block, *next;
    s32 size, other;

    if (memory < heap_start || memory >= heap_start + HEAP_SIZE)
        return;

    if (memory != 0) {
        block = BLOCK_AT(memory, -4);
        size = block->size;
        if (size >= 0)
            return;
        size = -size;
        heap_used -= size;

        if (block != heap.first) {
            other = BLOCK_AT(block, -4)->size;
            if (other >= 0) {
                block = BLOCK_AT(block, -other - 4);
                UNLINK(block)
                size += 4;
                size += other;
            }
        }

        if (BLOCK_AT(block, size + 4) != heap.last) {
            other = BLOCK_AT(block, size + 8)->size;
            if (other >= 0) {
                next = BLOCK_AT(block, size + 8);
                UNLINK(next)
                size += 8;
                size += other;
            }
        }

        block->size = size;
        BLOCK_AT(block, size + 4)->size = size + 4;
        block->previous = 0;
        block->next = heap.free;
        if (heap.free != 0)
            heap.free->previous = block;
        heap.free = block;
    } else {
        heap_free_nothing();
    }
}
