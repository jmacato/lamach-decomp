#include "menu.h"
#include "pad.h"
#include "settings.h"
#include "coin.h"
#include "game.h"
#include "heap.h"
#include "system.h"
#include "task.h"
#include "text.h"

/* The first four axes of the control board. */
enum {
    AXIS_GUN_1_X,
    AXIS_GUN_2_X,
    AXIS_GUN_1_Y,
    AXIS_GUN_2_Y
};

extern GunRanges *aim_set_ranges;

const Label aim_set_lines[] = {
    { 28, 5, 0, "AIM SET\n" },
    { 21, 20, 0, "PULL 1P OR 2P TRIGGER\n" },
    { 20, 21, 0, "TO START 1P OR 2P AIMSET\n" },
};

#define RESET_RANGE(n) \
    aim_set_ranges->gun[n].max_y = 0; \
    aim_set_ranges->gun[n].max_x = 0; \
    aim_set_ranges->gun[n].min_y = 255; \
    aim_set_ranges->gun[n].min_x = 255; \
    settings_changed = 1;

#define WIDEN_RANGE(n, x_axis, y_axis) \
    if (aim_set_ranges->gun[n].max_y < axes[y_axis].now) \
        aim_set_ranges->gun[n].max_y = axes[y_axis].now; \
    if (aim_set_ranges->gun[n].min_y > axes[y_axis].now) \
        aim_set_ranges->gun[n].min_y = axes[y_axis].now; \
    if (aim_set_ranges->gun[n].max_x < axes[x_axis].now) \
        aim_set_ranges->gun[n].max_x = axes[x_axis].now; \
    if (aim_set_ranges->gun[n].min_x > axes[x_axis].now) \
        aim_set_ranges->gun[n].min_x = axes[x_axis].now;

s32 aim_set_run(s32 first)
{
    s32 i;

    if (first) {
        labels_draw(aim_set_lines, COUNT(aim_set_lines));
        menu_draw_label(LABEL_EXIT);
        aim_set_ranges = &game_settings.ranges;
    } else {
        if (system_pad.pressed & PAD_TEST)
            return 1;

        if (pads[0].held & PAD_TRIGGER) {
            RESET_RANGE(0)
        } else if (pads[1].held & PAD_TRIGGER) {
            RESET_RANGE(1)
        }
        WIDEN_RANGE(0, AXIS_GUN_1_X, AXIS_GUN_1_Y)
        WIDEN_RANGE(1, AXIS_GUN_2_X, AXIS_GUN_2_Y)

        text_locate(27, 23);
        text_printf("1P X:%d  ", axes[AXIS_GUN_1_X].now);
        text_locate(27, 24);
        text_printf("   Y:%d  ", axes[AXIS_GUN_1_Y].now);
        text_locate(27, 25);
        text_printf("2P X:%d  ", axes[AXIS_GUN_2_X].now);
        text_locate(27, 26);
        text_printf("   Y:%d  ", axes[AXIS_GUN_2_Y].now);

        for (i = 0; i <= 1; i++) {
            text_locate(20, i * 2 + 29);
            text_printf("%dP X Max:%d  Min:%d  ",
                i + 1, aim_set_ranges->gun[i].max_x, aim_set_ranges->gun[i].min_x);
            text_locate(20, i * 2 + 30);
            text_printf("   Y Max:%d  Min:%d  ",
                aim_set_ranges->gun[i].max_y, aim_set_ranges->gun[i].min_y);
        }
    }
    return 0;
}

void game_main(void)
{
    heap_init((Block *)heap_start, (s32)heap_size);
    run_flags = 0;
    coin_event = 0;
    frame_set_interval(1);
    task_count = heap_used = 0;
    for (;;)
        game_loop();
}
