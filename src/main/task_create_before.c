#include "task.h"
#include "heap.h"

void *task_create_before(s32 size, void (*run)(), Task *next)
{
    Task *task = heap_alloc(size);

    if (task) {
        task->next = next;
        if (next == task_list.next)
            task_list.next = task;
        if ((task->previous = next->previous) == 0)
            task_list.first = task;
        else
            next->previous->next = task;
        task->memory = 0;
        next->previous = task;
        task->run = run;
        task_count++;
    }
    return task;
}
