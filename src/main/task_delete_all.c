#include "task.h"
#include "heap.h"

void task_delete_all(void)
{
    Task *task;
    Memory *memory;
    void *next;

    for (task = task_list.first; task; task = next) {
        for (memory = task->memory; memory; memory = next) {
            next = memory->next;
            heap_free(memory);
        }
        next = task->next;
        heap_free(task);
    }
    task_list.next = 0;
    task_list.current = 0;
    task_list.last = 0;
    task_list.first = 0;
}
