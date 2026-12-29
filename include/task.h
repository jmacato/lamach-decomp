#ifndef TASK_H
#define TASK_H

#include "types.h"

/* The end of a task frees the blocks in its memory list. Each of these blocks starts with next. */
typedef struct Memory {
    struct Memory *next;
} Memory;

typedef struct Task {
    void *memory;
    struct Task *previous;
    struct Task *next;
    void (*run)();
} Task;

typedef struct {
    Task *first;
    Task *last;
    Task *current;
    Task *next;
} Tasks;

/* A task that waits, and then calls update and draw in each frame. It calls end when it is deleted. */
typedef struct {
    Task task;
    u16 flags;
    u16 wait;
    void (*update)();
    void (*draw)();
    void (*end)();
} Job;

/* The flags of a job: delete it after this frame, and update it also while the vehicles stand still. */
enum {
    JOB_END = 1,
    JOB_ALWAYS = 2
};

extern Tasks task_list;
extern s32 task_count;

/* Each of these tasks marks a place in the list. New tasks go in front of it or behind it. */
extern Task *game_task;
extern Task *camera_task;
extern Task *enemy_task_place;
extern Task *civilian_task_place;
extern Task *effect_layer_task;

/* Make a task at the end of the list, in front of a task, and behind a task. */
extern Task *task_create_last(s32 size, void (*run)());
extern void *task_create_before(s32 size, void (*run)(), Task *next);
extern void *task_create_after(s32 size, void (*run)(), Task *previous);

/* Removes a task and frees its memory. */
extern void task_delete(void *task);

/* Make a job at the end of the list, and behind the task that runs the game. */
extern void *job_create_last(s32 size);
extern void *job_create(s32 size);

extern void job_delete();
extern s32 view_has_point_xz(const Vec *point, f32 cosine);
extern s32 view_has_point_xz_or_near(const Vec *point, f32 cosine, f32 near);
extern void *job_copy_memory(const void *from, s32 size);

extern void task_delete_all(void);

extern void task_run_all(void);
#endif
