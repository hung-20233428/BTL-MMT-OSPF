#ifndef OSPF_H
#define OSPF_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* Router IDs are 1..router_count. Index 0 is reserved for "no next hop". */
#define MAX_ROUTERS 32
#define ROUTER_SLOTS (MAX_ROUTERS + 1)

typedef struct {
    uint32_t cost;             /* Positive on a configured link, even when down. */
    bool up;
} Link;

typedef struct {
    int router_count;
    int link_count;            /* Each undirected link counts once. */
    Link link[ROUTER_SLOTS][ROUTER_SLOTS];
} Topology;

/* Local link information of one origin, copied at origination time. */
typedef struct {
    int origin;
    uint32_t sequence;         /* Starts at 1. Zero means no LSA in an LSDB slot. */
    uint32_t cost_to[ROUTER_SLOTS];   /* Zero means no active link to that ID. */
} Lsa;

typedef struct {
    Lsa by_origin[ROUTER_SLOTS];
} Lsdb;

/* Types for the next integration milestone. */
typedef struct {
    bool reachable;
    int next_hop;
    uint64_t total_cost;
} Route;

typedef enum { LINK_DOWN, LINK_COST_CHANGE } EventKind;
typedef struct {
    EventKind kind;
    int from;
    int to;
    uint32_t new_cost;         /* Used only for LINK_COST_CHANGE. */
} Event;

typedef struct {
    uint64_t lsa_transmissions;
    unsigned convergence_round;
    bool converged;            /* Distinguishes round 0 from "not measured yet". */
} Metrics;

/* Loads and validates a complete text file. Writes out only on success.
   On failure prints the filename and reason to stderr. */
bool topology_load(const char *path, Topology *out);

/* Build the origin's LSA from its active local links. Requires a valid
   topology, an origin in 1..router_count and a nonzero sequence. */
Lsa lsa_originate(const Topology *topology, int origin, uint32_t sequence);
/* Copy a newer LSA into this router's own LSDB. True means content changed. */
bool lsdb_install(Lsdb *database, const Lsa *incoming);

bool topology_update_link(Topology *net, const Event *ev);

bool event_apply(Topology *net, const Event *ev,
                 bool origins[ROUTER_SLOTS]);
void spf_compute(const Lsdb *local, int source, int n,
                 Route out[ROUTER_SLOTS]);
typedef void (*RoundEnd)(unsigned round, const Lsdb db[],
                         const bool changed[], void *ctx);

bool flood_phase(const Topology *net, Lsdb db[],
                 const bool origins[], RoundEnd on_round,
                 void *ctx, Metrics *m, FILE *trace);
void metrics_observe(Metrics *m, unsigned round,
                     bool lsdb_ready, unsigned correct,
                     unsigned checked);

bool metrics_write(FILE *out, const char *scenario,
                   const char *phase, const Metrics *m,
                   unsigned correct, unsigned checked);
#endif
