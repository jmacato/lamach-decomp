#include "translate.h"
#include "prop.h"
#include "heap.h"
#include "task.h"
#include "game.h"
#include "draw.h"
#include "effect.h"
#include "player.h"
#include "sound.h"
#include "stage.h"

typedef struct {
    struct Memory *next;
    u16 life;
    u16 state;
} BonusCar;

#define MODEL_BONUS_CAR 5840

void la_bonus_car_draw(Prop *prop)
{
    if (prop->life > 0) {
        mat_push_unit();
        translate(&prop->position);
        MAT_TURN(prop->rotation);
        model_draw(MODEL_BONUS_CAR);
        mat_pop();
    }
}

void la_bonus_car_update(Prop *prop)
{
    if ((game_flags & GAME_END_EFFECTS) || prop->life <= 0) {
        fragment_burst_create_up(&prop->position, 2.0f);
        score_add(prop->player, 500, &prop->position);
        sound_play(SE_PROP_DESTROY);
        prop->flags = PROP_REMOVE;
    }
}

void la_bonus_car_start(Prop *prop)
{
    BonusCar *car;

    car = heap_alloc(sizeof(BonusCar));
    prop->task.memory = car;
    if (car) {
        car->next = 0;
        car->life = 1000;
        car->state = 0;
    }
}

void la_bonus_car_create(Vehicle *owner)
{
    prop_create_id(1085.7f, 0.0f, 852.4f, 0, 37319, 0, (Actor *)owner, PROP_BONUS_CAR);
}
