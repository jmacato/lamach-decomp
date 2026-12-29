#include "translate.h"
#include "vehicle.h"
#include "heap.h"

/* Kinds of a place. */
enum { PLACE_BREAK = 4, PLACE_EXPLODE = 11 };

Vehicle **breakable_list_create(const ObjectPlace *places, Vehicle *parent, const ShapeMap *map,
    const MeshFace *faces, s32 *count)
{
    Vehicle **list;
    Vehicle *vehicle;
    const ObjectPlace *place;
    s32 i, number;

    number = 0;
    for (place = places; place->kind; place++)
        number++;
    *count = number;
    list = heap_alloc(number * sizeof(Vehicle *));
    for (i = 0; i < number; i++) {
        place = &places[i];
        switch (places[i].kind) {
        case PLACE_BREAK:
            vehicle = vehicle_create(VEHICLE_BREAKABLE, place->position.x, place->position.y,
                place->position.z, place->rotation.x, place->rotation.y, place->rotation.z);
            vehicle->map = place->map;
            vehicle->mesh = place->mesh;
            vehicle->parent = (Actor *)parent;
            breakable_init(vehicle, place->shape, place->polygons, place->model_radius, place->size,
                BREAKABLE_BREAK, map, faces);
            list[i] = vehicle;
            break;
        case PLACE_EXPLODE:
            vehicle = vehicle_create(VEHICLE_EXPLOSIVE, place->position.x, place->position.y,
                place->position.z, place->rotation.x, place->rotation.y, place->rotation.z);
            vehicle->map = place->map;
            vehicle->mesh = place->mesh;
            vehicle->parent = (Actor *)parent;
            breakable_init(vehicle, place->shape, place->polygons, place->model_radius, place->size,
                BREAKABLE_EXPLODE, map, faces);
            list[i] = vehicle;
            break;
        default:
            list[i] = 0;
            break;
        }
    }
    return list;
}
