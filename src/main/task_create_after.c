#include "task.h"
#include "heap.h"

void *task_create_after(s32 size, void (*run)(), Task *previous)
{
    Task *task = heap_alloc(size);

    if (task) {
        task->previous = previous;
        if (task_list.current == previous)
            task_list.next = task;
        if ((task->next = previous->next) == 0)
            task_list.last = task;
        else
            previous->next->previous = task;
        task->memory = 0;
        previous->next = task;
        task->run = run;
        task_count++;
    }
    return task;
}
