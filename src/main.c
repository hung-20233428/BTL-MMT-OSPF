#include "ospf.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void print_local_view(const Lsdb *database, int origin, int router_count)
{
    const Lsa *own = &database->by_origin[origin];
    printf("R%d | seq=%" PRIu32 " | links:", origin, own->sequence);
    int local_links = 0;
    for (int peer = 1; peer <= router_count; ++peer) {
        if (own->cost_to[peer] != 0) {
            printf(" R%d(%" PRIu32 ")", peer, own->cost_to[peer]);
            ++local_links;
        }
    }
    if (local_links == 0) {
        printf(" none");
    }
    int known = 0;
    for (int id = 1; id <= router_count; ++id) {
        if (database->by_origin[id].sequence != 0) {
            ++known;
        }
    }
    printf(" | LSDB=%d/%d\n", known, router_count);
}

int main(int argc, char *argv[])
{
    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        puts("Usage: ./ospf_sim TOPOLOGY.txt\nShow the local LSA of each router at round 0.");
        return EXIT_SUCCESS;
    }
    if (argc != 2) {
        fputs("Usage: ./ospf_sim TOPOLOGY.txt\n", stderr);
        return EXIT_FAILURE;
    }
    Topology topology;
    if (!topology_load(argv[1], &topology)) {
        return EXIT_FAILURE;
    }
    static Lsdb databases[ROUTER_SLOTS];
    printf("Round 0 | routers=%d | links=%d\n", topology.router_count, topology.link_count);
    for (int id = 1; id <= topology.router_count; ++id) {
        Lsa own = lsa_originate(&topology, id, 1);
        lsdb_install(&databases[id], &own);
        print_local_view(&databases[id], id, topology.router_count);
    }
    return EXIT_SUCCESS;
}
