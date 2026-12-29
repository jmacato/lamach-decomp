#include "translate.h"
#include "task.h"
#include "game.h"
#include "effect.h"

typedef struct {
    Vec position;
    s32 start;
    s32 end;
    f32 size;
} SmokePlace;

typedef struct {
    Task task;
    SmokePlace *places;
    u16 count;
    u16 time;
} SmokeTask;

Vec stage_smoke_up = { 0.0f, 1.0f, 0.0f };

void stage_smoke_run(SmokeTask *smoke)
{
    s32 i;

    if (game_flags & GAME_END_VEHICLES) {
        task_delete(smoke);
        return;
    }
    if (!(game_flags & GAME_STOP_EFFECTS)) {
        if (smoke->places) {
            for (i = 0; i < smoke->count; i++) {
                if (smoke->places[i].start == smoke->time)
                    smoke_column_create(&smoke->places[i].position, &stage_smoke_up, smoke->places[i].size,
                        smoke->places[i].end - smoke->places[i].start);
            }
        }
        smoke->time++;
    }
}

SmokePlace la_smoke_places[] = {
    { { -1412.0f, 0.0f, -882.0f }, 2, 3000, 0.8f },
    { { -801.0f, 0.0f, -838.5f }, 2, 3000, 0.7f },
    { { -1054.0f, -0.5f, -703.0f }, 2, 3000, 0.7f },
    { { -1166.5f, 10.0f, -493.0f }, 2, 3000, 0.6f },
    { { -1195.0f, -0.5f, -733.0f }, 2, 3000, 0.8f },
    { { -1014.0f, -0.5f, -840.0f }, 2, 3000, 0.7f },
};
SmokePlace alcatraz_smoke_places[] = {
    { { -1250.0f, 231.0f, -565.5f }, 6000, 12000, 1.0f },
    { { -1050.0f, 270.0f, -565.5f }, 6000, 12000, 1.1f },
    { { -800.0f, 230.0f, -565.5f }, 6000, 12000, 1.1f },
    { { -550.0f, 270.0f, -565.5f }, 6000, 12000, 1.2f },
    { { -825.0f, 138.0f, -918.0f }, 6000, 12000, 1.3f },
    { { -1103.0f, 105.0f, -886.0f }, 6000, 12000, 1.0f },
    { { -768.5f, 105.0f, -616.0f }, 6000, 12000, 1.0f },
};

void stage_smoke_create(void)
{
    SmokeTask *smoke = (SmokeTask *)task_create_last(sizeof(SmokeTask), stage_smoke_run);

    if (smoke) {
        switch (stage_number) {
        case STAGE_LOS_ANGELES:
            smoke->places = la_smoke_places;
            smoke->count = COUNT(la_smoke_places);
            break;
        case STAGE_ALCATRAZ:
            smoke->places = alcatraz_smoke_places;
            smoke->count = COUNT(alcatraz_smoke_places);
            break;
        case STAGE_LAS_VEGAS:
        case STAGE_VALLEY_OF_FIRE:
        case STAGE_YOSEMITE:
        case STAGE_TEST:
            smoke->places = 0;
            smoke->count = 0;
            break;
        }
        smoke->time = 0;
    }
}
