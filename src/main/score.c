#include "translate.h"
#include "enemy.h"
#include "player.h"
#include "boss.h"
#include "prop.h"
#include "game.h"
#include "camera.h"
#include "image.h"
#include "screen.h"
#include "stage.h"

/* The newest popup is the last one. */
#define POPUP_COUNT 8
#define POPUP_NEWEST (POPUP_COUNT - 1)
#define POPUP_TIME 20

/* Bits of Popup.flags */
#define POPUP_VISIBLE 1
#define POPUP_FRESH 2
#define POPUP_STAR 4

/* The kind of popup that has a star in front of the number */
#define POPUP_KIND_STAR 2

#define POINTS_ENEMY 100
#define POINTS_DEAD_ENEMY 10
#define POINTS_FRIEND (-5000)
#define POINTS_BOSS 11

typedef struct {
    s32 number;
    u16 flags;
    u16 font;
    u16 time;
    Vec position;
    Vec velocity;
} Popup;

typedef struct {
    u16 unused;
    u16 font;
} PopupStyle;

#define ADD_SCORE(player, points) { \
    players[player].score += (points); \
    players[player].stage_score += (points); \
}

extern s32 score_popup_countdown[2];
extern Popup score_popups[2][POPUP_COUNT];
extern s32 score_popup_timers[2];

void score_popup_clear(s32 player)
{
    s32 i;

    for (i = 0; i < POPUP_COUNT; i++)
        score_popups[player][i].flags = 0;
    score_popup_timers[player] = 0;
    score_popup_countdown[player] = 0;
}

void score_popup_run(void)
{
    s32 i, j;
    u8 line[16];

    if (stage_end_flags & STAGE_DECIDED || screen_display_on == 0)
        return;
    for (i = 0; i < 2; i++) {
        if (score_popup_countdown[i] > 0)
            score_popup_countdown[i]--;
        if (players[i].flags & PLAYER_PLAYING) {
            letters_set_view(0, 0);
            for (j = 0; j < POPUP_COUNT; j++) {
                if (score_popups[i][j].flags) {
                    letters_set_font(score_popups[i][j].font);
                    if (score_popups[i][j].flags & POPUP_STAR) {
                        line[0] = '*';
                        number_to_text(score_popups[i][j].number, line + 1);
                    } else {
                        number_to_text(score_popups[i][j].number, line);
                    }
                }
            }
        }
        if (!(game_flags & GAME_STOP_PLAYERS) && ++score_popup_timers[i] > POPUP_TIME) {
            for (j = 0; j < POPUP_NEWEST; j++)
                score_popups[i][j] = score_popups[i][j + 1];
            score_popups[i][j].flags = 0;
            score_popup_timers[i] = 0;
        }
    }
}

const PopupStyle score_popup_styles[] = {
    { 0, 0 },
    { 0, 2 },
    { 0, 0 },
    { 0, 1 },
    { 0, 4 },
    { 0, 3 },
};

void score_popup_add(s32 player, s32 number, s32 kind, Vec *place)
{
    s32 i;

    if (player)
        player = 1;
    for (i = 0; i < POPUP_NEWEST; i++)
        score_popups[player][i] = score_popups[player][i + 1];
    if (score_popups[player][POPUP_NEWEST - 1].flags & POPUP_FRESH)
        score_popups[player][POPUP_NEWEST - 1].time >>= 1;
    score_popups[player][POPUP_NEWEST].flags = POPUP_VISIBLE | POPUP_FRESH;
    if (kind == POPUP_KIND_STAR)
        score_popups[player][POPUP_NEWEST].flags = POPUP_VISIBLE | POPUP_FRESH | POPUP_STAR;
    score_popups[player][POPUP_NEWEST].number = number;
    score_popups[player][POPUP_NEWEST].font = score_popup_styles[kind].font;
    score_popups[player][POPUP_NEWEST].time = POPUP_TIME;
    camera_view_point(place, &score_popups[player][POPUP_NEWEST].position);
    switch (kind) {
    case 4:
    case 5:
        score_popups[player][POPUP_NEWEST].velocity.x = 0.0f;
        score_popups[player][POPUP_NEWEST].velocity.y = 0.4f;
        score_popups[player][POPUP_NEWEST].velocity.z = 0.0f;
        break;
    case 1:
        score_popups[player][POPUP_NEWEST].velocity.x = 0.0f;
        score_popups[player][POPUP_NEWEST].velocity.y = 1.5f;
        score_popups[player][POPUP_NEWEST].velocity.z = 0.0f;
        /* no break */
    default:
        score_popups[player][POPUP_NEWEST].velocity.x = 0.0f;
        score_popups[player][POPUP_NEWEST].velocity.y = 0.8f;
        score_popups[player][POPUP_NEWEST].velocity.z = -0.2f;
        break;
    }
    if (player == 0)
        score_popups[0][POPUP_NEWEST].velocity.x = -0.5f;
    else
        score_popups[player][POPUP_NEWEST].velocity.x = 0.5f;
    score_popup_timers[player] = 0;
}

void score_show(s32 player, s32 score, Vec *place)
{
    s32 x, y;

    if (score) {
        camera_screen_point(place, &x, &y);
        bonus_popup_start(x, y, score, 1, (player_count - 1) * (player + 1));
    }
}

void score_show_actor(s32 player, s32 score, Vec *place)
{
    s32 x, y;

    if (score) {
        camera_screen_point(place, &x, &y);
        bonus_popup_start(x, y, score, 1, (player_count - 1) * (player + 1));
    }
}

void score_add_prop(u32 player, Prop *prop)
{
    s32 hits;

    if (player > 1)
        return;
    player_hits_keep(player);
    if (players[player].flags & PLAYER_PLAYING) {
        hits = player_hits_get(player);
        players[player].stage_score += prop_kinds[prop->type].score * hits;
        players[player].score += prop_kinds[prop->type].score * hits;
        score_show(player, prop_kinds[prop->type].score * hits, &prop->position);
    }
}

void score_add_prop_silent(u32 player, Prop *prop)
{
    s32 hits;

    if (player > 1)
        return;
    player_hits_keep(player);
    if (players[player].flags & PLAYER_PLAYING) {
        hits = player_hits_get(player);
        players[player].stage_score += prop_kinds[prop->type].score * hits;
        players[player].score += prop_kinds[prop->type].score * hits;
    }
}

void score_add(u32 player, s32 score, Vec *place)
{
    s32 hits;

    if (player > 1)
        return;
    player_hits_keep(player);
    if (players[player].flags & PLAYER_PLAYING) {
        hits = player_hits_get(player);
        ADD_SCORE(player, score * hits);
        score_show(player, score * hits, place);
    }
}

void score_enemy_first_hit(s32 player, Enemy *enemy, Part *part, s32 damage)
{
    s32 hits = player_hits_get(player);

    enemy->part_score = part_scores[part->type];
    enemy->combo = 1;
    enemy->combo_step = 1;
    enemy->score = enemy->part_score + POINTS_ENEMY;
    ADD_SCORE(player, hits * enemy->part_score);
}

void score_enemy_combo_grow(Enemy *enemy)
{
    if (enemy->life > 0)
        enemy->combo_step++;
}

void score_enemy_combo_hit(s32 player, Enemy *enemy, Part *part, s32 damage)
{
    s32 hits = player_hits_get(player);

    enemy->combo = enemy->combo + enemy->combo_step;
    enemy->score += enemy->combo * enemy->part_score;
    ADD_SCORE(player, enemy->combo * enemy->part_score * hits);
}

void score_enemy_dead_hit(s32 player, Enemy *enemy, Part *part)
{
    s32 score;

    enemy->combo = enemy->combo + enemy->combo_step;
    score = enemy->combo * POINTS_DEAD_ENEMY * player_hits_get(player);
    ADD_SCORE(player, score);
    enemy->score += enemy->combo * POINTS_DEAD_ENEMY;
}

void score_enemy_hit(u32 player, Enemy *enemy, Part *part, s32 damage)
{
    if (player > 1)
        return;
    player_hits_keep(player);
    if (players[player].flags & PLAYER_PLAYING) {
        if (enemy->life <= 0)
            score_enemy_dead_hit(player, enemy, part);
        else if (!(MOTION_FLAGS(enemy) & MF_HIT) && enemy->hit_time == 0)
            score_enemy_first_hit(player, enemy, part, damage);
        else
            score_enemy_combo_hit(player, enemy, part, damage);
    }
}

void score_enemy_defeated(u32 player, Enemy *enemy)
{
    Vec place;
    s32 hits;

    if (player > 1)
        return;
    if (players[player].flags & PLAYER_PLAYING) {
        place = enemy->position;
        hits = player_hits_get(player);
        place.y += 20.0f;
        ADD_SCORE(player, hits * enemy->score);
        score_show_actor(player, hits * enemy->score, &enemy->parts[PART_HEAD].pos);
    }
    player_hits_add(player);
}

void score_empty(void)
{
}

void score_friend_hit(u32 player, Enemy *friend)
{
    if (player > 1)
        return;
    player_hits_keep(player);
    if (players[player].flags & PLAYER_PLAYING) {
        player_hits_get(player);
        ADD_SCORE(player, POINTS_FRIEND);
        players[player].casualties++;
        score_show_actor(player, POINTS_FRIEND, &friend->center);
    }
}

void score_boss_hit(Boss *boss)
{
    u32 player = boss->player;
    s32 hits;

    if (player > 1)
        return;
    player_hits_keep(player);
    if (players[player].flags & PLAYER_PLAYING) {
        hits = player_hits_get(player);
        ADD_SCORE(player, hits * POINTS_BOSS);
    }
}

void score_boss_defeated(Boss *boss)
{
    u32 player = boss->player;
    s32 hits;

    if (player > 1)
        return;
    if (players[player].flags & PLAYER_PLAYING) {
        hits = player_hits_get(player);
        ADD_SCORE(player, hits * boss_kinds[boss->type].score);
        score_show_actor(boss->player, hits * boss_kinds[boss->type].score, &boss->center);
    }
}
