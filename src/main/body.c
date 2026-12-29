#include "translate.h"
#include "enemy.h"
#include "game.h"
#include "mesh.h"
#include "ground.h"
#include "vector.h"

#define JOINT(part) body_joints[enemy_kinds[(part)->owner->type].body][(part)->type]

#define ADD(v, a, b, c) \
    v.x += a; \
    v.y += b; \
    v.z += c

#define SCALE(v, a, b, c) \
    v.x *= a; \
    v.y *= b; \
    v.z *= c

#define COPY_VEC(to, from) \
    do { \
        *(to) = from; \
    } while (0)

#define PUSH_INTO_RANGE(axis, i) \
    if (angle.axis < joint->range[i][0]) { \
        limit.axis = (angle.axis - joint->range[i][0]) * part->inertia.axis * joint->stiffness; \
        part->twist.axis *= 0.7; \
    } \
    if (angle.axis > joint->range[i][1]) { \
        limit.axis = (angle.axis - joint->range[i][1]) * part->inertia.axis * joint->stiffness; \
        part->twist.axis *= 0.7; \
    }

static __inline__ void push_off_ground(Part *part)
{
    Vec slide;
    Vec position;
    Vec normal;
    Vec unused1;
    Vec unused2;
    Vec ground_velocity;
    Vec *start;
    f32 stiffness;
    f32 weight;
    f32 height;
    f32 depth;
    f32 lift;
    f32 damping;

    stiffness = part->mass * 1.2 / 16.0;
    weight = body_gravity;
    switch (part->type) {
    case PART_WAIST:
        stiffness *= 1.2;
        height = -5.0f;
        weight += weight;
        break;
    case PART_CHEST:
        height = -4.8f;
        break;
    case PART_HEAD:
        stiffness *= 1.2;
        height = -5.0f;
        break;
    case PART_RIGHT_THIGH:
    case PART_LEFT_THIGH:
        height = -4.6f;
        break;
    default:
        height = -4.5f;
        break;
    case PART_NECK:
    case PART_RIGHT_HAND:
    case PART_LEFT_HAND:
        return;
    }

    if (ground_hit_sphere(&part->pos, &part->speed, 3.0f, FACES_FOR_ENEMIES,
                          &position, &normal, &ground_velocity)) {
        VEC_SUB(slide, part->speed, ground_velocity);
        if (normal.y < 0.0f)
            normal.y *= 0.1;
        depth = vec_dot(&normal, &slide);

        if (normal.y < 0.4) {
            SCALE(part->twist, 0.87, 0.94, 0.87);
            if (part->type == PART_CHEST) {
                SCALE(part->owner->parts[PART_WAIST].twist, 0.92, 0.96, 0.92);
            } else {
                SCALE(part->owner->parts[PART_WAIST].twist, 0.97, 0.99, 0.97);
            }
        } else {
            SCALE(part->twist, 0.96, 0.93, 0.96);
            switch (part->type) {
            case PART_WAIST:
                part->force.y += weight * part->mass * 0.2;
                break;
            case PART_CHEST:
                SCALE(part->owner->parts[PART_WAIST].twist, 0.96, 0.98, 0.96);
                part->force.y += weight * part->mass * 0.2;
                break;
            }
        }

        switch (part->type) {
        case PART_WAIST:
            part->force.y += weight * part->mass * 1.15;
            if (part->owner->dead_time < 30)
                part->owner->dead_time += 6;
            if (part->owner->dead_time < 40)
                part->owner->dead_time += 2;
            part->owner->parts[PART_RIGHT_THIGH].twist.x -=
                part->owner->parts[PART_RIGHT_THIGH].angle.x / 64.0f;
            part->owner->parts[PART_LEFT_THIGH].twist.x -=
                part->owner->parts[PART_LEFT_THIGH].angle.x / 64.0f;
            break;
        case PART_CHEST:
            part->force.y += part->mass * 0.4;
            break;
        case PART_RIGHT_THIGH:
        case PART_LEFT_THIGH:
            part->force.y += part->mass * 0.2;
            break;
        default:
            part->force.y += part->mass * body_lift;
            break;
        }
        if (part->type != PART_WAIST)
            part->twist.x -= part->angle.x / 512.0f;

        part->force.x -= (depth * normal.x * 15.0f + slide.x) * stiffness;
        part->force.y -= (depth * normal.y * 15.0f + slide.y) * stiffness;
        part->force.z -= (depth * normal.z * 15.0f + slide.z) * stiffness;
    } else {
        VEC_ADD(position, part->pos, part->speed);
    }
    part->force.y -= weight * part->mass;

    start = &position;
    COPY_VEC(start, part->pos);
    position.y += 3.0;
    depth = -ground_below(start, height, FACES_FOR_ENEMIES, &normal, &ground_velocity);
    if (depth > float_zero) {
        if (depth > 0.5)
            depth = 0.5f;
        depth += 1.0;
        lift = gravity_double * (part->mass + 5.0f) * depth;
        damping = (part->mass + 5.0f) / 32.0f * depth;
        part->force.x += lift * normal.x - (part->speed.x - ground_velocity.x) * damping;
        part->force.y += lift;
        part->force.z += lift * normal.z - (part->speed.z - ground_velocity.z) * damping;
    }
}

void body_part_collide(Part *part)
{
    Part *child;

    push_off_ground(part);
    for (child = part->child; child; child = child->next)
        body_part_collide(child);
}

void body_collide(Enemy *enemy)
{
    body_part_collide(&enemy->parts[PART_WAIST]);
}

void body_part_sum_forces(Part *part, Matrix matrix)
{
    Vec unused1;
    Vec limit;
    Vec unused2;
    Vec force;
    Vec torque;
    Vec unused3;
    Vec angle;
    Vec unused4;
    const Joint *joint;
    const Vec *offset;
    Part *child;

    joint = &JOINT(part);
    offset = &joint->offset;
    mat_push_unit();
    mat_rotate_zyx_radians_back(&part->angle);
    mat_multiply(&matrix);
    mat_apply(part->force, &force);
    mat_apply(part->torque, &torque);
    torque.x += force.z * offset->y - force.y * offset->z;
    torque.y += force.x * offset->z - force.z * joint->offset.x;
    torque.z += force.y * joint->offset.x - force.x * offset->y;
    part->force = vec_zero;
    part->torque = part->force;
    mat_store(&matrix);
    mat_pop();

    for (child = part->child; child; child = child->next)
        body_part_sum_forces(child, matrix);
    for (child = part->child; child; child = child->next) {
        const Vec *place;
        f32 x;
        f32 y;
        f32 z;

        ADD(torque, child->joint_torque.x, child->joint_torque.y, child->joint_torque.z);
        place = &JOINT(child).place;
        x = place->x - offset->x;
        y = place->y - offset->y;
        z = place->z - offset->z;
        torque.x += -child->joint_force.z * 0.8 * y + z * child->joint_force.y;
        torque.y += -child->joint_force.x * z + x * child->joint_force.z;
        torque.z += -child->joint_force.y * x + child->joint_force.x * 0.8 * y;
        force.x += child->joint_force.x * 0.2f;
        force.y += child->joint_force.y * 0.7f;
        force.z += child->joint_force.z * 0.2f;
    }

    limit = vec_zero;
    VEC_ADD(angle, part->angle, part->twist);
    PUSH_INTO_RANGE(x, 0)
    PUSH_INTO_RANGE(y, 1)
    PUSH_INTO_RANGE(z, 2)
    torque.x -= limit.x * joint->factor;
    torque.y -= limit.y * joint->factor;
    torque.z -= limit.z * joint->factor;

    switch (part->type) {
    case PART_WAIST:
        if (part->owner->stiff_time) {
            SCALE(part->twist, 0.92f, 0.95f, 0.92f);
        } else {
            part->twist.x *= 0.98f;
            part->twist.z *= 0.98f;
        }
        break;
    case PART_CHEST:
        SCALE(part->twist, 0.83, 0.83, 0.83);
        break;
    default:
        if (part->owner->stiff_time > 0) {
            SCALE(part->twist, 0.99, 0.99, 0.99);
        }
        break;
    }

    part->total_force = force;
    part->total_torque = torque;
    mat_push_unit();
    mat_rotate_zyx_radians(&part->angle);
    mat_apply(force, &part->joint_force);
    mat_apply(limit, &part->joint_torque);
    mat_pop();
}

void body_part_move(Part *part)
{
    Vec turn;
    Vec unused1;
    Vec unused2;
    Vec force;
    Vec unused3;
    Vec move;
    const Joint *joint;
    const Vec *offset;
    Part *child;
    f32 total;
    f32 rate;

    joint = &JOINT(part);
    offset = &joint->offset;
    mat_push_unit();
    mat_rotate_zyx_radians_back(&part->angle);
    mat_apply(part->joint_force, &force);
    mat_pop();
    move.x = force.x / part->mass;
    move.y = force.y / part->mass;
    move.z = force.z / part->mass;
    if (part->parent) {
        part->total_torque.x -= force.z * offset->y - force.y * offset->z;
        part->total_torque.y -= force.x * offset->z - force.z * joint->offset.x;
        part->total_torque.z -= force.y * joint->offset.x - force.x * offset->y;
    }

    total = part->mass * 3.0f;
    turn.x = part->total_torque.x * part->inverse.x;
    turn.y = part->total_torque.y * part->inverse.y;
    turn.z = part->total_torque.z * part->inverse.z;
    for (child = part->child; child; child = child->next) {
        const Vec *place;
        f32 mass;

        place = &JOINT(child).place;
        mass = JOINT(child).mass;
        child->joint_force.x = (place->y * turn.z - place->z * turn.y + move.x) * mass;
        child->joint_force.y = (place->z * turn.x - place->x * turn.z + move.y) * mass;
        child->joint_force.z = (place->x * turn.y - place->y * turn.x + move.z) * mass;
        total += mass;
        body_part_move(child);
    }

    rate = part->mass * 3.0f / total;
    switch (part->type) {
    case PART_WAIST:
        SCALE(part->joint_force, rate, rate, rate);
        rate *= 0.5;
        ADD(part->twist, rate * turn.x, rate * turn.y, rate * turn.z);
        break;
    case PART_CHEST:
        SCALE(part->joint_force, rate, rate, rate);
        rate *= 0.85;
        ADD(part->twist, rate * turn.x, rate * turn.y, rate * turn.z);
        break;
    case PART_RIGHT_THIGH:
    case PART_LEFT_THIGH:
        SCALE(part->joint_force, rate, rate, rate);
        rate *= 0.3;
        ADD(part->twist, rate * turn.x, rate * turn.y / 2.0f, rate * turn.z / 2.0f);
        break;
    case PART_RIGHT_SHIN:
    case PART_LEFT_SHIN:
        SCALE(part->joint_force, rate, rate, rate);
        rate *= 0.1;
        ADD(part->twist, rate * turn.x, rate * turn.y / 4.0f, rate * turn.z / 4.0f);
        break;
    case PART_RIGHT_FOOT:
    case PART_LEFT_FOOT:
        SCALE(part->joint_force, rate, rate, rate);
        rate *= 0.03;
        ADD(part->twist, rate * turn.x, rate * turn.y, rate * turn.z);
        break;
    default:
        SCALE(part->joint_force, rate, rate, rate);
        ADD(part->twist, rate * turn.x, rate * turn.y, rate * turn.z);
        break;
    }
    ADD(part->angle, part->twist.x, part->twist.y, part->twist.z);
}

void body_physics_run(Enemy *enemy)
{
    Vec unused1;
    Vec force;
    Vec unused2;
    Vec ground_velocity;
    Vec normal;
    Matrix matrix;
    Matrix unused3;
    Matrix world;
    Part *root;
    f32 mass;
    f32 depth;
    s32 turn;

    if (stage_number == STAGE_VALLEY_OF_FIRE) {
        enemy->parts[PART_WAIST].force.z += 0.3;
        enemy->parts[PART_WAIST].force.z += (3.508771929824561 - enemy->velocity.z)
                                           * enemy->parts[PART_WAIST].mass / 32.0;
    }

    root = &enemy->parts[PART_WAIST];
    mat_push_unit();
    mat_rotate_zyx_radians_back(&enemy->parts[PART_WAIST].angle);
    mat_rotate_yxz_back(&enemy->rotation);
    mat_store(&matrix);
    mat_pop();
    mat_push_unit();
    mat_rotate_yxz(&enemy->rotation);
    mat_rotate_zyx_radians(&enemy->parts[PART_WAIST].angle);
    mat_store(&world);
    enemy->parts[PART_WAIST].angle = vec_zero;
    ADD(root->twist, enemy->spin.x, enemy->spin.y, enemy->spin.z);
    enemy->spin = vec_zero;
    mat_pop();

    body_collide(enemy);
    body_part_sum_forces(root, matrix);
    body_part_move(root);

    mat_push_empty();
    mat_load(&world);
    mat_apply(enemy->parts[PART_WAIST].joint_force, &force);
    mat_rotate_zyx_radians(enemy->parts[PART_WAIST].twist);
    mat_to_yzx_radians(0, &enemy->parts[PART_WAIST].angle);
    enemy->rotation.z = 0;
    enemy->rotation.x = 0;
    enemy->rotation.y = TO_ANGLE(root->angle.y);
    root->angle.y = 0.0f;
    mat_pop();
    if (enemy->stiff_time > 3) {
        mat_push_unit();
        turn = TO_ANGLE(root->twist.y);
        if (turn)
            mat_rotate_y(turn);
        mat_apply(force, &force);
        mat_pop();
    }

    mass = JOINT(root).mass;
    ADD(enemy->velocity, force.x / mass, force.y / mass, force.z / mass);
    enemy->ai_vector = vec_zero;
    ADD(enemy->center, enemy->velocity.x, enemy->velocity.y, enemy->velocity.z);
    depth = ground_below(&enemy->center, -28.0f, FACES_FOR_ENEMIES, &normal, &ground_velocity);
    if (depth < 0.0f) {
        Vec slide;

        enemy->grounded = 1;
        enemy->body_offset.y = depth + 28.0f;
        VEC_SUB(slide, enemy->velocity, ground_velocity);
        SCALE(slide, 0.98, 0.98, 0.98);
        ADD(slide, ground_velocity.x, ground_velocity.y, ground_velocity.z);
        enemy->velocity.x = slide.x;
        enemy->velocity.z = slide.z;
    } else {
        enemy->ground = GROUND_NONE;
        enemy->grounded = 0;
        enemy->body_offset.y = 12.0f;
        enemy->velocity.x *= 0.985;
        enemy->velocity.z *= 0.985;
    }

    enemy->body_offset.z = 0.0f;
    enemy->body_offset.x = 0.0f;
    enemy->position.x = enemy->center.x;
    enemy->position.y = enemy->center.y - enemy->body_offset.y;
    enemy->position.z = enemy->center.z;
    if (enemy->stiff_time > 0)
        enemy->stiff_time--;
}
