#include "ospf.h"

Lsa lsa_originate(const Topology *topology, int origin, uint32_t sequence)
{
    Lsa advertisement = { .origin = origin, .sequence = sequence };
    for (int peer = 1; peer <= topology->router_count; ++peer) {
        Link local = topology->link[origin][peer];
        if (local.up) {
            advertisement.cost_to[peer] = local.cost;
        }
    }
    return advertisement;
}

bool lsdb_install(Lsdb *database, const Lsa *incoming)
{
    if (incoming->origin < 1 || incoming->origin > MAX_ROUTERS) {
        return false;
    }
    Lsa *current = &database->by_origin[incoming->origin];
    if (incoming->sequence <= current->sequence) {
        return false;
    }
    *current = *incoming;
    return true;
}
