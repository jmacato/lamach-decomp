#ifndef MESSAGE_H
#define MESSAGE_H

#include "types.h"
#include "actor.h"

/* What a message asks of the actor that gets it. */
enum {
    MESSAGE_DELETE = 1,
    MESSAGE_HIDE,
    MESSAGE_SHOW,
    MESSAGE_SET_PARENT,
    MESSAGE_PLAY_MOTION = 17,
    MESSAGE_SET_GOAL = 19,
    MESSAGE_PUSH_MODE,
    MESSAGE_POP_MODE,
    MESSAGE_SET_POSITION,
    MESSAGE_SET_VELOCITY,
    MESSAGE_PUT_BODY,
    MESSAGE_FOLLOW,
    MESSAGE_SPARE = 32,
    MESSAGE_SET_AIM_ORDER,
    MESSAGE_MOVE_HOME,
    MESSAGE_SET_HOME,
    MESSAGE_KILL,
    MESSAGE_CALM_DOWN,
    MESSAGE_DROP_PARENT
};

/* With this bit in its id, a message is for all actors that have this parent. */
#define MESSAGE_FOR_CHILDREN 0x8000

typedef union {
    s32 value;
    Vec vec;
} Argument;

typedef struct Command {
    u16 id;
    u16 code;
    struct Command *next;
    Argument arg;
} Command;

/* Puts a message in the queue. size is the number of bytes in its argument. */
extern Argument *message_send(s32 id, s32 code, s32 size);

/* Find the first message for an actor, and the next one. */
extern Command *message_find(s32 id, s32 parent);
extern Command *message_find_next(void);

extern void message_init(void);
extern void message_clear(void);
extern s32 actor_new_id(void);
extern Actor *actor_find(s32 id);
#endif
