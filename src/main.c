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
static void print_usage(FILE *out)
{
    fputs("Usage: ./ospf_sim TOPOLOGY.txt\n"
          "Example: ./ospf_sim configs/chain3.txt\n", out);
}
static bool parse_positive_number(const char *text, uint32_t *out)
{
    uint32_t value = 0;

    for (const char *p = text; *p != '\0'; ++p) {
        if (*p < '0' || *p > '9') {
            return false;
        }

        uint32_t digit = (uint32_t)(*p - '0');
        if (value > (UINT32_MAX - digit) / 10) {
            return false;
        }
        value = value * 10 + digit;
    }

    if (value == 0) {
        return false;
    }

    *out = value;
    return true;
}
static bool parse_event_args(int argc, char *argv[], int router_count,
                             Event *out)
{
    Event event = {0};
    uint32_t from, to;

    if (argc == 5 && strcmp(argv[2], "--down") == 0) {
        event.kind = LINK_DOWN;
    } else if (argc == 6 && strcmp(argv[2], "--cost") == 0) {
        event.kind = LINK_COST_CHANGE;
        if (!parse_positive_number(argv[5], &event.new_cost)) {
            return false;
        }
    } else {
        return false;
    }

    if (!parse_positive_number(argv[3], &from) ||
        !parse_positive_number(argv[4], &to)) {
        return false;
    }

    if (from > (uint32_t)router_count ||
        to > (uint32_t)router_count || from == to) {
        return false;
    }

    event.from = (int)from;
    event.to = (int)to;
    *out = event;
    return true;
}
int main(int argc, char *argv[])
{
    const char *event_help =
        "Event options: --down FROM TO | --cost FROM TO COST\n"
        "This build validates and previews the requested event.\n";

    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        print_usage(stdout);
        fputs(event_help, stdout);
        return EXIT_SUCCESS;
    }

    if (argc != 2 && argc != 5 && argc != 6) {
        print_usage(stderr);
        fputs(event_help, stderr);
        return EXIT_FAILURE;
    }

    Topology topology;
    if (!topology_load(argv[1], &topology)) {
        return EXIT_FAILURE;
    }

    /* Có tùy chọn --down hoặc --cost: đọc và kiểm tra sự kiện. */
    if (argc > 2) {
        Event event;
        if (!parse_event_args(argc, argv, topology.router_count, &event)) {
            fputs("Invalid event arguments.\n", stderr);
            fputs(event_help, stderr);
            return EXIT_FAILURE;
        }

        Link link = topology.link[event.from][event.to];
        if (!link.up) {
            fprintf(stderr, "No active link between R%d and R%d.\n",
                    event.from, event.to);
            return EXIT_FAILURE;
        }

        if (event.kind == LINK_DOWN) {
            printf("Event preview: LINK_DOWN R%d-R%d\n",
                   event.from, event.to);
        } else {
            if (event.new_cost == link.cost) {
                fputs("The requested cost is already in use.\n", stderr);
                return EXIT_FAILURE;
            }
            printf("Event preview: LINK_COST_CHANGE R%d-R%d cost=%" PRIu32 "\n",
                   event.from, event.to, event.new_cost);
        }

        puts("Input validated. No event applied in this build.");
        return EXIT_SUCCESS;
    }

    /* Chỉ có file topology: chạy vòng 0 như bản đã kiểm thử. */
    static Lsdb databases[ROUTER_SLOTS];
    printf("Round 0 | routers=%d | links=%d\n",
           topology.router_count, topology.link_count);

    for (int id = 1; id <= topology.router_count; ++id) {
        Lsa own = lsa_originate(&topology, id, 1);
        lsdb_install(&databases[id], &own);
        print_local_view(&databases[id], id, topology.router_count);
    }

    return EXIT_SUCCESS;
}