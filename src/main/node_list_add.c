#include "render.h"
#include "special.h"

void node_list_add(u32 item)
{
    store_le(item, &node_list_memory[layer_current->list_used++]);
}
