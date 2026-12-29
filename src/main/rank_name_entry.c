#include "translate.h"
#include "fast_sqrt.h"
#include "camera.h"
#include "player.h"
#include "pad.h"
#include "heap.h"
#include "result.h"
#include "model.h"
#include "image.h"
#include "settings.h"
#include "ai.h"
#include "draw.h"
#include "layer.h"
#include "render.h"
#include "screen.h"
#include "sound.h"
#include "stage.h"
#include "text.h"
#include "tiles.h"
#include "rom/culling.h"
#include "rom/scroll.h"
#include "vector.h"
#include "matrix.h"

#define NAME_LETTERS 3
#define IS_STAGE(stage) ((stage) >= 0 && (stage) < RANK_TABLES)

#define RANK_BACKUP_OFFSET 812

#define FRAMES_PER_SECOND 57
#define NAME_ENTRY_TIME (20 * FRAMES_PER_SECOND)
#define NAME_ENTRY_END_TIME -60

#define WHEEL_LETTERS 14
#define WHEEL_POSITIONS (WHEEL_LETTERS - 1)
#define WHEEL_STEP_TIME 6
#define WHEEL_SPACING 1.8

#define LETTER_SPEED_MIN 384
#define LETTER_SPEED_MAX 1920

#define FIELD_X 0.33859387f
#define FIELD_Y 0.2617994f

enum { GLYPH_NONE, GLYPH_A, GLYPH_0 = 27, GLYPH_DOT = 37, GLYPH_BACK, GLYPH_END, GLYPHS = GLYPH_END };
enum { SIGN_POINTS = 10, SIGN_COMMA, SIGN_ST, SIGN_ND, SIGN_RD, SIGN_TH };

#define BOTH_PLAYERS 2

#define LETTER_MESH 1090
#define MODEL_DOT 5302
#define MODEL_EMPTY 5884

typedef struct { const Polygon *model; s32 radius; s32 size; } Glyph;

typedef struct {
    s32 list;
    s32 radius;
    s32 size;
    u16 polys;
    u16 points;
    Polygon *model;
    Vec *pos;
    Vec *normal;
    u16 *counts;
    f32 texture_width;
    f32 texture_height;
    f32 unused_distance;
    f32 unused_factor;
    Vec position;
    Angles rotation;
} Letter;

typedef struct {
    s32 name_view;
    s32 wheel_view;
    s32 clock_view;
    s32 score;
    s16 rank;
    u16 player;
    s16 timer;
    s16 step;
    char name[2][4];
    s32 turn[2];
    s32 speed[2];
    s16 glyphs[2][4];
    Letter letters[2][NAME_LETTERS][2];
    s32 changed[2];
    s32 replaced[2];
    s16 shift[2];
    s16 offset[2];
    s16 cursor[2];
} NameEntry;

#define DRAW_NEXT(x, model) { \
    mat_translate(x, 0.0f, 0.0f); \
    mat_push(); \
    model_draw(model); \
    mat_pop(); \
}
#define SET_LIGHT(level) { \
    Vec toward; \
    toward.x = 0.3359375f; \
    toward.y = 0.484375f; \
    toward.z = 0.65625f; \
    layer_set_light(&toward, 0.95, level); \
}
#define OPEN_VIEW(view, size) { \
    view = layer_create(size); \
    if (view == 0) { \
        text_locate(15, 20); \
        text_printf("ViewPort ERROR!!"); \
    } \
    layer_set_mode(1, 0, 0, 0); \
}

/* A polygon can share points with the polygon before it. */
#define COUNT_POINTS(n, flags) { \
    n = (flags) & POLYGON_QUAD ? 4 : 3; \
    if ((flags) & 1) \
        n--; \
    if ((flags) & 2) \
        n--; \
    if ((flags) & 4) \
        n--; \
    if ((flags) & 8) \
        n--; \
}

extern NameEntry name_entry;
extern u16 image_name_entry_page;
extern u16 image_name_place_digits;
extern u16 image_name_digits;
extern u16 image_name_gunner_strips;
extern u16 rank_check_sums[16];

extern void layer_set_light();

static const char standard_name[4] = "AM3";
static const u16 standard_glyphs[3] = { 1, 13, 30 };
static const char refused_names[10][3] = {
    { 'S', 'E', 'X' },
    { 'X', 'X', 'X' },
    { 'X', 'X', 0 },
    { 0, 0, 'X' },
    { 'X', 'X', 0 },
    { 'X', 'X', 'X' },
    { '.', '.', 'X' },
    { 'X', 'X', '.' },
    { 'X' },
};

s32 rank_backup_read(s32 offset, void *data, s32 size)
{
    backup_read(RANK_BACKUP_OFFSET + offset, data, size);
    return offset + size;
}

void rank_backup_error(void)
{
}

void rank_name_check(char *name)
{
    u32 i;
    s32 j, same;

    for (i = 0; i < 10; i++) {
        same = 0;
        for (j = 0; j < 3; j++) {
            if (name[j] == refused_names[i][j])
                same++;
        }
        if (same > 2)
            string_copy(name, standard_name);
    }
}

s32 name_entry_textures[] = {
    0x00E0C0C5, 0x01F6FC48, 0x0004000C, 0x00E140C5, 0x02F6FC48, 0x0001555C, 0,
};
Rank rank_default_game[RANKS] = {
    { "TOM", 1000000, 980101 },
    { "YAM", 900000, 980101 },
    { "HAY", 800000, 980101 },
    { "MAT", 700000, 980101 },
    { "GON", 600000, 980101 },
    { "MAE", 500000, 980101 },
    { "BCD", 400000, 980101 },
    { "AZM", 300000, 980101 },
    { "KAZ", 200000, 980101 },
    { "NOM", 100000, 980101 },
};
TeamRank rank_default_game_team[RANKS] = {
    { { "SIN", "HAT" }, 1000000, 980101 },
    { { "NIS", "HIR" }, 900000, 980101 },
    { { "INO", "OZI" }, 800000, 980101 },
    { { "SZK", "KEN" }, 700000, 980101 },
    { { "TOM", "YAM" }, 600000, 980101 },
    { { "HAY", "MAT" }, 500000, 980101 },
    { { "GON", "MAE" }, 400000, 980101 },
    { { "BCD", "AZM" }, 300000, 980101 },
    { { "KAZ", "NOM" }, 200000, 980101 },
    { { "SIN", "HAT" }, 100000, 980101 },
};
Rank rank_default_stage[RANKS] = {
    { "TOM", 600000, 980101 },
    { "YAM", 590000, 980101 },
    { "HAY", 580000, 980101 },
    { "MAT", 570000, 980101 },
    { "GON", 560000, 980101 },
    { "MAE", 550000, 980101 },
    { "BCD", 540000, 980101 },
    { "AZM", 530000, 980101 },
    { "KAZ", 520000, 980101 },
    { "NOM", 510000, 980101 },
};
TeamRank rank_default_stage_team[RANKS] = {
    { { "AM3", "AM4" }, 600000, 980101 },
    { { "AM3", "AM4" }, 590000, 980101 },
    { { "AM3", "AM4" }, 580000, 980101 },
    { { "AM3", "AM4" }, 570000, 980101 },
    { { "AM3", "AM4" }, 560000, 980101 },
    { { "AM3", "AM4" }, 550000, 980101 },
    { { "AM3", "AM4" }, 540000, 980101 },
    { { "AM3", "AM4" }, 530000, 980101 },
    { { "AM3", "AM4" }, 520000, 980101 },
    { { "AM3", "AM4" }, 510000, 980101 },
};
char rank_letters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.";

void rank_letters_check(s16 *glyphs, s32 *replaced)
{
    char name[4];
    s32 i;
    u32 n;

    for (i = 0; i < NAME_LETTERS || (u16)glyphs[i] < GLYPH_DOT; i++) {
        s16 glyph = glyphs[i];

        if (glyph)
            name[i] = rank_letters[glyph - 1];
        else
            name[i] = 0;
    }
    name[3] = 0;
    for (n = 0; n < 10; n++) {
        s32 same = 0;

        for (i = 0; i < NAME_LETTERS; i++) {
            if (name[i] == refused_names[n][i])
                same++;
        }
        if (same > 2) {
            for (i = 0; i < NAME_LETTERS; i++)
                glyphs[i] = standard_glyphs[i];
            *replaced = 1;
        }
    }
}

s32 rank_find_place(s32 score, s16 stage)
{
    s32 rank;

    rank = 1;

    if (IS_STAGE(stage)) {
        if (player_count > 1) {
            while (rank_stage_team[stage][rank - 1].score > score && rank < RANKS)
                rank++;
            if (rank == RANKS)
                rank = 0;
        } else {
            while (rank_stage[stage][rank - 1].score > score && rank < RANKS)
                rank++;
            if (rank == RANKS)
                rank = 0;
        }
    } else {
        if (player_count > 1) {
            while (rank_game_team[rank - 1].score > score && rank < RANKS)
                rank++;
            if (rank == RANKS)
                rank = 0;
        } else {
            while (rank_game[rank - 1].score > score && rank < RANKS)
                rank++;
            if (rank == RANKS)
                rank = 0;
        }
    }
    return rank;
}

s32 rank_backup_write(const void *data, s32 offset, s32 size)
{
    backup_write(data, RANK_BACKUP_OFFSET + offset, size);
    return offset + size;
}

void rank_insert(s16 stage)
{
    s32 date = 0;
    s32 offset = 0;
    s32 rank;
    s32 i;

    rank = rank_find_place(name_entry.score, stage);
    if (rank != 0) {
        if (IS_STAGE(stage)) {
            if (player_count > 1) {
                if (name_entry.name[0][0] == 0)
                    string_copy(name_entry.name[0], standard_name);
                if (name_entry.name[1][0] == 0)
                    string_copy(name_entry.name[1], standard_name);
                for (i = RANKS - 1; i > rank - 1; i--)
                    rank_stage_team[stage][i] = rank_stage_team[stage][i - 1];
                for (i = 0; i < 8; i++)
                    rank_stage_team[stage][rank - 1].name[i / 4][i % 4] = name_entry.name[i / 4][i % 4];
                rank_stage_team[stage][rank - 1].score = name_entry.score;
                rank_stage_team[stage][rank - 1].date = date;
            } else {
                for (i = RANKS - 1; i > rank - 1; i--)
                    rank_stage[stage][i] = rank_stage[stage][i - 1];
                for (i = 0; i < 4; i++)
                    rank_stage[stage][rank - 1].name[i] = name_entry.name[name_entry.player][i];
                rank_stage[stage][rank - 1].score = name_entry.score;
                rank_stage[stage][rank - 1].date = date;
            }
        } else {
            if (player_count > 1) {
                for (i = RANKS - 1; i > rank - 1; i--)
                    rank_game_team[i] = rank_game_team[i - 1];
                for (i = 0; i < 8; i++)
                    rank_game_team[rank - 1].name[i / 4][i % 4] = name_entry.name[i / 4][i % 4];
                rank_game_team[rank - 1].score = name_entry.score;
                rank_game_team[rank - 1].date = date;
            } else {
                for (i = RANKS - 1; i > rank - 1; i--)
                    rank_game[i] = rank_game[i - 1];
                for (i = 0; i < 4; i++)
                    rank_game[rank - 1].name[i] = name_entry.name[name_entry.player][i];
                rank_game[rank - 1].score = name_entry.score;
                rank_game[rank - 1].date = date;
            }
        }

        offset = rank_backup_write(rank_game, offset, sizeof(rank_game));
        offset = rank_backup_write(rank_game_team, offset, sizeof(rank_game_team));
        for (i = 0; i < RANK_TABLES; i++) {
            offset = rank_backup_write(rank_stage[i], offset, sizeof(rank_stage[i]));
            offset = rank_backup_write(rank_stage_team[i], offset, sizeof(rank_stage_team[i]));
        }

        rank_check_sums[0] = crc16(rank_game, sizeof(rank_game), 0);
        rank_check_sums[1] = crc16(rank_game_team, sizeof(rank_game_team), 0);
        for (i = 0; i < RANK_TABLES; i++) {
            rank_check_sums[i * 2 + 2] = crc16(rank_stage[i], sizeof(rank_stage[i]), 0);
            rank_check_sums[i * 2 + 3] = crc16(rank_stage_team[i], sizeof(rank_stage_team[i]), 0);
        }
        for (i = 0; i < 16; i++)
            bookkeeping.sums[i] = rank_check_sums[i];
    }
}

void rank_lists_reset(void)
{
    s32 i, j, stage;

    for (i = 0; i < RANKS; i++) {
        for (j = 0; j < 4; j++)
            rank_game[i].name[j] = 0;
        rank_game[i].score = 0;
        rank_game[i].date = 0;
    }
    for (i = 0; i < RANKS; i++) {
        for (j = 0; j < 8; j++)
            rank_game_team[i].name[j / 4][j % 4] = 0;
        rank_game_team[i].score = 0;
        rank_game_team[i].date = 0;
    }
    for (stage = 0; stage < RANK_TABLES; stage++) {
        for (i = 0; i < RANKS; i++) {
            for (j = 0; j < 4; j++)
                rank_stage[stage][i].name[j] = 0;
            rank_stage[stage][i].score = 0;
            rank_stage[stage][i].date = 0;
        }
        for (i = 0; i < RANKS; i++) {
            for (j = 0; j < 8; j++)
                rank_stage_team[stage][i].name[j / 4][j % 4] = 0;
            rank_stage_team[stage][i].score = 0;
            rank_stage_team[stage][i].date = 0;
        }
    }

    for (i = 0; i < COUNT(rank_default_game); i++)
        rank_game[i] = rank_default_game[i];
    for (i = 0; i < COUNT(rank_default_game_team); i++)
        rank_game_team[i] = rank_default_game_team[i];
    for (j = 0; j < RANK_TABLES; j++) {
        for (i = 0; i < COUNT(rank_default_stage); i++)
            rank_stage[j][i] = rank_default_stage[i];
        for (i = 0; i < COUNT(rank_default_stage_team); i++)
            rank_stage_team[j][i] = rank_default_stage_team[i];
    }
}

void rank_lists_load(void)
{
    s32 offset;
    s32 i;

    offset = rank_backup_read(0, rank_game, sizeof(rank_game));
    offset = rank_backup_read(offset, rank_game_team, sizeof(rank_game_team));
    for (i = 0; i < RANK_TABLES; i++) {
        offset = rank_backup_read(offset, rank_stage[i], sizeof(rank_stage[i]));
        offset = rank_backup_read(offset, rank_stage_team[i], sizeof(rank_stage_team[i]));
    }
    for (i = 0; i < 16; i++)
        rank_check_sums[i] = bookkeeping.sums[i];

    if (rank_check_sums[0] != (u16)crc16(rank_game, sizeof(rank_game), 0))
        rank_lists_reset();
    else if (rank_check_sums[1] != (u16)crc16(rank_game_team, sizeof(rank_game_team), 0))
        rank_lists_reset();
    for (i = 0; i < RANK_TABLES; i++) {
        if (rank_check_sums[i * 2 + 2] != (u16)crc16(rank_stage[i], sizeof(rank_stage[i]), 0))
            rank_lists_reset();
        else if (rank_check_sums[i * 2 + 3] != (u16)crc16(rank_stage_team[i], sizeof(rank_stage_team[i]), 0))
            rank_lists_reset();
    }
}

void name_entry_input_print(s32 x, s32 y)
{
    s32 i;

    for (i = 0; i < 8; i++) {
        text_locate(x, y + i);
        text_printf("AD %d : %d", i, axes[i].middle);
    }
}

s32 name_letter_polygon_count(Polygon *model)
{
    s32 count = 0;
    ModelPart part;
    Polygon *current;
    u32 flags;
    s32 points;

    part.polygon = model;
    do {
        current = part.polygon;
        flags = current->flags;
        COUNT_POINTS(points, flags);
        part.polygon++;
        part.vertex += points;
        count++;
    } while (!(current->surface & SURFACE_LAST));
    return count;
}

s32 name_letter_point_count(Polygon *model)
{
    s32 count = 0;
    ModelPart part;
    Polygon *current;
    u32 flags;
    s32 points;

    part.polygon = model;
    do {
        current = part.polygon;
        flags = current->flags;
        COUNT_POINTS(points, flags);
        part.polygon++;
        part.vertex += points;
        count += points;
    } while (!(current->surface & SURFACE_LAST));
    return count;
}

void *name_letter_model_copy(const u32 *source, u32 count)
{
    u32 *copy = heap_alloc(count * sizeof(u32));
    u32 *to = copy;
    u32 i;

    for (i = 0; i < count; i++)
        *to++ = *source++;
    return copy;
}

void name_letter_reflect(Polygon *model, Vec *points, Vec *normals, u16 *counts, Vec *position, Angles *rotation,
    u16 polys, u16 unused, f32 width, f32 height, f32 bend)
{
    Vec offset;
    Vec turned;
    Matrix matrix;
    ModelPart part;
    u16 *count;
    Vec *point;
    Vec *normal;
    f32 center_u, center_v;
    f32 x, y, z;
    f32 dot, length;
    s32 i, j;

    mat_push_unit();
    mat_translate(position->x, position->y, position->z);
    if (rotation->x != 0)
        mat_rotate_z(rotation->x);
    if (rotation->y != 0)
        mat_rotate_y(rotation->y);
    if (rotation->z != 0)
        mat_rotate_x(rotation->z);
    mat_store(&matrix);

    part.polygon = model;
    count = counts;
    point = points;
    normal = normals;
    VEC_SUB(offset, matrix.pos, camera.position);
    center_u = width;
    center_v = height;

    for (i = 0; i < polys; i++, count++) {
        part.polygon++;
        for (j = 0; j < *count; j++, point++, normal++, part.vertex++) {
            x = point->x * matrix.turn[0] + point->y * matrix.turn[3] + point->z * matrix.turn[6] + offset.x;
            y = point->x * matrix.turn[1] + point->y * matrix.turn[4] + point->z * matrix.turn[7] + offset.y;
            z = point->x * matrix.turn[2] + point->y * matrix.turn[5] + point->z * matrix.turn[8] + offset.z;
            turned.x = normal->x * matrix.turn[0] + normal->y * matrix.turn[3] + normal->z * matrix.turn[6];
            turned.y = normal->x * matrix.turn[1] + normal->y * matrix.turn[4] + normal->z * matrix.turn[7];
            turned.z = normal->x * matrix.turn[2] + normal->y * matrix.turn[5] + normal->z * matrix.turn[8];
            dot = (x * turned.x + y * turned.y + z * turned.z) * bend;
            x += dot * turned.x;
            y += dot * turned.y;
            z += dot * turned.z;
            length = FAST_SQRT(x * x + y * y + z * z);
            if (length != float_zero) {
                z = z / length;
                if (z > 0.0f)
                    z = 1.0f - z;
                else if (z < 0.0f)
                    z = z + 1.0f;
                else
                    z = 1.0f;
                x = x / length * z;
                y = -(y / length) * z;
            } else {
                x = y = float_zero;
            }
            part.vertex->u = (u32)((width * x + center_u) * 8.0f);
            part.vertex->v = (u32)((height * y + center_v) * 8.0f);
        }
    }
    mat_pop();
}

void name_digit_draw(u16 x, u16 y, s32 digit)
{
    Sprite sprites[16] = {
        { 0, 0, 2, 2 },
        { 2, 0, 2, 2 },
        { 4, 0, 2, 2 },
        { 6, 0, 2, 2 },
        { 8, 0, 2, 2 },
        { 10, 0, 2, 2 },
        { 12, 0, 2, 2 },
        { 14, 0, 2, 2 },
        { 16, 0, 2, 2 },
        { 18, 0, 2, 2 },
        { 0, 2, 3, 1 },
        { 3, 2, 1, 1 },
        { 4, 2, 3, 1 },
        { 7, 2, 3, 1 },
        { 10, 2, 3, 1 },
        { 13, 2, 3, 1 },
    };

    digit = digit < 16 ? digit : 15;
    image_draw_part(x, y, sprites[digit].left, sprites[digit].top,
                    sprites[digit].width, sprites[digit].height, image_name_digits);
}

void name_place_digit_draw(u16 x, u16 y, s32 place)
{
    Sprite sprites[3] = {
        { 0, 0, 3, 3 },
        { 3, 0, 3, 3 },
        { 6, 0, 3, 3 },
    };

    if (place == 0)
        place++;
    place--;
    place = place < 3 ? place : 2;
    image_draw_part(x, y, sprites[place].left, sprites[place].top,
                    sprites[place].width, sprites[place].height, image_name_place_digits);
}

void name_score_draw(u16 x, u16 y, u32 score)
{
    s32 i, j;
    s32 commas = 0;
    s32 shown = 0;

    if (score > 99999999)
        score = 99999999;
    for (i = 0; i < 8; i++) {
        s32 power = 1;
        s32 digit;

        for (j = 0; j < 7 - i; j++)
            power *= 10;
        digit = score / power;
        digit %= 10;
        if (digit)
            shown++;
        if (shown) {
            name_digit_draw(x + i * 2 + commas, y, digit);
            if (i == 1 || i == 4)
                name_digit_draw(x + i * 2 + 2 + commas, y + 1, SIGN_COMMA);
        }
        if (i == 1 || i == 4)
            commas++;
    }
    name_digit_draw(x + 2 * 9, y + 1, SIGN_POINTS);
}

void name_place_draw(s32 x, s32 y, s32 rank)
{
    rank = rank < 100 ? rank : 99;
    if (rank < 3) {
        name_place_digit_draw(x, y, rank);
        name_digit_draw(x + 3, y + 2, rank - 1 + SIGN_ST);
    } else if (rank < 10) {
        name_digit_draw(x + 1, y + 1, rank);
        name_digit_draw(x + 3, y + 2, SIGN_TH);
    } else {
        name_digit_draw(x, y + 1, rank / 10);
        name_digit_draw(x + 2, y + 1, rank % 10);
        name_digit_draw(x + 4, y + 2, SIGN_TH);
    }
}

void name_gunner_strip_draw(s32 player)
{
    switch (player) {
    case 0:
        image_draw_part(7, 10, 0, 0, 20, 2, image_name_gunner_strips);
        break;
    case 1:
        image_draw_part(25, 10, 0, 2, 20, 2, image_name_gunner_strips);
        break;
    }
}

void name_letter_create(Letter *letter, const Polygon *model, s32 radius, s32 size, Vec *position, Angles *rotation)
{
    static const f32 sizes[8] = { 16.0f, 32.0f, 64.0f, 128.0f, 256.0f, 512.0f, 1024.0f, 2048.0f };
    Polygon *poly;
    ModelPart part;
    Vec *point;
    Vec *normal;
    u32 i, j, count, flags;

    letter->radius = radius;
    letter->size = size;
    letter->unused_distance = 3000.0f;
    letter->unused_factor = 0.5f;
    rom_bank_select(BANK_CULLING);
    letter->model = name_letter_model_copy((const u32 *)model, size);
    letter->polys = name_letter_polygon_count(letter->model);
    letter->points = name_letter_point_count(letter->model);
    letter->pos = heap_alloc(letter->points * sizeof(Vec));
    letter->normal = heap_alloc(letter->points * sizeof(Vec));
    letter->counts = heap_alloc(letter->polys * sizeof(u16));

    poly = letter->model;
    point = letter->pos;
    normal = letter->normal;
    letter->texture_width = sizes[SIZE_WIDTH(poly->size)];
    letter->texture_height = sizes[SIZE_HEIGHT(poly->size)];
    for (i = 0; i < letter->polys; i++) {
        flags = poly->flags;
        COUNT_POINTS(count, flags);
        poly->pattern |= PATTERN_MIRROR_U | PATTERN_MIRROR_V;
        part.polygon = poly + 1;
        letter->counts[i] = count;
        for (j = 0; j < count; j++, part.vertex++, point++, normal++) {
            point->x = (f32)part.vertex->x / 2048.0f;
            point->y = (f32)part.vertex->y / 2048.0f;
            point->z = (f32)part.vertex->z / 2048.0f;
            normal->x = (f32)part.vertex->normal_x / 128.0f;
            normal->y = (f32)part.vertex->normal_y / 128.0f;
            normal->z = (f32)part.vertex->normal_z / 128.0f;
        }
        poly = part.polygon;
    }

    letter->position = *position;
    letter->rotation.x = rotation->x;
    letter->rotation.y = rotation->y;
    letter->rotation.z = rotation->z;
}

void name_letter_free(Letter *letter)
{
    if (letter) {
        if (letter->counts)
            heap_free(letter->counts);
        if (letter->normal)
            heap_free(letter->normal);
        if (letter->pos)
            heap_free(letter->pos);
        if (letter->model)
            heap_free(letter->model);
    }
}

void name_letter_update(Letter *letter)
{
    name_letter_reflect(letter->model, letter->pos, letter->normal, letter->counts,
        &letter->position, &letter->rotation, letter->polys, letter->points,
        letter->texture_width, letter->texture_height, -1.078f);
}

void name_letter_draw(Letter *letter)
{
    letter->list = shape_upload(letter->model, letter->size);
    mat_push();
    TRANSLATE(letter->position);
    if (letter->rotation.z)
        mat_rotate_z(letter->rotation.z);
    if (letter->rotation.y)
        mat_rotate_y(letter->rotation.y);
    if (letter->rotation.x)
        mat_rotate_x(letter->rotation.x);
    node_draw_model(letter->list, letter->radius, 0);
    mat_pop();
}

Glyph name_glyphs[] = {
    { letter_empty, LETTER_MESH, 230 },
    { letter_a, LETTER_MESH, 992 },
    { letter_b, LETTER_MESH, 1163 },
    { letter_c, LETTER_MESH, 1093 },
    { letter_d, LETTER_MESH, 780 },
    { letter_e, LETTER_MESH, 872 },
    { letter_f, LETTER_MESH, 773 },
    { letter_g, LETTER_MESH, 1143 },
    { letter_h, LETTER_MESH, 895 },
    { letter_i, LETTER_MESH, 437 },
    { letter_j, LETTER_MESH, 765 },
    { letter_k, LETTER_MESH, 1059 },
    { letter_l, LETTER_MESH, 544 },
    { letter_m, LETTER_MESH, 937 },
    { letter_n, LETTER_MESH, 708 },
    { letter_o, LETTER_MESH, 886 },
    { letter_p, LETTER_MESH, 902 },
    { letter_q, LETTER_MESH, 1108 },
    { letter_r, LETTER_MESH, 1123 },
    { letter_s, LETTER_MESH, 1077 },
    { letter_t, LETTER_MESH, 666 },
    { letter_u, LETTER_MESH, 765 },
    { letter_v, LETTER_MESH, 765 },
    { letter_w, LETTER_MESH, 914 },
    { letter_x, LETTER_MESH, 1200 },
    { letter_y, LETTER_MESH, 980 },
    { letter_z, LETTER_MESH, 872 },
    { letter_0, LETTER_MESH, 886 },
    { letter_1, LETTER_MESH, 601 },
    { letter_2, LETTER_MESH, 1086 },
    { letter_3, LETTER_MESH, 1166 },
    { letter_4, LETTER_MESH, 773 },
    { letter_5, LETTER_MESH, 986 },
    { letter_6, LETTER_MESH, 1100 },
    { letter_7, LETTER_MESH, 601 },
    { letter_8, LETTER_MESH, 1458 },
    { letter_9, LETTER_MESH, 1109 },
    { letter_dot, LETTER_MESH, 595 },
    { letter_back, LETTER_MESH, 532 },
    { letter_end, LETTER_MESH, 1195 },
};

void name_letter_show(u16 player, s32 place, Vec *position, Angles *rotation, s32 side, s32 glyph)
{
    s32 replaced;

    if (name_entry.cursor[player] == place
        || !name_entry.letters[player][place][side].list
        || name_entry.changed[player] == place
        || name_entry.replaced[player]) {
        if (name_entry.letters[player][place][side].list)
            name_letter_free(&name_entry.letters[player][place][side]);
        name_letter_create(&name_entry.letters[player][place][side], name_glyphs[glyph].model,
            name_glyphs[glyph].radius, name_glyphs[glyph].size, position, rotation);
        name_letter_update(&name_entry.letters[player][place][side]);
        if (name_entry.changed[player] == place)
            name_entry.changed[player] = -1;
        replaced = name_entry.replaced[player];
        if (replaced && place == NAME_LETTERS - 1)
            name_entry.replaced[player] = 0;
    }
    name_entry.letters[player][place][side].position = *position;
    name_entry.letters[player][place][side].rotation.x = rotation->x;
    name_entry.letters[player][place][side].rotation.y = rotation->y;
    name_entry.letters[player][place][side].rotation.z = rotation->z;
    name_letter_draw(&name_entry.letters[player][place][side]);
}

s32 name_entry_is_empty(void)
{
    if (player_count > 1) {
        if (active_player_count > 1)
            name_entry.player = BOTH_PLAYERS;
        else if (players[0].flags & PLAYER_OUT)
            name_entry.player = 1;
        else
            name_entry.player = 0;
    } else if (players[0].flags & PLAYER_PLAYING) {
        name_entry.player = 0;
    } else {
        name_entry.player = 1;
    }
    if (name_entry.player > 1) {
        if (name_entry.name[0][0] == 0 && name_entry.name[1][0] == 0)
            return 2;
    } else if (name_entry.name[name_entry.player][0] == 0) {
        return 1;
    }
    return 0;
}

void name_entry_score_save(s16 stage)
{
    if (name_entry.player > 1) {
        if (IS_STAGE(stage))
            name_entry.score = players[0].stage_score + players[1].stage_score;
        else
            name_entry.score = players[0].score + players[1].score;
    } else {
        if (IS_STAGE(stage))
            name_entry.score = players[name_entry.player].stage_score;
        else
            name_entry.score = players[name_entry.player].score;
    }
    rank_insert(stage);
}

void name_entry_start(s16 stage)
{
    s32 i, j, k;

    rank_lists_load();
    name_entry.timer = NAME_ENTRY_TIME;
    name_entry.step = 0;
    for (i = 0; i < 4; i++) {
        name_entry.name[0][i] = 0;
        name_entry.name[1][i] = 0;
    }
    for (i = 0; i < 2; i++) {
        name_entry.turn[i] = 0;
        name_entry.speed[i] = 0;
        name_entry.glyphs[i][0] = 0;
        name_entry.glyphs[i][1] = 0;
        name_entry.glyphs[i][2] = 0;
        name_entry.glyphs[i][3] = 0;
        name_entry.shift[i] = 0;
        name_entry.offset[i] = 0;
        name_entry.cursor[i] = 0;
        name_entry.changed[i] = -1;
        name_entry.replaced[i] = 0;
    }

    if (player_count > 1) {
        if (IS_STAGE(stage))
            name_entry.score = players[0].stage_score + players[1].stage_score;
        else
            name_entry.score = players[0].score + players[1].score;
        if (active_player_count > 1)
            name_entry.player = BOTH_PLAYERS;
        else if (players[0].flags & PLAYER_OUT)
            name_entry.player = 1;
        else
            name_entry.player = 0;
    } else {
        if (players[0].flags & PLAYER_PLAYING)
            name_entry.player = 0;
        else
            name_entry.player = 1;
        if (IS_STAGE(stage))
            name_entry.score = players[name_entry.player].stage_score;
        else
            name_entry.score = players[name_entry.player].score;
    }

    name_entry.rank = rank_find_place(name_entry.score, stage);
    plane_set_mode(LAYER_FRONT, 0, 1, -1);
    plane_set_mode(LAYER_BACK, 0, 0, -1);
    rom_bank_select(BANK_SCROLL);
    tile_page_clear();
    image_free_all();
    image_name_entry_page = image_load(picture_name_entry);
    image_name_place_digits = image_load(picture_digits_name_entry);
    image_name_digits = image_load(picture_digits_name_entry_places);
    image_name_gunner_strips = image_load(picture_name_entry_gunners);

    texture_list_clear();
    if (name_entry.rank == 0)
        staff_roll_set_ending(0);
    else if (name_entry.rank <= 10)
        staff_roll_set_ending(2);
    else
        staff_roll_set_ending(1);
    for (i = 0; i < 2; i++) {
        for (j = 0; j < NAME_LETTERS; j++) {
            for (k = 0; k < 2; k++) {
                name_entry.letters[i][j][k].list = 0;
                name_entry.letters[i][j][k].counts = 0;
                name_entry.letters[i][j][k].normal = 0;
                name_entry.letters[i][j][k].pos = 0;
                name_entry.letters[i][j][k].model = 0;
            }
        }
    }
    sound_play_music(BGM_RANKING);
    sound_play(VOICE_NAME_ENTRY);
    texture_send_vrom(name_entry_textures, 1);
}

void name_entry_reset(void)
{
    s32 i;

    name_entry.timer = NAME_ENTRY_TIME;
    name_entry.step = 0;
    for (i = 0; i < 4; i++) {
        name_entry.name[0][i] = 0;
        name_entry.name[1][i] = 0;
    }
    for (i = 0; i < 2; i++) {
        name_entry.turn[i] = 0;
        name_entry.speed[i] = 0;
        name_entry.glyphs[i][0] = 0;
        name_entry.glyphs[i][1] = 0;
        name_entry.glyphs[i][2] = 0;
        name_entry.glyphs[i][3] = 0;
        name_entry.shift[i] = 0;
        name_entry.offset[i] = 0;
        name_entry.cursor[i] = 0;
        name_entry.changed[i] = -1;
    }
}

void name_entry_name_draw(s32 player, s32 left)
{
    Vec position;
    s32 i;
    s32 glyph;

    name_entry.turn[player] += name_entry.speed[player];
    if (name_entry.shift[player] < 0 && name_entry.speed[player] > -LETTER_SPEED_MAX) {
        if (name_entry.speed[player] > 0)
            name_entry.speed[player] = 0;
        name_entry.speed[player] -= LETTER_SPEED_MIN;
    }
    if (name_entry.shift[player] > 0 && name_entry.speed[player] < LETTER_SPEED_MAX) {
        if (name_entry.speed[player] < 0)
            name_entry.speed[player] = 0;
        name_entry.speed[player] += LETTER_SPEED_MIN;
    }
    name_entry.speed[player] *= 0.98;
    if (name_entry.speed[player] > -LETTER_SPEED_MIN && name_entry.speed[player] < LETTER_SPEED_MIN) {
        if (name_entry.speed[player] > 0)
            name_entry.speed[player] = LETTER_SPEED_MIN;
        else
            name_entry.speed[player] = -LETTER_SPEED_MIN;
    }

    OPEN_VIEW(name_entry.name_view, 50);
    layer_set_view(left, 0.0f, left + 248, 384.0f, FIELD_X, -FIELD_X, FIELD_Y, -FIELD_Y);
    SET_LIGHT(170);
    camera.position.y = camera.position.x = 0.0f;
    camera.position.z = 23.5f;
    camera_direction.y = camera_direction.x = 0.0f;
    camera_direction.z = 1.0f;
    camera.position.x = 0.0f;
    camera.position.y = 0.0f;

    for (i = 0; i < NAME_LETTERS; i++) {
        Angles rotation;

        position.x = i * 3.94 + -3.94;
        position.y = 0.88f;
        if (player_count > 1)
            position.z = 20.0f;
        else
            position.z = 17.0f;
        mat_push_unit();
        if (name_entry.cursor[player] >= NAME_LETTERS)
            mat_translate(0.0f, 0.0f, -0.66f);
        rotation.x = 0;
        rotation.y = 0;
        rotation.z = 0;
        if (i == name_entry.cursor[player])
            rotation.y = name_entry.turn[player];
        glyph = name_entry.glyphs[player][i];
        name_letter_show(player, i, &position, &rotation, 0, glyph);
        rotation.y += 0x8000;
        name_letter_show(player, i, &position, &rotation, 1, glyph);
        mat_pop();
    }
}

s32 name_wheel_models_1p[] = {
    6528, 5299, 5300, 5301, 5303, 5306, 5309, 5310, 5311, 5312, 5313, 5314, 5315, 5316, 5318, 5320,
    5321, 5322, 5323, 5326, 5329, 5330, 5331, 5332, 5333, 5335, 5337, 5336, 5319, 5328, 5327, 5308,
    5307, 5325, 5324, 5304, 5317, 5302, 5334, 5305,
};

void name_entry_clock_draw(s32 time)
{
    s32 i;
    s32 digits[4];

    if (time > 0) {
        digits[0] = name_wheel_models_1p[GLYPH_0 + time / FRAMES_PER_SECOND / 10];
        digits[1] = name_wheel_models_1p[GLYPH_0 + time / FRAMES_PER_SECOND % 10];
        digits[2] = name_wheel_models_1p[GLYPH_0 + time % FRAMES_PER_SECOND / 10];
        digits[3] = name_wheel_models_1p[GLYPH_0 + time % FRAMES_PER_SECOND % 10];
    } else {
        for (i = 0; i < 4; i++)
            digits[i] = name_wheel_models_1p[GLYPH_0];
    }

    OPEN_VIEW(name_entry.clock_view, 10);
    layer_set_view(0.0f, 0.0f, 496.0f, 384.0f, FIELD_X, -FIELD_X, FIELD_Y, -FIELD_Y);

    mat_push_unit();
    mat_translate(17.65f, -14.75f, 60.0f);
    DRAW_NEXT(-4.44f, digits[0]);
    DRAW_NEXT(1.72f, digits[1]);
    DRAW_NEXT(1.0f, MODEL_DOT);
    DRAW_NEXT(1.72f, digits[2]);
    DRAW_NEXT(1.72f, digits[3]);
    mat_pop();
}

s32 name_wheel_models_2p[] = {
    6528, 5299, 5300, 5301, 5303, 5306, 5309, 5310, 5311, 5312, 5313, 5314, 5315, 5316, 5318, 5320,
    5321, 5322, 5323, 5326, 5329, 5330, 5331, 5332, 5333, 5335, 5337, 5336, 5319, 5328, 5327, 5308,
    5307, 5325, 5324, 5304, 5317, 5302, 5334, 5305,
};

void name_entry_wheel_draw(s32 player)
{
    s32 title = 0;
    s32 *models = 0;
    f32 y = 0.0f;
    s32 count;
    s32 i;

    OPEN_VIEW(name_entry.wheel_view, 60);
    layer_set_view(0.0f, 0.0f, 496.0f, 384.0f, FIELD_X, -FIELD_X, FIELD_Y, -FIELD_Y);
    SET_LIGHT(140);
    switch (player) {
    case 0:
        models = name_wheel_models_1p;
        title = 2895;
        y = -3.4f;
        break;
    case 1:
        models = name_wheel_models_2p;
        title = 2896;
        y = -5.6f;
        break;
    }

    count = GLYPHS;
    mat_push_unit();
    mat_translate(0.0f, y, 30.0f);
    mat_push();
    mat_translate(((f32)name_entry.offset[player] - 6.0) * WHEEL_SPACING + 0.01, 0.05f, 0.0f);
    mat_scale(0.8f, 0.6f, 0.6f);
    model_draw(title);
    mat_push();
    mat_translate(0.92f, -0.92f, 0.0f);
    mat_scale(0.5f, 0.5f, 0.5f);
    if (player == 0)
        model_draw(529);
    else
        model_draw(578);
    mat_pop();
    mat_pop();

    mat_translate(((f32)name_entry.shift[player] / 6.0f + 6.0) * -WHEEL_SPACING, 0.0f, 0.0f);
    mat_rotate_x(-4096);
    for (i = 0; i < WHEEL_LETTERS; i++) {
        s32 glyph = name_entry.glyphs[player][name_entry.cursor[player]] - name_entry.offset[player] + i;

        mat_push();
        mat_translate(i * WHEEL_SPACING, 0.0f, 0.0f);
        mat_rotate_y(-1310);
        mat_scale(0.6f, 0.6f, 0.6f);
        if (glyph > count)
            model_draw(models[glyph - count]);
        else if (glyph <= 0)
            model_draw(models[glyph + count]);
        else
            model_draw(models[glyph]);
        mat_pop();
    }
    mat_pop();
}

s32 name_entry_letter_choose(s32 player)
{
    Range *ranges;
    s32 value, count, range, step, first, glyph, i;

    if (player == 0)
        value = axes[0].now;
    else
        value = axes[1].now;
    count = GLYPHS;
    ranges = game_settings.ranges.gun;
    range = ranges[player].max_x - ranges[player].min_x;
    first = name_entry.glyphs[player][name_entry.cursor[player]] - name_entry.offset[player];
    step = range / WHEEL_POSITIONS;
    for (i = 0; i < WHEEL_POSITIONS; i++) {
        Range *current = &ranges[player];

        if (value - current->min_x > step * i)
            name_entry.offset[player] = i;
    }

    if (name_entry.shift[player] > 0)
        name_entry.shift[player]--;
    if (name_entry.shift[player] < 0)
        name_entry.shift[player]++;
    glyph = first + name_entry.offset[player];
    if (name_entry.shift[player] == 0) {
        if (name_entry.offset[player] == 0) {
            glyph = first - 1;
            name_entry.shift[player] = WHEEL_STEP_TIME;
        }
        if (name_entry.offset[player] == WHEEL_POSITIONS - 1) {
            glyph = first + WHEEL_POSITIONS;
            name_entry.shift[player] = -WHEEL_STEP_TIME;
        }
    }

    if (glyph > count)
        glyph -= count;
    if (glyph <= 0)
        glyph += count;
    return glyph;
}

void name_entry_player_run(s32 player, s32 left)
{
    s32 fire;

    if (player == 0)
        fire = pads[0].pressed & PAD_TRIGGER;
    else
        fire = pads[1].pressed & PAD_TRIGGER;

    name_entry.glyphs[player][name_entry.cursor[player]] = name_entry_letter_choose(player);
    if (fire && name_entry.cursor[player] < NAME_LETTERS) {
        name_entry.changed[player] = name_entry.cursor[player];
        switch ((u32)name_glyphs[name_entry.glyphs[player][name_entry.cursor[player]]].model) {
        case (u32)letter_empty:
            break;
        case (u32)letter_back:
            if (name_entry.cursor[player] > 0) {
                name_entry.cursor[player]--;
                name_entry.glyphs[player][name_entry.cursor[player]]
                    = name_entry.glyphs[player][name_entry.cursor[player] + 1];
                name_entry.glyphs[player][name_entry.cursor[player] + 1] = 0;
            }
            break;
        case (u32)letter_end:
            name_entry.cursor[player] = NAME_LETTERS;
            rank_letters_check(name_entry.glyphs[player], &name_entry.replaced[player]);
            break;
        default:
            if (name_entry.cursor[player] < NAME_LETTERS)
                name_entry.cursor[player]++;
            if (name_entry.cursor[player] > 0)
                name_entry.glyphs[player][name_entry.cursor[player]]
                    = name_entry.glyphs[player][name_entry.cursor[player] - 1];
            if (name_entry.cursor[player] == NAME_LETTERS) {
                name_entry.glyphs[player][NAME_LETTERS] = GLYPH_END;
                rank_letters_check(name_entry.glyphs[player], &name_entry.replaced[player]);
            }
            break;
        }
        if (player)
            sound_play(SE_NAME_LETTER_2);
        else
            sound_play(SE_NAME_LETTER_1);
    }

    name_entry_name_draw(player, left);
    if (name_entry.cursor[player] < NAME_LETTERS)
        name_entry_wheel_draw(player);
}

void name_entry_text_make(s16 *glyphs, char *name)
{
    s32 i;

    for (i = 0; i < NAME_LETTERS || (u16)glyphs[i] < GLYPH_DOT; i++) {
        s16 glyph = glyphs[i];

        if (glyph)
            name[i] = rank_letters[glyph - 1];
        else
            name[i] = 0;
    }
    name[3] = 0;
    rank_name_check(name);
}

s32 name_entry_run(s16 stage)
{
    u32 n;
    s32 i, j;

    if (name_entry.rank <= 0)
        return 1;
    if (name_entry.timer == NAME_ENTRY_TIME - 1)
        sound_play(VOICE_NAME_ENTRY_END);
    for (n = 0; n <= 0xFFFF; n++)
        ;
    for (n = 0; n < 256; n++) {
        mat_push_unit();
        mat_translate(n % 1000, 0.0f, 0.0f);
        model_draw(MODEL_EMPTY);
        mat_pop();
    }

    if (name_entry.timer >= 0) {
        if (name_entry.player == BOTH_PLAYERS) {
            if (name_entry.cursor[0] >= NAME_LETTERS && name_entry.cursor[1] >= NAME_LETTERS)
                name_entry.timer = 0;
        } else if (name_entry.cursor[name_entry.player] >= NAME_LETTERS) {
            name_entry.timer = 0;
        }
    }
    if (name_entry.timer < 0) {
        name_entry.changed[0] = name_entry.cursor[0];
        name_entry.changed[1] = name_entry.cursor[1];
        name_entry.cursor[0] = NAME_LETTERS;
        name_entry.cursor[1] = NAME_LETTERS;
        rank_letters_check(name_entry.glyphs[0], &name_entry.replaced[0]);
        rank_letters_check(name_entry.glyphs[1], &name_entry.replaced[1]);
    }

    if (name_entry.timer > NAME_ENTRY_END_TIME) {
        image_draw(BACK_COLUMN, 0, image_name_entry_page);
        name_place_draw(15, 6, name_entry.rank);
        name_score_draw(26, 7, name_entry.score);
    }
    if (name_entry.player == BOTH_PLAYERS) {
        name_entry_player_run(0, 0);
        name_entry_player_run(1, 248);
    } else {
        name_entry_player_run(name_entry.player, 124);
    }
    SELECT_LAYER(world_layer);

    name_entry.timer--;
    name_entry_clock_draw(name_entry.timer);
    if (name_entry.timer <= NAME_ENTRY_END_TIME) {
        if (player_count > 1) {
            name_entry_text_make(name_entry.glyphs[0], name_entry.name[0]);
            name_entry_text_make(name_entry.glyphs[1], name_entry.name[1]);
        } else {
            name_entry_text_make(name_entry.glyphs[name_entry.player], name_entry.name[name_entry.player]);
        }
        rank_insert(stage);
        for (i = 0; i < NAME_LETTERS; i++) {
            for (j = 0; j < 2; j++) {
                if (name_entry.letters[0][i][j].list)
                    name_letter_free(&name_entry.letters[0][i][j]);
                if (name_entry.letters[1][i][j].list)
                    name_letter_free(&name_entry.letters[1][i][j]);
            }
        }
        image_free_all();
        return 1;
    }
    return 0;
}

s32 unused_name_entry_range[] = {
    50, 200,
};

