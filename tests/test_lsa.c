#include "ospf.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    Topology topology = { .router_count = 3, .link_count = 2 };
    topology.link[1][2] = (Link){ .cost = 2, .up = true };
    topology.link[1][3] = (Link){ .cost = 3, .up = false };
    Lsdb first = {0};
    Lsdb second = {0};
    Lsa original = lsa_originate(&topology, 1, 1);
    assert(original.cost_to[2] == 2 && original.cost_to[3] == 0);
    assert(lsdb_install(&first, &original));
    assert(second.by_origin[1].sequence == 0);
    assert(!lsdb_install(&first, &original));
    topology.link[1][2].cost = 9;
    Lsa update = lsa_originate(&topology, 1, 2);
    assert(lsdb_install(&first, &update));
    assert(!lsdb_install(&first, &original));
    assert(original.cost_to[2] == 2);
    assert(first.by_origin[1].cost_to[2] == 9);
    puts("PASS: independent databases, local links, snapshots and LSA versions");
    return 0;
}
