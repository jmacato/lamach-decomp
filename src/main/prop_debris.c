#include "translate.h"
#include "task.h"
#include "game.h"
#include "draw.h"
#include "prop.h"
#include "vector.h"
#include "matrix.h"

#define PIECES 12
#define PIECES_MAX 72
#define LIFE 600
#define GRAVITY 0.007540781779008926
#define GROUND 1.0f

#define MODEL_PIECE 1185

/* Pieces that land here fly up again. */
#define LIFT_MIN_X -90.0
#define LIFT_MAX_X 100.0
#define LIFT_MIN_Z 2350.0
#define LIFT_MAX_Z 2550.0
#define LIFT_TIME 30

#define MOVE_PIECE(debris, i) \
    VEC_INC(debris->rotation[i], debris->spin[i]); \
    debris->rotation[i].x &= 0xFFFF; \
    debris->rotation[i].y &= 0xFFFF; \
    debris->rotation[i].z &= 0xFFFF; \
    VEC_INC(debris->position[i], debris->speed[i])

typedef struct {
    Task task;
    Vec position[PIECES];
    Vec speed[PIECES];
    Angles rotation[PIECES];
    Angles spin[PIECES];
    u8 moving[PIECES];
    s8 lift[PIECES];
    f32 scale;
    u16 number;
    u8 falling;
    s16 life;
    u16 frame;
} Debris;

extern u16 prop_debris_piece_count;
extern u16 prop_debris_next_number;
extern u16 prop_debris_oldest_number;

void prop_debris_run(Debris *debris)
{
    s32 i;

    if (debris->number == prop_debris_oldest_number && prop_debris_piece_count > PIECES_MAX) {
        prop_debris_piece_count -= PIECES;
        prop_debris_oldest_number++;
        task_delete(debris);
        return;
    }

    if ((game_flags & GAME_END_EFFECTS) || debris->life == 0) {
        if (debris->number == prop_debris_oldest_number)
            prop_debris_oldest_number++;
        task_delete(debris);
        prop_debris_piece_count -= PIECES;
        return;
    }

    if (!(game_flags & GAME_STOP_EFFECTS)) {
        for (i = 0; i < PIECES; i++) {
            if (debris->lift[i] > 0) {
                debris->speed[i].y += GRAVITY / 2.0;
                debris->speed[i].x *= 1.06;
                debris->speed[i].z *= 1.06;
                MOVE_PIECE(debris, i);
                debris->lift[i]--;
            } else if (debris->position[i].y > 1.01 || debris->speed[i].y > 0.0) {
                if (VEC_DOT(debris->speed[i], debris->speed[i]) > 1e-5 && !debris->falling) {
                    VEC_SCALE(debris->speed[i], 0.8);
                } else {
                    debris->speed[i].y -= GRAVITY;
                    debris->falling = 1;
                }
                if (debris->speed[i].z * debris->speed[i].z > 1e-5)
                    debris->spin[i].x = (debris->spin[i].x + 48) & 0xFFFF;
                MOVE_PIECE(debris, i);
            } else if (debris->moving[i] == 1) {
                if (debris->position[i].z > LIFT_MIN_Z && debris->position[i].z < LIFT_MAX_Z
                    && debris->position[i].x > LIFT_MIN_X && debris->position[i].x < LIFT_MAX_X) {
                    debris->lift[i] = LIFT_TIME;
                    debris->speed[i].y = 0.0f;
                    debris->speed[i].x = -0.05f;
                    debris->speed[i].z = 0.05f;
                } else {
                    debris->moving[i] = 0;
                    debris->rotation[i].x = 0;
                    debris->rotation[i].z = 0;
                    debris->position[i].y = GROUND;
                }
            }
        }
        debris->life--;
        debris->frame++;
    }

    for (i = 0; i < PIECES; i++) {
        mat_push_unit();
        TRANSLATE(debris->position[i]);
        if (debris->rotation[i].y)
            mat_rotate_y(debris->rotation[i].y);
        if (debris->rotation[i].z)
            mat_rotate_z(debris->rotation[i].z);
        if (debris->rotation[i].x)
            mat_rotate_x(debris->rotation[i].x);
        mat_scale(debris->scale, debris->scale, debris->scale);
        model_draw(MODEL_PIECE);
        mat_pop();
    }
}

void prop_debris_create(Vec *place)
{
    Debris *debris;
    Vec speed;
    s32 i, turn;

    debris = (Debris *)task_create_last(sizeof(Debris), prop_debris_run);
    if (!debris)
        return;
    for (i = 0; i < PIECES; i++) {
        speed.y = random_next() / 16384.0 * 5.0;
        speed.x = (random_next() - 16384) / 8196.0 * 5.0;
        speed.z = (random_next() - 16384) / 8196.0 * 5.0;
        turn = (random_next() / 4 - 8192) & 0xFFFF;
        debris->speed[i] = speed;
        debris->falling = 0;
        debris->position[i] = *place;
        debris->rotation[i].x = 0;
        debris->rotation[i].y = (s16)atan2_angle(-speed.x, speed.z);
        debris->rotation[i].z = turn;
        debris->spin[i].x = 0;
        debris->spin[i].y = 0;
        debris->spin[i].z = 0;
        debris->moving[i] = 1;
        debris->lift[i] = 0;
    }

    debris->scale = 1.0f;
    debris->life = LIFE;
    debris->frame = 0;
    debris->number = prop_debris_next_number;
    prop_debris_next_number++;
    prop_debris_piece_count += PIECES;
}

void prop_debris_reset(void)
{
    prop_debris_piece_count = 0;
    prop_debris_next_number = prop_debris_oldest_number = 0;
}

void prop_debris_init(void)
{
    prop_debris_reset();
}
