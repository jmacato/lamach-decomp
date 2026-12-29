#include "task.h"
#include "heap.h"

const struct { Block block; s32 end; } heap_empty = { { 0, 0, 0 }, sizeof(Block) };

void heap_reset(void)
{
    task_list.first = 0;
    task_list.last = 0;
    task_list.current = 0;
    task_list.next = 0;
    heap.first = (Block *)&heap_empty.block;
    heap.free = (Block *)&heap_empty.block;
}
