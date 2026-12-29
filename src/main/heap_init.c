#include "task.h"
#include "heap.h"

void heap_init(Block *block, s32 size)
{
    s32 rounded;
    Block *end;

    task_list.next = 0;
    task_list.current = 0;
    task_list.last = 0;
    task_list.first = 0;
    heap.free = block;
    heap.first = block;
    rounded = size & ~3;
    end = BLOCK_AT(block, rounded);
    heap.last = BLOCK_AT(end, -4);
    block->size = rounded - 2 * sizeof(s32);
    block->next = 0;
    block->previous = 0;
    BLOCK_AT(end, -4)->size = rounded - sizeof(s32);
}
