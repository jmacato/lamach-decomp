#include "task.h"
#include "heap.h"

void task_delete(void *address)
{
    Task *task = address;
    Memory *memory, *next;

    if (task) {
        if (task->next == 0)
            task_list.last = task->previous;
        else
            task->next->previous = task->previous;
        if (task->previous == 0)
            task_list.first = task->next;
        else
            task->previous->next = task->next;
        if (task == task_list.next)
            task_list.next = task->next;
        for (memory = task->memory; memory; memory = next) {
            next = memory->next;
            heap_free(memory);
        }
        heap_free(task);
        task_count--;
    }
}
