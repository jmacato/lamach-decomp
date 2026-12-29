#include "translate.h"
#include "enemy.h"
#include "vehicle.h"
#include "prop.h"
#include "heap.h"
#include "message.h"
#include "civilian.h"
#include "game.h"

#define MESSAGE_HEADER_SIZE 8

extern Command *message_first;
extern Command *message_last;
extern Command *message_found;
extern u16 message_search_id;
extern u16 message_search_parent;

void message_init(void)
{
    message_first = 0;
    message_last = 0;
}

Argument *message_send(s32 id, s32 code, s32 size)
{
    Command *message = heap_alloc(size + MESSAGE_HEADER_SIZE);

    message->id = id;
    message->code = code;
    message->next = 0;
    if (message_last == 0) {
        message_first = message;
        message_last = message;
    } else {
        message_last->next = message;
        message_last = message;
    }
    return &message->arg;
}

Command *message_find(s32 id, s32 parent)
{
    message_search_id = id;
    message_search_parent = parent | MESSAGE_FOR_CHILDREN;
    for (message_found = message_first; message_found; message_found = message_found->next) {
        if (message_found->id == message_search_id)
            return message_found;
        if (message_found->id == message_search_parent)
            return message_found;
    }
    message_found = 0;
    return 0;
}

Command *message_find_next(void)
{
    if (message_found) {
        for (message_found = message_found->next; message_found; message_found = message_found->next) {
            if (message_found->id == message_search_id)
                return message_found;
            if (message_found->id == message_search_parent)
                return message_found;
        }
    }
    message_found = 0;
    return 0;
}

void message_clear(void)
{
    Command *message;
    Command *next;

    for (message = message_first; message; message = next) {
        next = message->next;
        heap_free(message);
    }
    message_first = 0;
    message_last = 0;
}

s32 actor_new_id(void)
{
    return ++actor_last_id;
}

Actor *actor_find(s32 id)
{
    Vehicle *vehicle;
    Prop *prop;
    Enemy *enemy;

    for (vehicle = vehicle_list; vehicle; vehicle = vehicle->older) {
        if (vehicle->id == id)
            return (Actor *)vehicle;
    }
    for (prop = prop_list; prop; prop = prop->older) {
        if (prop->id == id)
            return (Actor *)prop;
    }
    for (enemy = enemy_list; enemy; enemy = enemy->older) {
        if (enemy->id == id)
            return (Actor *)enemy;
    }
    for (enemy = civilian_list; enemy; enemy = enemy->older) {
        if (enemy->id == id)
            return (Actor *)enemy;
    }
    return 0;
}
