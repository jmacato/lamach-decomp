#include "task.h"
#include "heap.h"

Task *task_create_last(s32 size, void (*run)())
{
    Task *task = heap_alloc(size);

    if (task) {
        if (task_list.last == 0)
            task_list.first = task;
        else
            task_list.last->next = task;
        if (task_list.current == task_list.last)
            task_list.next = task;
        task->memory = 0;
        task->previous = task_list.last;
        task->next = 0;
        task_list.last = task;
        task->run = run;
        task_count++;
    }
    return task;
}
