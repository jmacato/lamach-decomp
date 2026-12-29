#include "task.h"

void task_run_all(void)
{
    Task *task;

    task_list.next = task_list.first;
    while ((task = task_list.next) != 0) {
        task_list.current = task;
        task_list.next = task->next;
        task->run(task);
    }
}
