#include "translate.h"
#include "enemy.h"
#include "model.h"
#include "camera.h"
#include "layer.h"
#include "render.h"

#define NODE_MAX 384

/* A released node can still be in the picture of the last frame, so it is free one frame later. */
enum { NODE_FREE, NODE_RELEASED, NODE_USED };

extern s32 model_nodes[NODE_MAX];
extern u16 model_node_states[NODE_MAX];
extern u16 model_node_free_list[NODE_MAX];
extern s32 model_node_free_count;
extern s32 model_node_next;

void model_node_clear(void)
{
    s32 i;

    for (i = 0; i < NODE_MAX; i++)
        model_node_states[i] = NODE_FREE;
    model_node_free_count = 0;
    model_node_next = 0;
}

void model_node_init(void)
{
    s32 i;

    mat_push_unit();
    for (i = 0; i < NODE_MAX; i++) {
        model_nodes[i] = matrix_reserve();
        matrix_set(model_nodes[i], 0);
    }
    model_node_clear();
    mat_pop();
}

void model_node_collect(void)
{
    s32 i;

    model_node_next = 0;
    for (i = 0, model_node_free_count = 0; i < NODE_MAX; i++) {
        switch (model_node_states[i]) {
        case NODE_FREE:
            model_node_free_list[model_node_free_count++] = i;
            break;
        case NODE_RELEASED:
            model_node_states[i] = NODE_FREE;
            break;
        }
    }
}

s32 model_node_alloc(void)
{
    s32 node;

    if (model_node_next >= model_node_free_count)
        return -1;
    node = model_node_free_list[model_node_next++];
    model_node_states[node] = NODE_USED;
    return node;
}

s32 model_node_handle(s32 node)
{
    return model_nodes[node];
}

void model_node_set_matrix(s32 node, const Matrix *matrix)
{
    matrix_set(model_nodes[node], matrix);
}

void model_node_free(s32 node)
{
    model_node_states[node] = NODE_RELEASED;
}

void model_node_draw(u32 number, s32 node)
{
    if (number <= model_limit) {
        const ModelEntry *model = &model_table[number];

        node_draw_model_numbered(model->address, model->radius, model_nodes[node]);
    }
}

void model_node_draw_effect(u32 number, s32 node)
{
    effect_layer_count++;
    if (--effect_layer_budget >= 0) {
        SELECT_LAYER(effect_layer);
    }
    if (number <= model_limit) {
        const ModelEntry *model = &model_table[number];

        node_draw_model_numbered(model->address, model->radius, model_nodes[node]);
    }
    SELECT_LAYER(world_layer);
}

void model_node_scale(s32 node, const Matrix *matrix, f32 size)
{
    mat_push_unit();
    mat_load(matrix);
    mat_scale(size, size, size);
    model_node_set_matrix(node, 0);
    mat_pop();
}

void model_node_move(s32 node, Matrix *matrix, const Vec *offset)
{
    mat_push_unit();
    mat_translate(offset->x, offset->y, offset->z);
    mat_multiply(matrix);
    mat_store(matrix);
    model_node_set_matrix(node, 0);
    mat_pop();
}

void model_node_rotate(s32 node, Matrix *matrix, s32 x, s32 y, s32 z)
{
    mat_push_unit();
    mat_rotate_z(z);
    mat_rotate_x(x);
    mat_rotate_y(y);
    mat_multiply(matrix);
    mat_store(matrix);
    model_node_set_matrix(node, 0);
    mat_pop();
}
