#include "translate.h"
#include "enemy.h"
#include "ai.h"
#include "player.h"
#include "group.h"
#include "message.h"
#include "game.h"
#include "civilian.h"
#include "prop.h"
#include "stage.h"

extern const GroupTable *group_table;
extern s32 group_number;
extern s32 group_order;
extern Vehicle *group_parent;
extern s32 group_index;

#define SEND(id, code) message_send(id, code, sizeof(s32))->value

Enemy *group_member_create(const GroupEntry *entry, Vehicle *parent, s32 type)
{
    Enemy *enemy;

    enemy = enemy_create(entry->position.x, entry->position.y, entry->position.z,
            entry->rotation.x, entry->rotation.y, entry->rotation.z, parent, type);
    if (type == ENEMY_BIKE_RIDER)
        SEND(prop_create_id(entry->position.x, entry->position.y, entry->position.z,
                entry->rotation.x, entry->rotation.y, entry->rotation.z, 0, PROP_FAST_BIKE),
                MESSAGE_SET_PARENT) = enemy->id;
    return enemy;
}

s32 group_create(const GroupTable *table, s32 group, s32 order, Vehicle *parent)
{
    s32 i, count;

    if (table == 0)
        return 0;
    count = 0;
    for (i = 0; table->entries[i].type; i++) {
        if (table->entries[i].group == group) {
            group_member_create(&table->entries[i], parent,
                    table->types[table->entries[i].type - 1])->target_rank = order;
            count++;
        }
    }
    return count;
}

s32 group_first_create(const GroupTable *table, s32 group, s32 order, Vehicle *parent)
{
    Enemy *enemy;
    s32 i, id;

    group_index = 0;
    if (table == 0)
        return 0;
    id = 0;
    for (i = 0; table->entries[i].type; i++) {
        if (table->entries[i].group == group) {
            enemy = group_member_create(&table->entries[i], parent, table->types[table->entries[i].type - 1]);
            enemy->target_rank = order;
            id = enemy->id;
            group_table = table;
            group_number = group;
            group_order = order;
            group_parent = parent;
            group_index = i;
            break;
        }
    }
    return id;
}

s32 group_next_create(void)
{
    Enemy *enemy;
    s32 id;

    if (group_table == 0)
        return 0;
    id = 0;
    while (group_table->entries[group_index].type) {
        if (group_table->entries[group_index].group == group_number) {
            enemy = group_member_create(&group_table->entries[group_index], group_parent,
                    group_table->types[group_table->entries[group_index].type - 1]);
            enemy->target_rank = group_order;
            id = enemy->id;
            break;
        }
        group_index++;
    }
    return id;
}

#define ENEMY(type) enemy_create_id(position->x, position->y, position->z, 0, 0, 0, parent, type)
#define PERSON(type) civilian_create_id(position->x, position->y, position->z, 0, 0, 0, parent, type)
#define PROP(type) prop_create_id(position->x, position->y, position->z, 0, 0, 0, 0, type)

s32 placed_enemy_create(s32 kind, const Vec *position, const Angles *rotation, Vehicle *parent)
{
    s32 chance;
    s32 id = 0;

    switch (kind) {
    case PLACED_SOLDIER:
        id = ENEMY(ENEMY_SOLDIER);
        break;
    case PLACED_RIFLE_GUARD:
        id = ENEMY(ENEMY_RIFLE_GUARD);
        break;
    case PLACED_GUARD:
        id = ENEMY(ENEMY_GUARD);
        break;
    case PLACED_LAUNCHER_GUARD:
        if (parent)
            id = ENEMY(ENEMY_VEHICLE_LAUNCHER_GUARD);
        else
            id = ENEMY(ENEMY_LAUNCHER_GUARD);
        break;
    case PLACED_RUNAWAY:
        id = ENEMY(ENEMY_RUNAWAY);
        SEND(PROP(PROP_CASE), MESSAGE_SET_PARENT) = id;
        break;
    case PLACED_JET_PACK:
        id = ENEMY(ENEMY_JET_PACK);
        break;
    case PLACED_STRONG_JET_PACK:
        id = ENEMY(ENEMY_STRONG_JET_PACK);
        break;
    case PLACED_BIG_JET_PACK:
        id = ENEMY(ENEMY_BIG_JET_PACK);
        break;
    case PLACED_LANDED_JET_PACK:
        id = ENEMY(ENEMY_LANDED_JET_PACK);
        break;
    case PLACED_STRONG_JET_PACK_2:
        id = ENEMY(ENEMY_STRONG_JET_PACK);
        break;
    case PLACED_BIG_JET_PACK_2:
        id = ENEMY(ENEMY_BIG_JET_PACK);
        break;
    case PLACED_BIKE:
        id = ENEMY(ENEMY_BIKE_RIDER);
        if (players[0].max_chain + players[1].max_chain > 24)
            SEND(PROP(PROP_FAST_BIKE), MESSAGE_SET_PARENT) = id;
        else
            SEND(PROP(PROP_BIKE), MESSAGE_SET_PARENT) = id;
        break;
    case PLACED_BIG_BIKE:
        id = ENEMY(ENEMY_BIG_BIKE_RIDER);
        SEND(enemy_create_id(position->x, position->y, position->z, 0, 0, 0, 0,
                ENEMY_BIG_BIKE_GUNNER), MESSAGE_SET_PARENT) = id;
        SEND(PROP(PROP_BIG_BIKE), MESSAGE_SET_PARENT) = id;
        break;
    case PLACED_FOOT_JETS:
        id = ENEMY(ENEMY_FOOT_JETS);
        break;
    case PLACED_STRONG_FOOT_JETS:
        id = ENEMY(ENEMY_STRONG_FOOT_JETS);
        break;
    case PLACED_LEAPER:
        if (stage_number == STAGE_LAS_VEGAS)
            id = ENEMY(ENEMY_LEAPER);
        else
            id = ENEMY(ENEMY_LEAPER_2);
        break;
    case PLACED_RUSH_JET_PACK:
        id = ENEMY(ENEMY_RUSH_JET_PACK);
        break;
    case PLACED_WATER_BIKE:
        id = ENEMY(ENEMY_WATER_BIKE_RIDER);
        SEND(PROP(PROP_WATER_BIKE), MESSAGE_SET_PARENT) = id;
        break;
    case PLACED_DIVER:
        id = ENEMY(ENEMY_DIVER);
        break;
    case PLACED_FLOATING_DIVER:
        id = ENEMY(ENEMY_FLOATING_DIVER);
        break;
    case PLACED_SOLDIER_ON_SCREEN:
        id = ENEMY(ENEMY_SOLDIER);
        SEND(id, MESSAGE_PUSH_MODE) = AI_MODE_GUARD_ON_SCREEN;
        break;
    case PLACED_STANDING_SOLDIER:
        id = ENEMY(ENEMY_SOLDIER);
        SEND(id, MESSAGE_PUSH_MODE) = AI_MODE_STAND;
        break;
    case PLACED_BROKEN_SOLDIER:
        id = ENEMY(ENEMY_BROKEN_SOLDIER);
        break;
    case PLACED_TANK:
        vegas_create_tank(position->x);
        break;
    case PLACED_TURRET:
        id = ENEMY(ENEMY_TURRET_GUNNER);
        SEND(PROP(PROP_LAUNCHER), MESSAGE_SET_PARENT) = id;
        break;
    case PLACED_HOVERCRAFT_LEADER:
        id = ENEMY(ENEMY_HOVERCRAFT_LEADER);
        break;
    case PLACED_HOVERCRAFT_LEADER_2:
        id = ENEMY(ENEMY_HOVERCRAFT_LEADER);
        break;
    case PLACED_PERSON:
    case PLACED_PERSON_2:
    case PLACED_PERSON_3:
        chance = random_range(0, 100);
        if (chance < 20)
            id = PERSON(PERSON_1);
        else if (chance < 40)
            id = PERSON(PERSON_2);
        else if (chance < 60)
            id = PERSON(PERSON_3);
        else if (chance < 80)
            id = PERSON(PERSON_4);
        else
            id = PERSON(PERSON_5);
        break;
    case PLACED_PERSON_6:
        id = PERSON(PERSON_6);
        break;
    case PLACED_MARKED_FLYER:
        id = PERSON(PERSON_MARKED_FLYER);
        break;
    case PLACED_TARGET_FLYER:
        id = PERSON(PERSON_TARGET_FLYER);
        break;
    case PLACED_TARGET_FLYER_2:
        id = PERSON(PERSON_TARGET_FLYER_2);
        break;
    }
    return id;
}

void placed_enemy_create_free(s32 kind, const Vec *position, const Angles *rotation)
{
    placed_enemy_create(kind, position, rotation, 0);
}

s32 guard_create_id(Vehicle *parent, const Vec *position)
{
    Enemy *enemy;

    enemy = enemy_create(position->x, position->y, position->z, 0, 0, 0, parent, ENEMY_GUARD);
    if (enemy)
        return enemy->id;
    return 0;
}
