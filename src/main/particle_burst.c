#include "translate.h"
#include "camera.h"
#include "task.h"
#include "heap.h"
#include "game.h"
#include "ai.h"
#include "render.h"
#include "vector.h"

#define SHAPE_FRAMES 40
#define DRAG 0.98

typedef struct {
    Vec position;
    Vec velocity;
} Particle;

typedef struct {
    Task task;
    s16 life;
    s16 time;
    s32 count;
    Particle *particles;
} Burst;

extern s32 particle_burst_shapes[];

void particle_burst_run(Burst *burst)
{
    s32 shape;
    Matrix *matrix;
    Particle *particle;
    s32 i;

    if (burst->life <= 0 || (game_flags & GAME_END_EFFECTS)) {
        if (burst->particles)
            heap_free(burst->particles);
        task_delete(burst);
        return;
    }

    burst->life--;
    if (++burst->time > SHAPE_FRAMES - 1)
        shape = particle_burst_shapes[SHAPE_FRAMES - 1];
    else
        shape = particle_burst_shapes[burst->time];

    mat_push_empty();
    mat_load(&camera.heading);
    matrix = mat_current();
    for (i = 0, particle = burst->particles; i < burst->count; i++, particle++) {
        if (!(game_flags & GAME_STOP_EFFECTS)) {
            VEC_INC(particle->position, particle->velocity);
            VEC_SCALE(particle->velocity, DRAG);
            particle->velocity.y -= gravity;
        }
        matrix->pos.x = particle->position.x;
        matrix->pos.y = particle->position.y;
        matrix->pos.z = particle->position.z;
        if (model_limit)
            node_draw_model(shape, 0, 0);
    }
    mat_pop();
}

void particle_burst_end(void)
{
}
