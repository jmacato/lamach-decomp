#include "translate.h"
#include "light.h"
#include "task.h"
#include "game.h"

typedef struct {
    Task task;
    f32 fade;
    f32 level;
    s32 time;
} Fade;

#define FADE_TIME 15

void light_fade_in_run(Fade *fade)
{
    if (fade->time >= FADE_TIME || (game_flags & GAME_END_EFFECTS)) {
        light.strength = fade->fade;
        light.ambient = fade->level;
        task_delete(fade);
        return;
    }
    if (!(game_flags & GAME_STOP_EFFECTS)) {
        light.strength = fade->time / FADE_TIME * fade->fade;
        light.ambient = fade->time / FADE_TIME * fade->level;
        fade->time++;
    }
}

void light_fade_in_create(void)
{
    Fade *fade = (Fade *)task_create_last(sizeof(Fade), light_fade_in_run);

    if (fade) {
        fade->fade = light.strength;
        fade->level = light.ambient;
        fade->time = 0;
    }
}
