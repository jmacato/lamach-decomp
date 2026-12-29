#include "board.h"
#include "chips.h"

#define STATUS_WORDS 9

extern u32 gfx_status_words[STATUS_WORDS];

u32 *gfx_status_read_all(void)
{
    u32 *words;
    s32 i;

    if (board_state.graphics == 1) {
        for (i = 0; i < STATUS_WORDS; i++)
            gfx_status_words[i] = gfx_register_read(i * 4);
        words = gfx_status_words;
    } else {
        words = 0;
    }
    return words;
}
