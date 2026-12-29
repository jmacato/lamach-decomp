#include "translate.h"
#include "enemy.h"
#include "boss.h"
#include "prop.h"
#include "task.h"
#include "game.h"
#include "player.h"
#include "shot.h"
#include "vector.h"

#define NEAR_DAMAGE 8

/* The squares of the distances where the blast kills and where it only hurts. */
typedef struct {
    Task task;
    Vec position;
    s32 time;
    f32 near;
    f32 far;
    s32 owner;
} Blast;

void blast_run(Blast *blast)
{
    if ((game_flags & GAME_END_EFFECTS) || blast->time < 0) {
        task_delete(blast);
        return;
    }
    if (game_flags & GAME_STOP_EFFECTS)
        return;

    blast->time--;
    if (blast->time < 0) {
        Enemy *enemy;
        Boss *boss;
        Prop *prop;
        Vec push;
        f32 distance;

        for (enemy = enemy_list; enemy; enemy = enemy->older) {
            if (enemy->life > 0) {
                distance = vec_distance_squared(&blast->position, &enemy->position);
                if (distance < blast->far) {
                    push.x = enemy->position.x - blast->position.x;
                    push.y = 0.0f;
                    push.z = enemy->position.z - blast->position.z;
                    push = vec_unit(&push);
                    VEC_SCALE(push, 1.5);

                    enemy->last_player = blast->owner;
                    if (distance < blast->near) {
                        score_enemy_hit(blast->owner, enemy, enemy->parts, enemy->life);
                        enemy->stiff_time = 0;
                        enemy_total_add(ENEMY_KILLED);
                        enemy_die(enemy);
                    } else {
                        score_enemy_hit(blast->owner, enemy, enemy->parts, (enemy->life + 1) / 2);
                        enemy->life = (enemy->life + 1) / 2;
                        if (enemy->life <= 0) {
                            enemy->stiff_time = 1;
                            enemy_total_add(ENEMY_KILLED);
                            enemy_die(enemy);
                        }
                    }
                    enemy_blast(enemy, &push);
                }
            }
        }

        for (boss = boss_list; boss; boss = boss->older) {
            distance = vec_distance_squared(&blast->position, &boss->position);
            if (distance < blast->far) {
                if (distance < blast->near) {
                    boss->life -= NEAR_DAMAGE;
                } else {
                    boss->life--;
                }
                boss->player = blast->owner;
                if (boss->life <= 0) {
                    enemy_total_add(ENEMY_KILLED);
                    boss_defeat(boss);
                }
            }
        }

        for (prop = prop_list; prop; prop = prop->older) {
            distance = vec_distance_squared(&blast->position, &prop->position);
            if (distance < blast->far) {
                push.x = prop->position.x - blast->position.x;
                push.y = 0.0f;
                push.z = prop->position.z - blast->position.z;
                push = vec_unit(&push);
                VEC_SCALE(push, 1.0f);

                prop->player = blast->owner;
                score_add_prop(blast->owner, prop);
                if (distance < blast->near) {
                    VEC_INC(prop->velocity, push);
                    prop->life -= NEAR_DAMAGE;
                } else {
                    VEC_INC_BY(prop->velocity, push, 0.5);
                }
            }
        }
    }
}

/* The blast comes after a number of frames. The owner is the player who gets the score. */
void blast_create(Vec *position, s32 time, f32 near, f32 far, s32 owner)
{
    Blast *blast = (Blast *)task_create_last(sizeof(Blast), blast_run);

    if (blast) {
        blast->position = *position;
        blast->time = time;
        blast->near = near * near * 1.3;
        blast->far = far * far * 1.5;
        blast->owner = owner;
    }
}
