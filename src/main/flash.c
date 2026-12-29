#include "translate.h"
#include "camera.h"
#include "task.h"
#include "game.h"
#include "layer.h"
#include "light.h"

typedef struct {
    Task task;
    s32 node;
    u16 hidden;
    s16 frame;
    u16 spare;
    u16 done;
} Flash;

const s32 flash_models[8] = {
    5821, 5823, 5824, 5825, 5826, 5827, 5828, 5829,
};

void flash_run(Flash *flash)
{
    if ((game_flags & GAME_END_ENEMIES) || flash->done) {
        model_node_free(flash->node);
        task_delete(flash);
        return;
    }
    SELECT_LAYER(layer_flash);
    if (flash->frame > 0 && flash_room-- > 0 && !flash->hidden)
        model_node_draw(flash_models[flash->frame], flash->node);
    flash_count++;
    SELECT_LAYER(world_layer);
    if (!(game_flags & GAME_STOP_ENEMIES)) {
        flash->frame++;
        if (!flash->hidden && flash->frame >= COUNT(flash_models))
            flash->done = 1;
    }
}

void flash_create(Matrix *matrix, s32 hidden)
{
    s32 node = model_node_alloc();
    Flash *flash;

    if (node >= 0) {
        flash = (Flash *)task_create_last(sizeof(Flash), flash_run);
        if (flash) {
            mat_push_empty();
            mat_load(&camera.matrix);
            mat_multiply(matrix);
            flash->hidden = hidden;
            flash->frame = -1;
            flash->spare = 0;
            flash->done = 0;
            flash->node = node;
            model_node_set_matrix(node, 0);
            mat_pop();
        } else {
            model_node_free(node);
        }
    }
}
