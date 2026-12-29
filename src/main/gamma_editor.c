#include "translate.h"
#include "asm.h"
#include "gamma.h"
#include "pad.h"
#include "game.h"
#include "audit.h"
#include "camera.h"
#include "layer.h"
#include "light.h"
#include "menu.h"
#include "render.h"
#include "text.h"

enum { CHANNEL_RED, CHANNEL_GREEN, CHANNEL_BLUE, CHANNELS };

enum { SCALE_NORMAL, SCALE_ZOOM2, SCALE_ZOOM4, SCALE_ZOOM8, SCALE_POLYGON };

enum { DRAW_CURVE = 1, DRAW_CURSOR = 2 };

enum {
    TEXT_TITLE,
    TEXT_MODE,
    TEXT_COLOR,
    TEXT_COLORS,
    TEXT_SCALE = 6,
    TEXT_SCALES,
    TEXT_SLEEP = 12,
    TEXT_SLEEPS,
    TEXT_COMMAND = 15,
    TEXT_SPLINE,
    TEXT_DIRECT,
    TEXT_COPY,
    TEXT_SAVE = 21,
    TEXT_LOAD,
    TEXT_LINEAR,
    TEXT_DATA,
    TEXT_ARROW,
    TEXT_CARET,
    TEXT_COUNT
};

enum {
    COMMAND_COLOR,
    COMMAND_SCALE,
    COMMAND_SLEEP,
    COMMAND_SPLINE,
    COMMAND_DIRECT,
    COMMAND_COPY1,
    COMMAND_COPY2,
    COMMAND_SAVE,
    COMMAND_LOAD,
    COMMAND_LINEAR,
    COMMAND_DATA
};

enum { STATE_SAVE = -1, STATE_SELECT, STATE_FORWARD, STATE_BACK };

enum { SPLINE_COLORS, SPLINE_CONFIRM, SPLINE_SELECT, SPLINE_EDIT, SPLINE_DELETE = 10 };

enum { DIRECT_CONFIRM, DIRECT_EDIT };

enum { COPY_CONFIRM, COPY_EXECUTE, COPY_DONE };

enum { BANK_COLORS, BANK_SELECT, BANK_CONFIRM, BANK_EXECUTE, BANK_DONE, BANK_DELETE = 10 };

enum { LINEAR_COLORS, LINEAR_CONFIRM, LINEAR_EXECUTE, LINEAR_DONE };

enum { ANSWER_NO, ANSWER_YES };

enum { CHOICE_SAVE, CHOICE_NO, CHOICE_YES };

enum { ROW_SCALE = -2, ROW_SLEEP = -1, ROW_LAST = 9 };

enum { HELD_UP, HELD_DOWN, HELD_RIGHT, HELD_LEFT, HELD_OK, HELD_CANCEL, HELD_COUNT };

enum { POINT_FREE = -2, POINT_USED = -1 };

#define LEVELS 256
#define POINTS 32
#define BANKS 6
#define NO_BANK BANKS
#define NO_ROW (-10)
#define DONE_TIME 120
#define BACKUP_BANKS 5314
#define BACKUP_BANKS_CRC (BACKUP_BANKS + sizeof(Banks))

#define MENU_X 44
#define GRAPH_X 10
#define GRAPH_BOTTOM 40

#define KEY_OK PAD_BUTTON1
#define KEY_CANCEL PAD_BUTTON3

typedef struct {
    u8 curves[BANKS][CHANNELS][LEVELS];
    u8 points[BANKS][CHANNELS][POINTS];
    u8 counts[BANKS][CHANNELS];
    u8 used[BANKS][CHANNELS];
    u8 saved[CHANNELS];
    u8 loaded[CHANNELS];
} Banks;

extern const char gamma_caret_text[];
extern f64 gamma_spline_steps[POINTS];
extern f64 gamma_spline_diagonal[POINTS];
extern f64 gamma_spline_x[POINTS];
extern f64 gamma_spline_y[POINTS];
extern f64 gamma_spline_z[POINTS];
extern s32 gamma_spline_frames;
extern s32 gamma_spline_held;
extern s32 gamma_drag_x;
extern s32 gamma_drag_value;
extern s32 gamma_undo_x;
extern s32 gamma_undo_value;
extern s32 gamma_direct_keys[4];
extern s32 gamma_bank_used[BANKS];
extern u8 gamma_curves[CHANNELS][LEVELS];
extern u8 gamma_points[CHANNELS][POINTS];
extern s32 gamma_point_count[CHANNELS];
extern s32 gamma_mode;
extern u16 gamma_banks_crc;
extern Banks gamma_banks;

#define COUNT_KEY(key, time, idle) \
    if (pads[1].held & key) { \
        time++; \
    } else { \
        time = -1; \
        idle++; \
    }

#define REPEATS(held, time, rate) \
    (((held) <= 60 && (time) % (rate) == 0) || ((held) > 60 && (time) > 1))

#define FIND_FREE_POINT(in_range, position) \
    if (in_range) { \
        for (j = 0; j <= gamma_point_count[gamma_channel]; j++) { \
            if (gamma_points[gamma_channel][j] == position) { \
                j = POINT_USED; \
                break; \
            } \
        } \
        if (j != POINT_USED) { \
            gamma_cursor = position; \
            j = POINT_FREE; \
            break; \
        } \
    }

#define COPY_TO_OTHERS(from) \
    from = gamma_channel; \
    if (from != CHANNEL_RED) { \
        gamma_channel = CHANNEL_RED; \
        gamma_curve_copy_from(from); \
    } \
    if (from != CHANNEL_GREEN) { \
        gamma_channel = CHANNEL_GREEN; \
        gamma_curve_copy_from(from); \
    } \
    if (from != CHANNEL_BLUE) { \
        gamma_channel = CHANNEL_BLUE; \
        gamma_curve_copy_from(from); \
    } \
    gamma_channel = from;

#define SET_LEVEL(channel, level) \
    gamma_banks.curves[0][channel][i] = gamma_curves[channel][i] = (level)
#define SET_POINT(channel, point, x) \
    gamma_banks.points[0][channel][point] = gamma_points[channel][point] = (x)
#define SET_COUNT(channel, last) \
    gamma_point_count[channel] = gamma_banks.counts[0][channel] = (last)
#define LINE_X(v) (gamma_graph_left + (gamma_graph_right - gamma_graph_left) * (f32)(v) / 255.0)
#define LINE_Y(v) (gamma_graph_bottom + (gamma_graph_top - gamma_graph_bottom) * (f32)(v) / 255.0)
#define DRAW_LINE() \
    middle_x = (x0 + x1) / 2.0f; \
    middle_y = (y0 + y1) / 2.0f; \
    dx = x1 - middle_x; \
    dy = y1 - middle_y; \
    length = FAST_SQRT(dx * dx + dy * dy); \
    if (!(length < 0.0001)) { \
        mat_push_unit(); \
        mat_translate(middle_x * 100.0f, middle_y * 100.0f, 100.0f); \
        mat_rotate_z_sin_cos(-dy / length, dx / length); \
        mat_scale(length * 100.0 / 10.0, gamma_line_width * 0.7f, 1.0f); \
        node_draw_model(shape_addresses[line_models[kind]], 0, 0); \
        mat_pop(); \
    }

void gamma_banks_save(void)
{
    backup_write(&gamma_banks, BACKUP_BANKS, sizeof(Banks));
    gamma_banks_crc = crc16(&gamma_banks, sizeof(Banks), 0);
    backup_write(&gamma_banks_crc, BACKUP_BANKS_CRC, sizeof(gamma_banks_crc));
}

void gamma_banks_init(void)
{
    int i;

    backup_read(BACKUP_BANKS, &gamma_banks, sizeof(Banks));
    backup_read(BACKUP_BANKS_CRC, &gamma_banks_crc, sizeof(gamma_banks_crc));
    if (gamma_mode) {
        for (i = 0; i < LEVELS; i++) {
            SET_LEVEL(CHANNEL_RED, gamma_bright[i].red);
            SET_LEVEL(CHANNEL_GREEN, gamma_bright[i].green);
            SET_LEVEL(CHANNEL_BLUE, gamma_bright[i].blue);
        }
        SET_POINT(CHANNEL_RED, 0, 0);
        SET_POINT(CHANNEL_RED, 1, 9);
        SET_POINT(CHANNEL_RED, 2, 131);
        SET_POINT(CHANNEL_RED, 3, 192);
        SET_POINT(CHANNEL_RED, 4, 255);
        SET_POINT(CHANNEL_RED, 5, 0);
        SET_POINT(CHANNEL_GREEN, 0, 0);
        SET_POINT(CHANNEL_GREEN, 1, 32);
        SET_POINT(CHANNEL_GREEN, 2, 128);
        SET_POINT(CHANNEL_GREEN, 3, 191);
        SET_POINT(CHANNEL_GREEN, 4, 255);
        SET_POINT(CHANNEL_GREEN, 5, 0);
        SET_POINT(CHANNEL_BLUE, 0, 0);
        SET_POINT(CHANNEL_BLUE, 1, 7);
        SET_POINT(CHANNEL_BLUE, 2, 65);
        SET_POINT(CHANNEL_BLUE, 3, 127);
        SET_POINT(CHANNEL_BLUE, 4, 191);
        SET_POINT(CHANNEL_BLUE, 5, 255);
        SET_COUNT(CHANNEL_RED, 4);
        SET_COUNT(CHANNEL_GREEN, 4);
        SET_COUNT(CHANNEL_BLUE, 5);
    } else {
        for (i = 0; i < LEVELS; i++) {
            SET_LEVEL(CHANNEL_RED, gamma_normal[i].red);
            SET_LEVEL(CHANNEL_GREEN, gamma_normal[i].green);
            SET_LEVEL(CHANNEL_BLUE, gamma_normal[i].blue);
        }
        SET_POINT(CHANNEL_RED, 0, 0);
        SET_POINT(CHANNEL_RED, 1, 4);
        SET_POINT(CHANNEL_RED, 2, 28);
        SET_POINT(CHANNEL_RED, 3, 121);
        SET_POINT(CHANNEL_RED, 4, 188);
        SET_POINT(CHANNEL_RED, 5, 255);
        SET_POINT(CHANNEL_GREEN, 0, 0);
        SET_POINT(CHANNEL_GREEN, 1, 4);
        SET_POINT(CHANNEL_GREEN, 2, 28);
        SET_POINT(CHANNEL_GREEN, 3, 121);
        SET_POINT(CHANNEL_GREEN, 4, 188);
        SET_POINT(CHANNEL_GREEN, 5, 255);
        SET_POINT(CHANNEL_BLUE, 0, 0);
        SET_POINT(CHANNEL_BLUE, 1, 4);
        SET_POINT(CHANNEL_BLUE, 2, 28);
        SET_POINT(CHANNEL_BLUE, 3, 121);
        SET_POINT(CHANNEL_BLUE, 4, 188);
        SET_POINT(CHANNEL_BLUE, 5, 255);
        SET_COUNT(CHANNEL_RED, 5);
        SET_COUNT(CHANNEL_GREEN, 5);
        SET_COUNT(CHANNEL_BLUE, 5);
    }

    gamma_banks.used[0][0] = gamma_banks.used[0][1] = gamma_banks.used[0][2] = 1;
    gamma_banks.saved[0] = gamma_banks.saved[1] = gamma_banks.saved[2] = 0;
    gamma_banks.loaded[0] = gamma_banks.loaded[1] = gamma_banks.loaded[2] = NO_BANK;

    for (i = 1; i < BANKS; i++)
        gamma_banks.used[i][0] = gamma_banks.used[i][1] = gamma_banks.used[i][2] = 0;
    gamma_banks_save();
}

void gamma_curve_set_linear(s32 channel)
{
    s32 i;

    for (i = 0; i < LEVELS; i++)
        gamma_curves[channel][i] = i;
    gamma_point_count[channel] = 2;
    gamma_points[channel][0] = 0;
    gamma_points[channel][2] = 128;
    gamma_points[channel][1] = 255;
}

s32 gamma_channel = CHANNEL_RED;

void gamma_curve_copy_from(s32 from)
{
    s32 i;

    for (i = 0; i < POINTS; i++)
        gamma_points[gamma_channel][i] = gamma_points[from][i];
    gamma_point_count[gamma_channel] = gamma_point_count[from];
    for (i = 0; i < LEVELS; i++)
        gamma_curves[gamma_channel][i] = gamma_curves[from][i];
}

void gamma_bank_save(s32 channel, s32 bank)
{
    s32 i;

    for (i = 0; i < POINTS; i++)
        gamma_banks.points[bank][channel][i] = gamma_points[channel][i];
    gamma_banks.counts[bank][channel] = gamma_point_count[channel];
    for (i = 0; i < LEVELS; i++)
        gamma_banks.curves[bank][channel][i] = gamma_curves[channel][i];
    gamma_banks.saved[channel] = bank;
    gamma_banks_save();
}

void gamma_bank_load(s32 channel, s32 bank)
{
    s32 i;

    for (i = 0; i < POINTS; i++)
        gamma_points[channel][i] = gamma_banks.points[bank][channel][i];
    gamma_point_count[channel] = gamma_banks.counts[bank][channel];
    for (i = 0; i < LEVELS; i++)
        gamma_curves[channel][i] = gamma_banks.curves[bank][channel][i];
    gamma_banks.loaded[channel] = bank;
}

void gamma_spline_solve(f64 *x, f64 *y, f64 *z, s32 count)
{
    s32 i;
    f64 ratio;

    z[0] = 0;
    z[count - 1] = 0;
    for (i = 0; i < count - 1; i++) {
        gamma_spline_steps[i] = x[i + 1] - x[i];
        gamma_spline_diagonal[i + 1] = (y[i + 1] - y[i]) / gamma_spline_steps[i];
    }
    z[1] = gamma_spline_diagonal[2] - gamma_spline_diagonal[1] - gamma_spline_steps[0] * z[0];
    gamma_spline_diagonal[1] = 2 * (x[2] - x[0]);
    for (i = 1; i < count - 2; i++) {
        ratio = gamma_spline_steps[i] / gamma_spline_diagonal[i];
        z[i + 1] = gamma_spline_diagonal[i + 2] - gamma_spline_diagonal[i + 1] - z[i] * ratio;
        gamma_spline_diagonal[i + 1] = 2 * (x[i + 2] - x[i]) - ratio * gamma_spline_steps[i];
    }
    z[count - 2] -= gamma_spline_steps[count - 2] * z[count - 1];
    for (i = count - 2; i > 0; i--)
        z[i] = (z[i] - gamma_spline_steps[i] * z[i + 1]) / gamma_spline_diagonal[i];
}

s32 gamma_scale = SCALE_POLYGON;
u8 gamma_cursor = 0;
s32 gamma_point_row = 0;
s32 gamma_sleep_enemies = 0;
s32 gamma_edit_all = 0;
char *gamma_text[TEXT_COUNT] = {
    "Gamma curve Editer", "<Mode>", " Color : ", "RED", "GREEN", "BLUE", " Scale : ", "NORMAL",
    "ZOOMx2", "ZOOMx4", "ZOOMx8", "POLYGON", " SleepEmy : ", "OFF", "ON", "<Command>",
    " Spline edit", " Direct edit", " Copy from Red", " Copy from Green", " Copy from Blue",
    " Save data", " Load data", " Set to Liner", " Display Data", "->", "^^^",
};

f64 gamma_spline_value(f64 place, f64 *x, f64 *y, f64 *z, s32 count)
{
    s32 i = 0, last = count - 1, middle;
    f64 step, offset;

    while (i < last) {
        middle = (i + last) / 2;
        if (x[middle] < place)
            i = middle + 1;
        else
            last = middle;
    }
    if (i > 0)
        i--;
    step = x[i + 1] - x[i];
    offset = place - x[i];
    return (((z[i + 1] - z[i]) * offset / step + z[i] * 3.0) * offset
        + ((y[i + 1] - y[i]) / step - (z[i] * 2.0 + z[i + 1]) * step)) * offset + y[i];
}

void gamma_spline_apply(void)
{
    u8 keys[POINTS];
    s32 i, j, index;
    u32 low;
    f64 value;

    for (i = 0; i <= gamma_point_count[gamma_channel]; i++)
        keys[i] = gamma_points[gamma_channel][i];
    for (i = 0; i <= gamma_point_count[gamma_channel]; i++) {
        low = 255;
        index = -1;
        for (j = i; j <= gamma_point_count[gamma_channel]; j++) {
            if (keys[j] < low) {
                low = keys[j];
                index = j;
            }
        }
        if (index != -1) {
            keys[index] = keys[i];
            keys[i] = low;
        }
    }

    for (i = 0; i <= gamma_point_count[gamma_channel]; i++) {
        gamma_spline_x[i] = keys[i];
        gamma_spline_y[i] = gamma_curves[gamma_channel][(s32)gamma_spline_x[i]];
    }

    gamma_spline_solve(gamma_spline_x, gamma_spline_y, gamma_spline_z, gamma_point_count[gamma_channel] + 1);

    for (i = 0; i < LEVELS; i++) {
        value = gamma_spline_value(i, gamma_spline_x, gamma_spline_y, gamma_spline_z,
            gamma_point_count[gamma_channel] + 1);
        if (value > 255.0)
            value = 255.0;
        else if (value < 0.0)
            value = 0.0;
        gamma_curves[gamma_channel][i] = value;
    }

    for (i = 0; i <= gamma_point_count[gamma_channel]; i++)
        gamma_curves[gamma_channel][keys[i]] = gamma_spline_y[i];
}

f32 gamma_graph_left = -0.25f;
f32 gamma_graph_bottom = -0.19f;
f32 gamma_graph_right = 0.11f;
f32 gamma_graph_top = 0.17f;
f32 gamma_line_width = 2.0f;

void gamma_curve_draw_lines(s32 flags)
{
    f32 x, y, x0, y0, x1, y1, middle_x, middle_y, dx, dy, length;
    s32 layer, kind, i, j, column, row;

    switch (gamma_channel) {
    case CHANNEL_RED:
        kind = 1;
        break;
    case CHANNEL_GREEN:
        kind = 3;
        break;
    case CHANNEL_BLUE:
        kind = 0;
        break;
    default:
        kind = 2;
        break;
    }

    layer = layer_create(350);
    SELECT_LAYER(layer);
    layer_set_mode(3, 0, 0, 0);
    layer_set_view(0.0f, 0.0f, 496.0f, 384.0f, 0.33859387f, -0.33859387f, 0.2617994f, -0.2617994f);
    y = -1000.0f;
    x = -1000.0f;
    row = -1;
    column = -1;

    for (i = 0; i < 255; i++) {
        x0 = LINE_X(i);
        x1 = LINE_X(i + 1);
        y0 = LINE_Y(gamma_curves[gamma_channel][i]);
        y1 = LINE_Y(gamma_curves[gamma_channel][i + 1]);
        if ((flags & DRAW_CURSOR) && gamma_cursor == i) {
            x = x0;
            y = y0;
            column = i / 8;
            row = gamma_curves[gamma_channel][i] / 8;
        }
        DRAW_LINE();
    }

    i = 255;
    if ((flags & DRAW_CURSOR) && gamma_cursor == 255) {
        x0 = LINE_X(i);
        y0 = LINE_Y(gamma_curves[gamma_channel][i]);
        x = x0;
        y = y0;
        column = i / 8;
        row = gamma_curves[gamma_channel][i] / 8;
    }

    if (x > -800.0) {
        kind = 2;
        if (column < 16)
            text_locate(column + GRAPH_X + 2, GRAPH_BOTTOM - row);
        else
            text_locate(column, GRAPH_BOTTOM - row);
        text_printf("[%3d,%3d]", gamma_cursor, gamma_curves[gamma_channel][gamma_cursor]);
        for (i = 0; i < 2; i++) {
            x0 = x;
            y0 = y;
            x1 = x0;
            y1 = y0;
            if (i == 0) {
                x0 -= 0.015;
                x1 += 0.015;
            } else {
                y0 -= 0.015;
                y1 += 0.015;
            }
            DRAW_LINE();
        }
    }

    if (gamma_point_count[gamma_channel]) {
        for (i = 0; i <= gamma_point_count[gamma_channel]; i++) {
            x = LINE_X(gamma_points[gamma_channel][i]);
            y = LINE_Y(gamma_curves[gamma_channel][gamma_points[gamma_channel][i]]);
            for (j = 0; j < 2; j++) {
                x0 = x;
                y0 = y;
                x1 = x0;
                y1 = y0;
                if (j == 0) {
                    x0 -= 0.005;
                    x1 += 0.005;
                } else {
                    y0 -= 0.005;
                    y1 += 0.005;
                }
                DRAW_LINE();
            }
        }
    }

    SELECT_LAYER(world_layer);
}

s32 gamma_view_left = 0;
s32 gamma_view_bottom = 0;
s32 gamma_view_unused = 0;

void gamma_curve_draw_text(s32 scale, s32 flags)
{
    s32 zoom;
    s32 left;
    s32 bottom;
    s32 column;
    s32 row;
    s32 i;
    s32 j;
    s32 value;

    switch (scale) {
    case 2:
        zoom = 4;
        break;
    case 4:
        zoom = 2;
        break;
    case 8:
        zoom = 1;
        break;
    case 0:
    case 1:
    default:
        zoom = 8;
        break;
    }

    while (gamma_view_left + zoom * 8 > gamma_cursor)
        gamma_view_left--;
    while (gamma_view_left + zoom * 24 < gamma_cursor)
        gamma_view_left++;
    while (gamma_view_bottom + zoom * 8 > gamma_curves[gamma_channel][gamma_cursor])
        gamma_view_bottom--;
    while (gamma_view_bottom + zoom * 24 < gamma_curves[gamma_channel][gamma_cursor])
        gamma_view_bottom++;
    if (gamma_view_left < 0) {
        left = 0;
    } else {
        if (gamma_view_left > (value = 256 - zoom * 32))
            left = value;
        else
            left = gamma_view_left;
    }

    if (gamma_view_bottom < 0) {
        bottom = 0;
    } else {
        if (gamma_view_bottom > (value = 256 - zoom * 32))
            bottom = value;
        else
            bottom = gamma_view_bottom;
    }

    text_locate(6, 9);
    text_printf("%3d", bottom + zoom * 32 - 1);
    text_locate(6, GRAPH_BOTTOM);
    text_printf("%3d", bottom);
    text_locate(8, 42);
    text_printf("%3d", left);
    text_locate(40, 42);
    text_printf("%3d", left + zoom * 32 - 1);
    if (scale) {
        column = -2;
        row = 0;
        for (i = 0; i < 32; i++) {
            value = 0;
            for (j = 0; j < zoom; j++) {
                value += gamma_curves[gamma_channel][left + i * zoom + j];
                if ((flags & DRAW_CURSOR) && gamma_cursor == left + i * zoom + j)
                    column = -1;
            }
            value = GRAPH_BOTTOM - (value / zoom - bottom) / zoom;
            if (value >= 9 && value <= GRAPH_BOTTOM) {
                if (column == -1) {
                    row = value;
                    column = i;
                } else {
                    text_locate(GRAPH_X + i, value);
                    switch (gamma_channel) {
                    case CHANNEL_RED:
                        text_printf("r");
                        break;
                    case CHANNEL_GREEN:
                        text_printf("g");
                        break;
                    case CHANNEL_BLUE:
                        text_printf("b");
                        break;
                    default:
                        text_printf("e");
                        break;
                    }
                }
            }
        }

        if (column > -1) {
            text_locate(GRAPH_X - 1 + column, row);
            text_printf("-O-");
            if (column < 16)
                text_locate(GRAPH_X + 2 + column, row);
            else
                text_locate(column, row);
            text_printf("[%3d,%3d]", gamma_cursor, gamma_curves[gamma_channel][gamma_cursor]);
            text_locate(GRAPH_X + column, row - 1);
            text_printf("|");
            text_locate(GRAPH_X + column, row + 1);
            text_printf("|");
        }
    } else {
        gamma_curve_draw_lines(flags);
    }
}

void gamma_curve_draw(s32 flags)
{
    s32 row;

    for (row = 9; row <= GRAPH_BOTTOM; row++) {
        text_locate(GRAPH_X - 1, row);
        text_printf("|");
    }

    text_locate(GRAPH_X, 41);
    text_printf("--------------------------------");

    switch (gamma_scale) {
    case SCALE_ZOOM2:
        gamma_curve_draw_text(2, flags);
        break;
    case SCALE_ZOOM4:
        gamma_curve_draw_text(4, flags);
        break;
    case SCALE_ZOOM8:
        gamma_curve_draw_text(8, flags);
        break;
    case SCALE_POLYGON:
        gamma_curve_draw_text(0, flags);
        break;
    case SCALE_NORMAL:
    default:
        gamma_curve_draw_text(1, flags);
        break;
    }
}

void gamma_status_print(s32 unused)
{
    text_locate(MENU_X, 9);
    text_printf(gamma_text[TEXT_TITLE]);
    text_locate(MENU_X, 11);
    text_printf("[EDIT:");
    if (gamma_point_count[gamma_channel] == 0)
        text_printf("DIRECT MODE]");
    else if (gamma_point_count[gamma_channel] >= 2 && gamma_point_count[gamma_channel] <= 31)
        text_printf("SPLINE MODE]");
    else
        text_printf("UNKNOWN EDIT TYPE]");
    text_locate(MENU_X, 12);
    text_printf("[Cursor:%3d,%3d]", gamma_cursor, gamma_curves[gamma_channel][gamma_cursor]);
    text_locate(MENU_X, 14);
    text_printf(gamma_text[TEXT_MODE]);
    text_locate(MENU_X, 15);
    text_printf(gamma_text[TEXT_COLOR]);
    text_printf(gamma_text[TEXT_COLORS + gamma_channel]);
    text_locate(MENU_X, 16);
    text_printf(gamma_text[TEXT_SCALE]);
    text_printf(gamma_text[TEXT_SCALES + gamma_scale]);
    text_locate(MENU_X, 17);
    text_printf(gamma_text[TEXT_SLEEP]);
    text_printf(gamma_text[TEXT_SLEEPS + gamma_sleep_enemies]);
}

void gamma_commands_print(void)
{
    s32 i;

    text_locate(MENU_X, 18);
    text_printf(gamma_text[TEXT_COMMAND]);
    for (i = 0; i < 8; i++) {
        text_locate(MENU_X, i + 19);
        if (i - 2 < gamma_channel)
            text_printf(gamma_text[TEXT_SPLINE + i]);
        else
            text_printf(gamma_text[TEXT_SPLINE + 1 + i]);
    }
}

s32 gamma_spline_state = SPLINE_COLORS;
s32 gamma_spline_first = 0;
s32 gamma_spline_keys[4] = {
    -1, -1, -1, -1,
};
s32 gamma_spline_button = 0;
s32 gamma_point_added = 0;
s32 gamma_spline_all = 0;
s32 gamma_spline_answer = 0;

s32 gamma_spline_edit_run(void)
{
    s32 i;
    s32 j;
    s32 last;
    s32 row;
    s32 channel;

    text_locate(MENU_X, 18);
    text_printf(gamma_text[TEXT_COMMAND]);
    text_locate(MENU_X, 19);
    text_printf(gamma_text[TEXT_SPLINE]);
    gamma_spline_frames++;
    if (gamma_point_count[gamma_channel] < 2 || gamma_point_count[gamma_channel] > 31) {
        text_locate(MENU_X, 21);
        text_printf(" This data is");
        text_locate(MENU_X, 22);
        text_printf("not SPLINE MODE.");
        text_locate(MENU_X, 23);
        text_printf("Cannot edit in");
        text_locate(MENU_X, 24);
        text_printf("this mode.");
        text_locate(MENU_X, 26);
        text_printf(" Push OKorCANCEL");
        text_locate(MENU_X, 27);
        text_printf("button to exit. ");
        if (pads[1].pressed & KEY_OK)
            return 0;
        if (pads[1].pressed & KEY_CANCEL)
            return 0;
        return 1;
    }

    i = 0;
    COUNT_KEY(PAD_UP, gamma_spline_keys[HELD_UP], i);
    COUNT_KEY(PAD_DOWN, gamma_spline_keys[HELD_DOWN], i);
    COUNT_KEY(PAD_RIGHT, gamma_spline_keys[HELD_RIGHT], i);
    COUNT_KEY(PAD_LEFT, gamma_spline_keys[HELD_LEFT], i);
    if (i == 4)
        gamma_spline_held = 0;
    else
        gamma_spline_held++;
    if (gamma_spline_state == SPLINE_COLORS) {
        text_locate(MENU_X, 21);
        text_printf(" NOW color only.");
        text_locate(MENU_X, 22);
        text_printf(" ALL colors.");
        if (gamma_spline_all)
            text_locate(MENU_X - 1, 22);
        else
            text_locate(MENU_X - 1, 21);
        text_printf(gamma_text[TEXT_ARROW]);
        if (pads[1].pressed & PAD_UP) {
            gamma_spline_all = 0;
        } else if (pads[1].pressed & PAD_DOWN) {
            gamma_spline_all = 1;
        } else if (!(pads[1].pressed & KEY_OK)) {
            if (pads[1].pressed & KEY_CANCEL) {
                gamma_spline_all = 0;
                gamma_spline_answer = 0;
                return 0;
            }
        } else {
            gamma_spline_state = SPLINE_CONFIRM;
            gamma_spline_answer = CHOICE_NO;
        }
    } else {
        if (gamma_spline_state == SPLINE_CONFIRM) {
            if (gamma_spline_all == 1) {
                if (gamma_edit_all == 1) {
                    gamma_spline_state = SPLINE_SELECT;
                } else {
                    text_locate(MENU_X, 21);
                    text_printf(" Now other color");
                    text_locate(MENU_X, 22);
                    text_printf("data rewrite of");
                    text_locate(MENU_X, 23);
                    text_printf("this color data.");
                    text_locate(MENU_X, 24);
                    text_printf("     OK?");
                    text_locate(MENU_X, 26);
                    text_printf(" Yes  No  Save");
                    switch (gamma_spline_answer) {
                    case CHOICE_SAVE:
                        text_locate(MENU_X + 10, 27);
                        text_printf("^^^^");
                        break;
                    case CHOICE_NO:
                        text_locate(MENU_X + 6, 27);
                        text_printf("^^");
                        break;
                    case CHOICE_YES:
                        text_locate(MENU_X + 1, 27);
                        text_printf(gamma_caret_text);
                        break;
                    }
                    if (pads[1].pressed & PAD_RIGHT) {
                        if (gamma_spline_answer > CHOICE_SAVE)
                            gamma_spline_answer--;
                    }
                    if (pads[1].pressed & PAD_LEFT) {
                        if (gamma_spline_answer < CHOICE_YES)
                            gamma_spline_answer++;
                    }
                    if (pads[1].pressed & KEY_CANCEL) {
                        gamma_spline_answer = 0;
                        gamma_spline_state = SPLINE_COLORS;
                    } else if (pads[1].pressed & KEY_OK) {
                        if (gamma_spline_answer == CHOICE_SAVE) {
                            gamma_spline_answer = 0;
                            gamma_spline_state = SPLINE_COLORS;
                            return STATE_SAVE;
                        }
                        if (gamma_spline_answer == CHOICE_NO) {
                            gamma_spline_answer = 0;
                            gamma_spline_state = SPLINE_COLORS;
                            return 0;
                        }
                        COPY_TO_OTHERS(gamma_spline_answer);
                        gamma_edit_all = 1;
                        gamma_write(gamma_curves[0], gamma_curves[1], gamma_curves[2]);
                        gamma_spline_state = SPLINE_SELECT;
                        gamma_spline_answer = 0;
                    }
                }
                return 1;
            }
            gamma_spline_state = SPLINE_SELECT;
            gamma_edit_all = 0;
        }

        if (gamma_spline_first + ROW_LAST < gamma_point_count[gamma_channel])
            last = gamma_spline_first + ROW_LAST;
        else
            last = gamma_point_count[gamma_channel];
        for (i = gamma_spline_first; i <= last; i++) {
            text_locate(MENU_X + 1, (i - gamma_spline_first) * 2 + 21);
            text_printf("No%2d:%3d,%3d", i, gamma_points[gamma_channel][i],
                gamma_curves[gamma_channel][gamma_points[gamma_channel][i]]);
        }

        row = last - gamma_spline_first;
        if (row < ROW_LAST && last < 32) {
            last++;
            text_locate(MENU_X + 1, (last - gamma_spline_first) * 2 + 21);
            text_printf("No%2d:---,---", last);
            row = last - gamma_spline_first;
        } else {
            row = NO_ROW;
        }

        j = 0;
        if (gamma_point_row >= 0) {
            text_locate(MENU_X, gamma_point_row * 2 + 21);
            text_printf("[");
            text_locate(MENU_X + 13, gamma_point_row * 2 + 21);
            text_printf("]");
            if (gamma_spline_state == SPLINE_SELECT && gamma_point_row == last - gamma_spline_first) {
                i = 0;
                gamma_cursor = gamma_points[gamma_channel][gamma_spline_first + gamma_point_row - 1];
                for (i = 0; i < LEVELS; i++) {
                    FIND_FREE_POINT(gamma_cursor + i < LEVELS, gamma_cursor + i);
                    FIND_FREE_POINT(gamma_cursor - i > 0, gamma_cursor - i);
                    if (j == POINT_FREE)
                        break;
                }
                if (j != POINT_FREE)
                    gamma_cursor = 0;
            } else {
                gamma_cursor = gamma_points[gamma_channel][gamma_spline_first + gamma_point_row];
            }
        } else if (gamma_point_row >= ROW_SCALE) {
            text_locate(MENU_X - 2, gamma_point_row + 18);
            text_printf(gamma_text[TEXT_ARROW]);
        }

        if (gamma_spline_state == SPLINE_SELECT) {
            if (gamma_edit_all == 1) {
                text_locate(GRAPH_X, 9);
                text_printf("[EDIT ALL COLORS]");
            }
            if (gamma_spline_keys[HELD_UP] % 6 == 0) {
                if (gamma_point_row > ROW_SCALE) {
                    if (gamma_point_row == 0 && gamma_spline_first > 0)
                        gamma_spline_first--;
                    else
                        gamma_point_row--;
                }
            } else if (gamma_spline_keys[HELD_DOWN] % 6 == 0) {
                if (gamma_point_row == ROW_LAST) {
                    if (row == NO_ROW && last < 31)
                        gamma_spline_first++;
                } else if (gamma_point_row < ROW_LAST && gamma_point_row < last - gamma_spline_first) {
                    gamma_point_row++;
                }
            } else if (REPEATS(gamma_spline_held, gamma_spline_keys[HELD_RIGHT], 6)) {
                if (gamma_point_row < 0 && gamma_cursor < 255)
                    gamma_cursor++;
            } else if (REPEATS(gamma_spline_held, gamma_spline_keys[HELD_LEFT], 6)) {
                if (gamma_point_row < 0 && gamma_cursor > 0)
                    gamma_cursor--;
            }
            if (pads[1].pressed & PAD_RIGHT) {
                gamma_spline_state = SPLINE_DELETE;
                gamma_spline_answer = ANSWER_NO;
            } else if (pads[1].pressed & KEY_OK) {
                gamma_spline_button = STATE_FORWARD;
                gamma_undo_x = gamma_drag_x = gamma_cursor;
                gamma_undo_value = gamma_drag_value = gamma_curves[gamma_channel][gamma_cursor];
                gamma_point_added = 0;
                gamma_spline_state = SPLINE_EDIT;
                if (gamma_point_row == row && gamma_point_row != 0) {
                    gamma_points[gamma_channel][gamma_point_count[gamma_channel] + 1] = gamma_cursor;
                    gamma_point_count[gamma_channel]++;
                    gamma_point_added = 1;
                }
            } else if (pads[1].pressed & KEY_CANCEL) {
                gamma_spline_button = STATE_BACK;
                gamma_spline_state = SPLINE_EDIT;
            }
        } else if (gamma_spline_state == SPLINE_EDIT) {
            if (gamma_edit_all == 1) {
                text_locate(GRAPH_X, 9);
                text_printf("[EDIT ALL COLORS]");
            }
            if (gamma_point_row == ROW_SCALE) {
                if (gamma_spline_button == STATE_FORWARD) {
                    gamma_scale++;
                    if (gamma_scale > SCALE_POLYGON)
                        gamma_scale = SCALE_NORMAL;
                } else if (gamma_spline_button == STATE_BACK) {
                    gamma_scale--;
                    if (gamma_scale < 0)
                        gamma_scale = SCALE_POLYGON;
                }
                gamma_spline_state = SPLINE_SELECT;
            } else if (gamma_point_row == ROW_SLEEP) {
                if (gamma_sleep_enemies == 0) {
                    gamma_sleep_enemies = 1;
                    if (!(game_flags & GAME_HIDE_ENEMIES))
                        game_flags += GAME_HIDE_ENEMIES;
                } else {
                    gamma_sleep_enemies = 0;
                    if (game_flags & GAME_HIDE_ENEMIES)
                        game_flags -= GAME_HIDE_ENEMIES;
                }
                gamma_spline_state = SPLINE_SELECT;
            } else {
                if (gamma_spline_button == STATE_BACK) {
                    gamma_spline_state = SPLINE_COLORS;
                    return 0;
                }
                text_locate(MENU_X, gamma_point_row * 2 + 21);
                text_printf("[");
                text_locate(MENU_X + 13, gamma_point_row * 2 + 21);
                text_printf("]");
                if (gamma_cursor == 0 || gamma_cursor == 255) {
                    text_locate(MENU_X + 10, gamma_point_row * 2 + 21);
                    text_printf("%3d", gamma_curves[gamma_channel][gamma_cursor]);
                    text_locate(MENU_X + 10, gamma_point_row * 2 + 22);
                    text_printf(gamma_caret_text);
                    if (REPEATS(gamma_spline_held, gamma_spline_keys[HELD_UP], 6)) {
                        if (gamma_curves[gamma_channel][gamma_cursor] < 255)
                            gamma_curves[gamma_channel][gamma_cursor]++;
                    }
                    if (REPEATS(gamma_spline_held, gamma_spline_keys[HELD_DOWN], 6)) {
                        if (gamma_curves[gamma_channel][gamma_cursor] > 0)
                            gamma_curves[gamma_channel][gamma_cursor]--;
                    }
                } else {
                    text_locate(MENU_X + 6, gamma_point_row * 2 + 21);
                    text_printf("%3d,%3d", gamma_cursor, gamma_curves[gamma_channel][gamma_cursor]);
                    text_locate(MENU_X + 6, gamma_point_row * 2 + 22);
                    text_printf("^^^ ^^^");
                    if (REPEATS(gamma_spline_held, gamma_spline_keys[HELD_UP], 6)) {
                        if (gamma_curves[gamma_channel][gamma_cursor] < 255)
                            gamma_curves[gamma_channel][gamma_cursor]++;
                    }
                    if (REPEATS(gamma_spline_held, gamma_spline_keys[HELD_DOWN], 6)) {
                        if (gamma_curves[gamma_channel][gamma_cursor] > 0)
                            gamma_curves[gamma_channel][gamma_cursor]--;
                    }
                    if (REPEATS(gamma_spline_held, gamma_spline_keys[HELD_RIGHT], 6)) {
                        for (i = 1; i < LEVELS; i++) {
                            FIND_FREE_POINT(gamma_cursor + i < LEVELS, gamma_cursor + i);
                            if (j == POINT_FREE)
                                break;
                        }
                        if (j == POINT_FREE) {
                            gamma_curves[gamma_channel][gamma_cursor] =
                                gamma_curves[gamma_channel][gamma_drag_x];
                            gamma_curves[gamma_channel][gamma_drag_x] = gamma_drag_value;
                            gamma_drag_x = gamma_cursor;
                            gamma_drag_value = gamma_curves[gamma_channel][gamma_cursor];
                            gamma_points[gamma_channel][gamma_spline_first + gamma_point_row] = gamma_cursor;
                        }
                    }
                    if (REPEATS(gamma_spline_held, gamma_spline_keys[HELD_LEFT], 6)) {
                        for (i = 1; i < LEVELS; i++) {
                            FIND_FREE_POINT(gamma_cursor - i > 0, gamma_cursor - i);
                            if (j == POINT_FREE)
                                break;
                        }
                        if (j == POINT_FREE) {
                            gamma_curves[gamma_channel][gamma_cursor] =
                                gamma_curves[gamma_channel][gamma_drag_x];
                            gamma_curves[gamma_channel][gamma_drag_x] = gamma_drag_value;
                            gamma_drag_x = gamma_cursor;
                            gamma_drag_value = gamma_curves[gamma_channel][gamma_cursor];
                            gamma_points[gamma_channel][gamma_spline_first + gamma_point_row] = gamma_cursor;
                        }
                    }
                }
                gamma_spline_apply();
                if (pads[1].pressed & KEY_OK) {
                    if (gamma_edit_all == 1) {
                        COPY_TO_OTHERS(channel);
                    }
                    gamma_write(gamma_curves[0], gamma_curves[1], gamma_curves[2]);
                    gamma_spline_state = SPLINE_SELECT;
                } else if (pads[1].pressed & KEY_CANCEL) {
                    if (gamma_point_added == 1)
                        gamma_point_count[gamma_channel]--;
                    gamma_curves[gamma_channel][gamma_undo_x] = gamma_undo_value;
                    gamma_points[gamma_channel][gamma_spline_first + gamma_point_row] = gamma_undo_x;
                    gamma_cursor = gamma_undo_x;
                    gamma_spline_apply();
                    gamma_spline_state = SPLINE_SELECT;
                }
            }
        } else if (gamma_spline_state == SPLINE_DELETE) {
            if (gamma_point_row + gamma_spline_first < 2 || gamma_point_count[gamma_channel] < 3) {
                gamma_spline_state = SPLINE_SELECT;
            } else {
                text_locate(MENU_X - 3, gamma_point_row * 2 + 21);
                text_printf("[DELETE?>");
                text_locate(MENU_X - 2, gamma_point_row * 2 + 22);
                text_printf("^^^^^^^^^^^^^^^");
                text_locate(MENU_X, gamma_point_row * 2 + 23);
                text_printf(" YES     NO      ");
                text_locate(MENU_X, gamma_point_row * 2 + 24);
                text_printf("                 ");
                if (gamma_spline_answer == ANSWER_NO)
                    text_locate(MENU_X + 8, gamma_point_row * 2 + 24);
                else
                    text_locate(MENU_X + 1, gamma_point_row * 2 + 25);
                text_printf(gamma_text[TEXT_CARET]);
                if (pads[1].pressed & PAD_RIGHT)
                    gamma_spline_answer = ANSWER_NO;
                else if (pads[1].pressed & PAD_LEFT)
                    gamma_spline_answer = ANSWER_YES;
                if (pads[1].pressed & KEY_OK) {
                    if (gamma_spline_answer == ANSWER_YES) {
                        for (i = gamma_spline_first + gamma_point_row; i < gamma_point_count[gamma_channel];
                             i++) {
                            gamma_curves[gamma_channel][gamma_points[gamma_channel][i]] =
                                gamma_curves[gamma_channel][gamma_points[gamma_channel][i + 1]];
                            gamma_points[gamma_channel][i] = gamma_points[gamma_channel][i + 1];
                        }
                        gamma_point_count[gamma_channel]--;
                        gamma_spline_apply();
                        if (gamma_edit_all == 1) {
                            COPY_TO_OTHERS(channel);
                        }
                        gamma_write(gamma_curves[0], gamma_curves[1], gamma_curves[2]);
                        gamma_spline_state = SPLINE_SELECT;
                    } else {
                        gamma_spline_state = SPLINE_SELECT;
                    }
                } else if (pads[1].pressed & KEY_CANCEL) {
                    gamma_spline_state = SPLINE_SELECT;
                }
            }
        }
    }

    return 1;
}

s32 gamma_direct_state = DIRECT_CONFIRM;
s32 gamma_direct_answer = CHOICE_NO;
s32 gamma_direct_held = 0;

s32 gamma_direct_edit_run(void)
{
    s32 idle = 0;

    COUNT_KEY(PAD_UP, gamma_direct_keys[HELD_UP], idle);
    COUNT_KEY(PAD_DOWN, gamma_direct_keys[HELD_DOWN], idle);
    COUNT_KEY(PAD_RIGHT, gamma_direct_keys[HELD_RIGHT], idle);
    COUNT_KEY(PAD_LEFT, gamma_direct_keys[HELD_LEFT], idle);
    if (idle == 4)
        gamma_direct_held = 0;
    else
        gamma_direct_held++;
    text_locate(MENU_X, 18);
    text_printf(gamma_text[TEXT_COMMAND]);
    text_locate(MENU_X, 19);
    text_printf(gamma_text[TEXT_DIRECT]);
    if (gamma_direct_state == DIRECT_CONFIRM) {
        if (gamma_point_count[gamma_channel] == 0) {
            gamma_point_count[gamma_channel] = 0;
            gamma_direct_state = DIRECT_EDIT;
            return 1;
        }

        text_locate(MENU_X, 21);
        text_printf(" This data is");
        text_locate(MENU_X, 22);
        text_printf("SPLINE MODE. If");
        text_locate(MENU_X, 23);
        text_printf("edit in this ");
        text_locate(MENU_X, 24);
        text_printf("mode,lose SPLINE");
        text_locate(MENU_X, 25);
        text_printf("DATA.  OK?");
        text_locate(MENU_X, 27);
        text_printf(" Yes  No  Save");
        switch (gamma_direct_answer) {
        case CHOICE_SAVE:
            text_locate(MENU_X + 10, 28);
            text_printf("^^^^");
            break;
        case CHOICE_NO:
            text_locate(MENU_X + 6, 28);
            text_printf("^^");
            break;
        case CHOICE_YES:
            text_locate(MENU_X + 1, 28);
            text_printf(gamma_caret_text);
            break;
        }

        if (pads[1].pressed & PAD_RIGHT) {
            if (gamma_direct_answer > CHOICE_SAVE)
                gamma_direct_answer--;
        }

        if (pads[1].pressed & PAD_LEFT) {
            if (gamma_direct_answer < CHOICE_YES)
                gamma_direct_answer++;
        }

        if (pads[1].pressed & KEY_CANCEL) {
            gamma_direct_answer = CHOICE_NO;
            gamma_direct_state = DIRECT_CONFIRM;
            return 0;
        }

        if (pads[1].pressed & KEY_OK) {
            if (gamma_direct_answer == CHOICE_SAVE) {
                gamma_direct_answer = CHOICE_NO;
                gamma_direct_state = DIRECT_CONFIRM;
                return STATE_SAVE;
            }
            if (gamma_direct_answer == CHOICE_NO) {
                gamma_direct_answer = CHOICE_NO;
                gamma_direct_state = DIRECT_CONFIRM;
                return 0;
            }
            gamma_direct_state = DIRECT_EDIT;
            gamma_direct_answer = CHOICE_NO;
            gamma_point_count[gamma_channel] = 0;
        }

        return 1;
    }

    if (gamma_direct_state == DIRECT_EDIT) {
        gamma_edit_all = 0;
        text_locate(MENU_X, 21);
        text_printf(" Press OK button");
        text_locate(MENU_X, 22);
        text_printf("to set and exit.");
        text_locate(MENU_X, 24);
        text_printf(" Press CANCEL ");
        text_locate(MENU_X, 25);
        text_printf("button to change");
        text_locate(MENU_X, 25);
        text_printf("display scale.");
        if (REPEATS(gamma_direct_held, gamma_direct_keys[HELD_UP], 6)) {
            if (gamma_curves[gamma_channel][gamma_cursor] < 255)
                gamma_curves[gamma_channel][gamma_cursor]++;
        } else if (REPEATS(gamma_direct_held, gamma_direct_keys[HELD_DOWN], 6)) {
            if (gamma_curves[gamma_channel][gamma_cursor] > 0)
                gamma_curves[gamma_channel][gamma_cursor]--;
        }

        if (REPEATS(gamma_direct_held, gamma_direct_keys[HELD_RIGHT], 6)) {
            if (gamma_cursor < 255)
                gamma_cursor++;
        } else if (REPEATS(gamma_direct_held, gamma_direct_keys[HELD_LEFT], 6)) {
            if (gamma_cursor > 0)
                gamma_cursor--;
        }

        if (pads[1].pressed & KEY_CANCEL) {
            gamma_scale++;
            if (gamma_scale > SCALE_POLYGON)
                gamma_scale = SCALE_NORMAL;
        } else if (pads[1].pressed & KEY_OK) {
            gamma_write(gamma_curves[0], gamma_curves[1], gamma_curves[2]);
            gamma_direct_state = DIRECT_CONFIRM;
            return 0;
        }

        return 1;
    }

    gamma_direct_state = DIRECT_CONFIRM;
    return 0;
}

s32 gamma_copy_state = COPY_CONFIRM;
s32 gamma_copy_answer = ANSWER_NO;
s32 gamma_copy_time = 0;

s32 gamma_copy_run(s32 item)
{
    u16 keys;

    if (item >= gamma_channel)
        item++;
    text_locate(MENU_X, 18);
    text_printf(gamma_text[TEXT_COMMAND]);
    text_locate(MENU_X, 19);
    text_printf(gamma_text[TEXT_COPY + item]);
    if (gamma_copy_state == COPY_CONFIRM) {
        text_locate(MENU_X, 21);
        text_printf(" Now color data");
        text_locate(MENU_X, 22);
        text_printf("will be lost.");
        text_locate(MENU_X, 23);
        text_printf("    COPY?");
        text_locate(MENU_X, 25);
        text_printf(" YES     NO");
        if (gamma_copy_answer == ANSWER_NO)
            text_locate(MENU_X + 8, 26);
        else
            text_locate(MENU_X + 1, 26);
        text_printf(gamma_text[TEXT_CARET]);
        if (pads[1].pressed & PAD_RIGHT) {
            gamma_copy_answer = ANSWER_NO;
        } else if (pads[1].pressed & PAD_LEFT) {
            gamma_copy_answer = ANSWER_YES;
        } else if (pads[1].pressed & KEY_OK) {
            gamma_copy_state = COPY_EXECUTE;
        } else if (pads[1].pressed & KEY_CANCEL) {
            gamma_copy_answer = ANSWER_NO;
            gamma_copy_state = COPY_EXECUTE;
        }
        return 1;
    } else if (gamma_copy_state == COPY_EXECUTE) {
        if (gamma_copy_answer) {
            gamma_curve_copy_from(item);
            gamma_write(gamma_curves[0], gamma_curves[1], gamma_curves[2]);
            gamma_point_row = 0;
            gamma_copy_answer = ANSWER_NO;
            gamma_copy_time = 0;
            gamma_copy_state = COPY_DONE;
            return 1;
        } else {
            gamma_copy_state = COPY_CONFIRM;
        }
    } else if (gamma_copy_state == COPY_DONE) {
        text_locate(MENU_X, 24);
        text_printf("     Done.");
        if (gamma_copy_time > DONE_TIME) {
            gamma_copy_time = 0;
            gamma_copy_state = COPY_CONFIRM;
        } else {
            gamma_copy_time++;
            keys = pads[1].pressed;
            if ((keys & KEY_OK) || (keys & KEY_CANCEL)) {
                gamma_copy_time = 0;
                gamma_copy_state = COPY_CONFIRM;
            } else {
                return 1;
            }
        }
    }

    return 0;
}

s32 gamma_bank_state = BANK_COLORS;
s32 gamma_bank_all = 0;
s32 gamma_bank_answer = ANSWER_NO;
s32 gamma_bank_time = 0;
s32 gamma_bank_number = 0;
s32 gamma_bank_keys[2] = {
    -1, -1,
};

s32 gamma_bank_menu_run(s32 load)
{
    s32 i;

    if (pads[1].held & PAD_UP)
        gamma_bank_keys[HELD_UP]++;
    else
        gamma_bank_keys[HELD_UP] = -1;
    if (pads[1].held & PAD_DOWN)
        gamma_bank_keys[HELD_DOWN]++;
    else
        gamma_bank_keys[HELD_DOWN] = -1;
    text_locate(MENU_X, 18);
    text_printf(gamma_text[TEXT_COMMAND]);
    text_locate(MENU_X, 19);
    text_printf(gamma_text[TEXT_SAVE + load]);
    if (gamma_bank_state == BANK_COLORS) {
        text_locate(MENU_X, 21);
        text_printf(" NOW color only.");
        text_locate(MENU_X, 22);
        text_printf(" ALL colors.");
        if (gamma_bank_all)
            text_locate(MENU_X - 1, 22);
        else
            text_locate(MENU_X - 1, 21);
        text_printf(gamma_text[TEXT_ARROW]);
        if (pads[1].pressed & PAD_UP) {
            gamma_bank_all = 0;
        } else if (pads[1].pressed & PAD_DOWN) {
            gamma_bank_all = 1;
        } else if (pads[1].pressed & KEY_OK) {
            gamma_bank_state = BANK_SELECT;
        } else if (pads[1].pressed & KEY_CANCEL) {
            gamma_bank_all = 0;
            gamma_bank_answer = ANSWER_NO;
            gamma_bank_state = BANK_EXECUTE;
        }

        return 1;
    } else if (gamma_bank_state == BANK_SELECT) {
        text_locate(MENU_X, 21);
        if (gamma_bank_all)
            text_printf(" ALL colors.");
        else
            text_printf(" NOW color only.");
        text_locate(MENU_X, 23);
        text_printf("Select bank");
        for (i = 0; i < BANKS; i++) {
            text_locate(MENU_X, i + 24);
            text_printf(" Bank%d  ", i + 1);
            gamma_bank_used[i] = 0;
            if (gamma_banks.used[i][CHANNEL_RED]) {
                text_printf("R");
                gamma_bank_used[i] = 1;
            } else {
                text_printf("-");
            }
            if (gamma_banks.used[i][CHANNEL_GREEN]) {
                text_printf("G");
                gamma_bank_used[i] = 1;
            } else {
                text_printf("-");
            }
            if (gamma_banks.used[i][CHANNEL_BLUE]) {
                text_printf("B");
                gamma_bank_used[i] = 1;
            } else {
                text_printf("-");
            }
        }

        if (load) {
            text_locate(MENU_X, 31);
            text_printf("  Last loaded");
            if (gamma_banks.loaded[CHANNEL_RED] != NO_BANK) {
                text_locate(MENU_X, 32);
                text_printf("   RED  : Bank%d", gamma_banks.loaded[CHANNEL_RED] + 1);
            }
            if (gamma_banks.loaded[CHANNEL_GREEN] != NO_BANK) {
                text_locate(MENU_X, 33);
                text_printf("   GREEN: Bank%d", gamma_banks.loaded[CHANNEL_GREEN] + 1);
            }
            if (gamma_banks.loaded[CHANNEL_BLUE] != NO_BANK) {
                text_locate(MENU_X, 34);
                text_printf("   BLUE : Bank%d", gamma_banks.loaded[CHANNEL_BLUE] + 1);
            }
        } else {
            text_locate(MENU_X, 31);
            text_printf("  Last saved");
            if (gamma_banks.saved[CHANNEL_RED] != NO_BANK) {
                text_locate(MENU_X, 32);
                text_printf("   RED  : Bank%d", gamma_banks.saved[CHANNEL_RED] + 1);
            }
            if (gamma_banks.saved[CHANNEL_GREEN] != NO_BANK) {
                text_locate(MENU_X, 33);
                text_printf("   GREEN: Bank%d", gamma_banks.saved[CHANNEL_GREEN] + 1);
            }
            if (gamma_banks.saved[CHANNEL_BLUE] != NO_BANK) {
                text_locate(MENU_X, 34);
                text_printf("   BLUE : Bank%d", gamma_banks.saved[CHANNEL_BLUE] + 1);
            }
        }

        text_locate(MENU_X - 1, gamma_bank_number + 24);
        text_printf(gamma_text[TEXT_ARROW]);
        if (gamma_bank_keys[HELD_DOWN] % 6 == 0) {
            if (load) {
                if (gamma_bank_number != 5) {
                    for (i = 1; i < BANKS; i++) {
                        if (gamma_bank_number + i > 5)
                            break;
                        if (gamma_bank_all) {
                            if (!gamma_bank_used[gamma_bank_number + i])
                                continue;
                        } else {
                            if (!gamma_banks.used[gamma_bank_number + i][gamma_channel])
                                continue;
                        }
                        gamma_bank_number += i;
                        break;
                    }
                }
            } else {
                gamma_bank_number++;
                if (gamma_bank_number > 5)
                    gamma_bank_number = 5;
            }
        } else if (gamma_bank_keys[HELD_UP] % 6 == 0) {
            if (load) {
                if (gamma_bank_number != 0) {
                    for (i = 1; i < BANKS; i++) {
                        if (gamma_bank_number - i < 0)
                            break;
                        if (gamma_bank_all) {
                            if (!gamma_bank_used[gamma_bank_number - i])
                                continue;
                        } else {
                            if (!gamma_banks.used[gamma_bank_number - i][gamma_channel])
                                continue;
                        }
                        gamma_bank_number -= i;
                        break;
                    }
                }
            } else {
                gamma_bank_number--;
                if (gamma_bank_number < 0)
                    gamma_bank_number = 0;
            }
        } else if (pads[1].pressed & KEY_OK) {
            gamma_bank_state = BANK_CONFIRM;
        } else if (pads[1].pressed & KEY_CANCEL) {
            gamma_bank_number = 0;
            gamma_bank_state = BANK_COLORS;
        } else if (pads[1].pressed & PAD_RIGHT) {
            gamma_bank_answer = ANSWER_NO;
            gamma_bank_state = BANK_DELETE;
        }

        return 1;
    } else if (gamma_bank_state == BANK_CONFIRM) {
        text_locate(MENU_X, 21);
        if (gamma_bank_all)
            text_printf(" ALL colors.");
        else
            text_printf(" NOW color only.");
        text_locate(MENU_X, 22);
        text_printf(" Target : Bank%d", gamma_bank_number + 1);
        text_locate(MENU_X, 24);
        if (load) {
            text_printf(" Now active data");
            text_locate(MENU_X, 25);
            text_printf("will be lost.");
        } else if (gamma_banks.used[gamma_bank_number][gamma_channel] == 1) {
            text_printf("Bank%d save data", gamma_bank_number + 1);
            text_locate(MENU_X, 25);
            text_printf("will be lost.");
        }

        text_locate(MENU_X, 26);
        if (load)
            text_printf("    LOAD?");
        else
            text_printf("     SAVE?");
        text_locate(MENU_X, 28);
        text_printf(" YES     NO");
        if (gamma_bank_answer == ANSWER_NO)
            text_locate(MENU_X + 8, 29);
        else
            text_locate(MENU_X + 1, 29);
        text_printf(gamma_text[TEXT_CARET]);
        if (pads[1].pressed & PAD_RIGHT) {
            gamma_bank_answer = ANSWER_NO;
        } else if (pads[1].pressed & PAD_LEFT) {
            gamma_bank_answer = ANSWER_YES;
        } else if (pads[1].pressed & KEY_OK) {
            gamma_bank_state = BANK_EXECUTE;
        } else if (pads[1].pressed & KEY_CANCEL) {
            gamma_bank_answer = ANSWER_NO;
            gamma_bank_state = BANK_SELECT;
        }

        return 1;
    } else if (gamma_bank_state == BANK_EXECUTE) {
        if (gamma_bank_answer) {
            text_locate(MENU_X, 21);
            if (gamma_bank_all)
                text_printf(" ALL colors.");
            else
                text_printf(" NOW color only.");
            if (load) {
                gamma_edit_all = 0;
                if (gamma_bank_all) {
                    if (gamma_banks.used[gamma_bank_number][CHANNEL_RED] == 1) {
                        gamma_bank_load(CHANNEL_RED, gamma_bank_number);
                        gamma_banks.loaded[CHANNEL_RED] = gamma_bank_number;
                    }
                    if (gamma_banks.used[gamma_bank_number][CHANNEL_GREEN] == 1) {
                        gamma_bank_load(CHANNEL_GREEN, gamma_bank_number);
                        gamma_banks.loaded[CHANNEL_GREEN] = gamma_bank_number;
                    }
                    if (gamma_banks.used[gamma_bank_number][CHANNEL_BLUE] == 1) {
                        gamma_bank_load(CHANNEL_BLUE, gamma_bank_number);
                        gamma_banks.loaded[CHANNEL_BLUE] = gamma_bank_number;
                    }
                } else {
                    if (gamma_banks.used[gamma_bank_number][gamma_channel] == 1) {
                        gamma_bank_load(gamma_channel, gamma_bank_number);
                        gamma_banks.loaded[gamma_channel] = gamma_bank_number;
                    }
                    gamma_point_row = 0;
                }
                gamma_write(gamma_curves[0], gamma_curves[1], gamma_curves[2]);
            } else {
                if (gamma_bank_all) {
                    gamma_banks.used[gamma_bank_number][0] = gamma_banks.used[gamma_bank_number][1] =
                        gamma_banks.used[gamma_bank_number][2] = 1;
                    gamma_banks.saved[0] = gamma_banks.saved[1] = gamma_banks.saved[2] = gamma_bank_number;
                    gamma_bank_save(CHANNEL_RED, gamma_bank_number);
                    gamma_bank_save(CHANNEL_GREEN, gamma_bank_number);
                    gamma_bank_save(CHANNEL_BLUE, gamma_bank_number);
                } else {
                    gamma_banks.used[gamma_bank_number][gamma_channel] = 1;
                    gamma_banks.saved[gamma_channel] = gamma_bank_number;
                    gamma_bank_save(gamma_channel, gamma_bank_number);
                }
            }
            gamma_bank_answer = ANSWER_NO;
            gamma_bank_time = 0;
            gamma_bank_state = BANK_DONE;
            return 1;
        } else {
            gamma_bank_state = BANK_COLORS;
            gamma_bank_answer = ANSWER_NO;
            gamma_bank_all = 0;
            return 0;
        }
    } else if (gamma_bank_state == BANK_DONE) {
        text_locate(MENU_X, 21);
        if (gamma_bank_all)
            text_printf(" ALL colors.");
        else
            text_printf(" NOW color only.");
        text_locate(MENU_X, 25);
        text_printf("     Done.");
        if (gamma_bank_time > DONE_TIME) {
            gamma_bank_time = 0;
            gamma_bank_all = 0;
            gamma_bank_state = BANK_COLORS;
            return 0;
        }

        gamma_bank_time++;
        if ((pads[1].pressed & KEY_OK) || (pads[1].pressed & KEY_CANCEL)) {
            gamma_bank_time = 0;
            gamma_bank_all = 0;
            gamma_bank_state = BANK_COLORS;
            return 0;
        }

        return 1;
    } else if (gamma_bank_state == BANK_DELETE) {
        text_locate(MENU_X, 21);
        if (gamma_bank_all)
            text_printf(" ALL colors.");
        else
            text_printf(" NOW color only.");
        text_locate(MENU_X, 23);
        text_printf(" Bank%d  ", gamma_bank_number + 1);
        if (gamma_banks.used[gamma_bank_number][CHANNEL_RED])
            text_printf("R");
        else
            text_printf("-");
        if (gamma_banks.used[gamma_bank_number][CHANNEL_GREEN])
            text_printf("G");
        else
            text_printf("-");
        if (gamma_banks.used[gamma_bank_number][CHANNEL_BLUE])
            text_printf("B");
        else
            text_printf("-");
        text_locate(MENU_X + 1, 25);
        text_printf("DELETE?");
        text_locate(MENU_X, 27);
        text_printf(" YES     NO      ");
        text_locate(MENU_X, 28);
        text_printf("                 ");
        if (gamma_bank_answer == ANSWER_NO)
            text_locate(MENU_X + 8, 28);
        else
            text_locate(MENU_X + 1, 28);
        text_printf(gamma_text[TEXT_CARET]);
        if (pads[1].pressed & PAD_RIGHT)
            gamma_bank_answer = ANSWER_NO;
        else if (pads[1].pressed & PAD_LEFT)
            gamma_bank_answer = ANSWER_YES;
        if (pads[1].pressed & KEY_OK) {
            if (gamma_bank_answer == ANSWER_YES) {
                if (gamma_bank_all) {
                    gamma_banks.used[gamma_bank_number][0] = gamma_banks.used[gamma_bank_number][1] =
                        gamma_banks.used[gamma_bank_number][2] = 0;
                    gamma_bank_save(CHANNEL_RED, gamma_bank_number);
                    gamma_bank_save(CHANNEL_GREEN, gamma_bank_number);
                    gamma_bank_save(CHANNEL_BLUE, gamma_bank_number);
                } else {
                    gamma_banks.used[gamma_bank_number][gamma_channel] = 0;
                    gamma_bank_save(gamma_channel, gamma_bank_number);
                }
            }
            gamma_bank_answer = ANSWER_NO;
            gamma_bank_state = BANK_SELECT;
        } else if (pads[1].pressed & KEY_CANCEL) {
            gamma_bank_answer = ANSWER_NO;
            gamma_bank_state = BANK_SELECT;
        }

        return 1;
    }

    return 0;
}

s32 gamma_linear_state = LINEAR_COLORS;
s32 gamma_linear_all = 0;
s32 gamma_linear_answer = ANSWER_NO;
s32 gamma_linear_time = 0;

s32 gamma_linear_run(void)
{
    text_locate(MENU_X, 18);
    text_printf(gamma_text[TEXT_COMMAND]);
    text_locate(MENU_X, 19);
    text_printf(gamma_text[TEXT_LINEAR]);
    if (gamma_linear_state == LINEAR_COLORS) {
        text_locate(MENU_X, 21);
        text_printf(" NOW color only.");
        text_locate(MENU_X, 22);
        text_printf(" ALL colors.");
        if (gamma_linear_all)
            text_locate(MENU_X - 1, 22);
        else
            text_locate(MENU_X - 1, 21);
        text_printf(gamma_text[TEXT_ARROW]);
        if (pads[1].pressed & PAD_UP) {
            gamma_linear_all = 0;
        } else if (pads[1].pressed & PAD_DOWN) {
            gamma_linear_all = 1;
        } else if (pads[1].pressed & KEY_OK) {
            gamma_linear_state = LINEAR_CONFIRM;
        } else if (pads[1].pressed & KEY_CANCEL) {
            gamma_linear_all = 0;
            gamma_linear_answer = ANSWER_NO;
            gamma_linear_state = LINEAR_EXECUTE;
        }

        return 1;
    } else if (gamma_linear_state == LINEAR_CONFIRM) {
        text_locate(MENU_X, 21);
        if (gamma_linear_all)
            text_printf(" ALL colors.");
        else
            text_printf(" NOW color only.");
        text_locate(MENU_X, 23);
        text_printf(" Now active data");
        text_locate(MENU_X, 24);
        text_printf("will be lost.");
        text_locate(MENU_X, 25);
        text_printf(" SET LINE(S)?");
        text_locate(MENU_X, 27);
        text_printf(" YES     NO");
        if (gamma_linear_answer == ANSWER_NO)
            text_locate(MENU_X + 8, 28);
        else
            text_locate(MENU_X + 1, 28);
        text_printf(gamma_text[TEXT_CARET]);
        if (pads[1].pressed & PAD_RIGHT) {
            gamma_linear_answer = ANSWER_NO;
        } else if (pads[1].pressed & PAD_LEFT) {
            gamma_linear_answer = ANSWER_YES;
        } else if (pads[1].pressed & KEY_OK) {
            gamma_linear_state = LINEAR_EXECUTE;
        } else if (pads[1].pressed & KEY_CANCEL) {
            gamma_linear_answer = ANSWER_NO;
            gamma_linear_state = LINEAR_COLORS;
        }

        return 1;
    } else if (gamma_linear_state == LINEAR_EXECUTE) {
        if (gamma_linear_answer) {
            text_locate(MENU_X, 21);
            if (gamma_linear_all)
                text_printf(" ALL colors.");
            else
                text_printf(" NOW color only.");
            if (gamma_linear_all) {
                gamma_curve_set_linear(CHANNEL_RED);
                gamma_curve_set_linear(CHANNEL_GREEN);
                gamma_curve_set_linear(CHANNEL_BLUE);
                gamma_edit_all = 1;
            } else {
                gamma_curve_set_linear(gamma_channel);
                gamma_edit_all = 0;
            }
            gamma_point_row = 0;
            gamma_write(gamma_curves[0], gamma_curves[1], gamma_curves[2]);
            gamma_linear_answer = ANSWER_NO;
            gamma_linear_time = 0;
            gamma_linear_state = LINEAR_DONE;
            return 1;
        }

        gamma_linear_state = LINEAR_COLORS;
        gamma_linear_answer = ANSWER_NO;
        gamma_linear_all = 0;
        return 0;
    } else if (gamma_linear_state == LINEAR_DONE) {
        text_locate(MENU_X, 21);
        if (gamma_linear_all)
            text_printf(" ALL colors.");
        else
            text_printf(" NOW color only.");
        text_locate(MENU_X, 25);
        text_printf("     Done.");
        if (gamma_linear_time > DONE_TIME) {
            gamma_linear_time = 0;
            gamma_linear_all = 0;
            gamma_linear_state = LINEAR_COLORS;
            return 0;
        }

        gamma_linear_time++;
        if ((pads[1].pressed & KEY_OK) || (pads[1].pressed & KEY_CANCEL)) {
            gamma_linear_time = 0;
            gamma_linear_all = 0;
            gamma_linear_state = LINEAR_COLORS;
            return 0;
        }

        return 1;
    }

    return 0;
}

s32 gamma_data_page = 0;

s32 gamma_data_run(void)
{
    s32 i, j;

    text_locate(MENU_X, 18);
    text_printf(gamma_text[TEXT_COMMAND]);
    text_locate(MENU_X, 19);
    text_printf(gamma_text[TEXT_DATA]);
    text_locate(MENU_X, 21);
    text_printf(" Data 0x00 to 0x7f");
    text_locate(MENU_X, 22);
    text_printf(" Data 0x80 to 0xff");
    text_locate(MENU_X, 24);
    text_printf(" Push OKorCANCEL");
    text_locate(MENU_X, 25);
    text_printf("button to exit. ");
    if (pads[1].pressed & PAD_UP)
        gamma_data_page = 0;
    else if (pads[1].pressed & PAD_DOWN)
        gamma_data_page = 1;
    text_locate(MENU_X - 1, gamma_data_page + 21);
    text_printf(gamma_text[TEXT_ARROW]);

    for (i = 0; i < 16; i++) {
        text_locate(1, i + 9 + i / 2);
        for (j = 0; j < 8; j++) {
            text_printf("0x%2x", gamma_curves[gamma_channel][gamma_data_page * 128 + (i * 8 + j)]);
            if (j != 7)
                text_printf(j & 1 ? "  " : " ");
        }
    }

    if (pads[1].pressed & KEY_OK)
        return 0;
    if (pads[1].pressed & KEY_CANCEL)
        return 0;
    return 1;
}

s32 gamma_command_state = STATE_SELECT;
s32 gamma_command = COMMAND_COLOR;
s32 gamma_command_keys[HELD_COUNT] = {
    -1, -1, -1, -1, -1, -1,
};
s32 gamma_command_held = 0;

s32 gamma_command_run(void)
{
    s32 result = 0;
    s32 idle = 0;
    s32 row;

    COUNT_KEY(PAD_UP, gamma_command_keys[HELD_UP], idle);
    COUNT_KEY(PAD_DOWN, gamma_command_keys[HELD_DOWN], idle);
    COUNT_KEY(PAD_RIGHT, gamma_command_keys[HELD_RIGHT], idle);
    COUNT_KEY(PAD_LEFT, gamma_command_keys[HELD_LEFT], idle);
    COUNT_KEY(KEY_OK, gamma_command_keys[HELD_OK], idle);
    COUNT_KEY(KEY_CANCEL, gamma_command_keys[HELD_CANCEL], idle);
    if (idle == HELD_COUNT)
        gamma_command_held = 0;
    else
        gamma_command_held++;
    if (gamma_command_state == STATE_SELECT) {
        gamma_commands_print();
        result |= DRAW_CURVE;
        if (REPEATS(gamma_command_held, gamma_command_keys[HELD_RIGHT], 5)) {
            if (gamma_cursor < 255)
                gamma_cursor++;
        }

        if (REPEATS(gamma_command_held, gamma_command_keys[HELD_LEFT], 5)) {
            if (gamma_cursor > 0)
                gamma_cursor--;
        }

        if (gamma_command_keys[HELD_UP] % 6 == 0) {
            if (gamma_command > COMMAND_COLOR)
                gamma_command--;
        } else if (gamma_command_keys[HELD_DOWN] % 6 == 0) {
            if (gamma_command < COMMAND_DATA)
                gamma_command++;
        }

        row = gamma_command;
        if (row > COMMAND_SLEEP)
            row++;
        text_locate(MENU_X - 2, row + 15);
        text_printf(gamma_text[TEXT_ARROW]);
        if (pads[1].pressed & KEY_OK)
            gamma_command_state = STATE_FORWARD;
        else if (pads[1].pressed & KEY_CANCEL)
            gamma_command_state = STATE_BACK;
    } else {
        if (gamma_command > COMMAND_SCALE && gamma_command_state == STATE_BACK) {
            gamma_commands_print();
            row = gamma_command;
            if (row > COMMAND_SLEEP)
                row++;
            text_locate(MENU_X - 2, row + 15);
            text_printf(gamma_text[TEXT_ARROW]);
            gamma_command_state = STATE_SELECT;
            result |= DRAW_CURVE;
            return result;
        }

        result |= DRAW_CURVE;
        switch (gamma_command) {
        case COMMAND_COLOR:
            gamma_commands_print();
            text_locate(MENU_X - 2, 15);
            text_printf(gamma_text[TEXT_ARROW]);
            if (gamma_command_state == STATE_FORWARD) {
                if (++gamma_channel > CHANNEL_BLUE)
                    gamma_channel = CHANNEL_RED;
            } else if (gamma_command_state == STATE_BACK) {
                if (--gamma_channel < CHANNEL_RED)
                    gamma_channel = CHANNEL_BLUE;
            }
            gamma_point_row = 0;
            gamma_command_state = STATE_SELECT;
            break;
        case COMMAND_SCALE:
            gamma_commands_print();
            text_locate(MENU_X - 2, 16);
            text_printf(gamma_text[TEXT_ARROW]);
            if (gamma_command_state == STATE_FORWARD) {
                if (++gamma_scale > SCALE_POLYGON)
                    gamma_scale = SCALE_NORMAL;
            } else if (gamma_command_state == STATE_BACK) {
                if (--gamma_scale < 0)
                    gamma_scale = SCALE_POLYGON;
            }
            gamma_command_state = STATE_SELECT;
            break;
        case COMMAND_SLEEP:
            if (gamma_sleep_enemies == 0) {
                gamma_sleep_enemies = 1;
                if (!(game_flags & GAME_HIDE_ENEMIES))
                    game_flags += GAME_HIDE_ENEMIES;
            } else {
                gamma_sleep_enemies = 0;
                if (game_flags & GAME_HIDE_ENEMIES)
                    game_flags -= GAME_HIDE_ENEMIES;
            }
            gamma_command_state = STATE_SELECT;
            break;
        case COMMAND_SPLINE:
            gamma_command_state = gamma_spline_edit_run();
            if (gamma_command_state == STATE_SAVE) {
                gamma_command = COMMAND_SAVE;
                gamma_command_state = STATE_FORWARD;
            }
            break;
        case COMMAND_DIRECT:
            gamma_command_state = gamma_direct_edit_run();
            if (gamma_command_state == STATE_SAVE) {
                gamma_command = COMMAND_SAVE;
                gamma_command_state = STATE_FORWARD;
            }
            break;
        case COMMAND_COPY1:
            gamma_command_state = gamma_copy_run(0);
            break;
        case COMMAND_COPY2:
            gamma_command_state = gamma_copy_run(1);
            break;
        case COMMAND_SAVE:
            gamma_command_state = gamma_bank_menu_run(0);
            break;
        case COMMAND_LOAD:
            gamma_command_state = gamma_bank_menu_run(1);
            break;
        case COMMAND_LINEAR:
            gamma_command_state = gamma_linear_run();
            break;
        case COMMAND_DATA:
            result -= DRAW_CURVE;
            gamma_command_state = gamma_data_run();
            break;
        default:
            gamma_command_state = STATE_SELECT;
            break;
        }
    }

    return result;
}

void gamma_editor_init(s32 mode)
{
    gamma_mode = mode;
    gamma_banks_init();
}

s32 gamma_editor_flags = 0;

void gamma_editor_run(void)
{
    gamma_editor_flags = gamma_command_run();
    gamma_editor_flags += DRAW_CURSOR;
    if (gamma_editor_flags & DRAW_CURVE)
        gamma_curve_draw(gamma_editor_flags);
    gamma_status_print(gamma_editor_flags);
    if (gamma_channel < CHANNEL_RED)
        gamma_channel = CHANNEL_RED;
    else if (gamma_channel > CHANNEL_BLUE)
        gamma_channel = CHANNEL_BLUE;
}
