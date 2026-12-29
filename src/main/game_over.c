#include "translate.h"
#include "game.h"
#include "effect.h"
#include "image.h"
#include "matrix.h"
#include "sound.h"

#define MESSAGE_TIME 145
#define FADE_START 130
#define FADE_TIME 0.4f
#define GAME_OVER_TIME 160

void game_over_start(void)
{
    rom_bank_select(BANK_SCROLL);
    image_free_all();
    game_over_image_load();
    if (ending_missed)
        sound_play(VOICE_GAME_END);
    else
        sound_play(VOICE_GAME_END_CLEARED);
}

s32 game_over_run(s32 time)
{
    if (time < GAME_OVER_TIME) {
        if (time < MESSAGE_TIME)
            game_over_draw(0, 0);
        if (time == FADE_START)
            fade_to_black_start(3, FADE_TIME);
        return 0;
    }
    image_free_all();
    return 1;
}
