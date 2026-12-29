#include "translate.h"
#include "camera.h"
#include "task.h"
#include "heap.h"
#include "game.h"
#include "layer.h"
#include "light.h"
#include "view.h"

typedef struct {
    Job job;
    s32 size;
    s32 *data;
} MemoryJob;

#define JOB_IS_ACTIVE(job) (!(game_flags & GAME_STOP_VEHICLES) || ((job)->flags & JOB_ALWAYS))

extern void model_draw();

static __inline__ void job_call(void (*function)(Job *), Job *job)
{
    function(job);
}

void job_delete(Job *job)
{
    if (job->end)
        job_call(job->end, job);
    task_delete(job);
}

void job_run(Job *job)
{
    if (game_flags & GAME_END_VEHICLES) {
        job_delete(job);
        return;
    }
    if (job->wait == 0) {
        if (JOB_IS_ACTIVE(job)) {
            if (job->update)
                job_call(job->update, job);
        }
        if (job->draw)
            job_call(job->draw, job);
        if (job->flags & JOB_END)
            job_delete(job);
    } else if (JOB_IS_ACTIVE(job)) {
        job->wait--;
    }
}

void *job_create_last(s32 size)
{
    Job *job = (Job *)task_create_last(size, job_run);

    if (job) {
        job->flags = 0;
        job->wait = 0;
        job->end = 0;
        job->draw = 0;
        job->update = 0;
    }
    return job;
}

void *job_create(s32 size)
{
    Job *job;

    job = task_create_after(size, job_run, game_task);
    if (job) {
        job->flags = 0;
        job->wait = 0;
        job->end = 0;
        job->draw = 0;
        job->update = 0;
    }
    return job;
}

s32 view_has_point(const Vec *point, f32 cosine)
{
    f32 x, y, z;
    f32 distance_squared, forward, limit, forward_squared;

    x = camera.position.x - point->x;
    y = camera.position.y - point->y;
    z = camera.position.z - point->z;

    distance_squared = x * x + y * y + z * z;
    forward = x * camera_direction.x + y * camera_direction.y + z * camera_direction.z;
    limit = distance_squared * cosine * cosine;
    forward_squared = forward * forward;
    if (forward < 0.0f)
        forward_squared *= -1.0f;
    if (cosine < 0.0f ? forward_squared <= -limit : forward_squared <= limit)
        return 1;
    return 0;
}

s32 view_has_point_or_near(const Vec *point, f32 cosine, f32 near)
{
    f32 x, y, z;
    f32 distance_squared, forward, limit, forward_squared;

    x = camera.position.x - point->x;
    y = camera.position.y - point->y;
    z = camera.position.z - point->z;

    distance_squared = x * x + y * y + z * z;
    if (distance_squared < near * near)
        return 1;

    forward = x * camera_direction.x + y * camera_direction.y + z * camera_direction.z;
    limit = distance_squared * cosine * cosine;
    forward_squared = forward * forward;
    if (forward < 0.0f)
        forward_squared *= -1.0f;
    if (cosine < 0.0f ? forward_squared <= -limit : forward_squared <= limit)
        return 1;
    return 0;
}

s32 view_has_point_xz(const Vec *point, f32 cosine)
{
    f32 x, z;
    f32 distance_squared, forward, limit, forward_squared;

    x = camera.position.x - point->x;
    z = camera.position.z - point->z;

    distance_squared = x * x + z * z;
    forward = x * camera_direction.x + z * camera_direction.z;
    limit = distance_squared * cosine * cosine;
    forward_squared = forward * forward;
    if (forward < 0.0f)
        forward_squared *= -1.0f;
    if (cosine < 0.0f ? forward_squared <= -limit : forward_squared <= limit)
        return 1;
    return 0;
}

s32 view_has_point_xz_or_near(const Vec *point, f32 cosine, f32 near)
{
    f32 x, z;
    f32 distance_squared, forward, limit, forward_squared;

    x = camera.position.x - point->x;
    z = camera.position.z - point->z;

    distance_squared = x * x + z * z;
    if (distance_squared < near * near)
        return 1;

    forward = x * camera_direction.x + z * camera_direction.z;
    limit = distance_squared * cosine * cosine;
    forward_squared = forward * forward;
    if (forward < 0.0f)
        forward_squared *= -1.0f;
    if (cosine < 0.0f ? forward_squared <= -limit : forward_squared <= limit)
        return 1;
    return 0;
}

void job_free_memory(MemoryJob *owner)
{
    heap_free(owner->data);
}

void *job_copy_memory(const void *from, s32 size)
{
    MemoryJob *owner = job_create_last(sizeof(MemoryJob));
    s32 *to;
    s32 i, count;

    owner->job.end = job_free_memory;
    owner->data = heap_alloc(size);
    owner->size = size;
    count = size / 4;
    to = owner->data;
    for (i = 0; i < count; i++)
        *to++ = *((const s32 *)from)++;
    return owner->data;
}

void job_draw_effect(s32 number)
{
    effect_layer_count++;
    if (--effect_layer_budget >= 0) {
        SELECT_LAYER(effect_layer);
    }
    model_draw(number);
    SELECT_LAYER(world_layer);
}
