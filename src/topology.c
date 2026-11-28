#include "ospf.h"

#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *skip_space(const char *text)
{
    while (isspace((unsigned char)*text)) {
        ++text;
    }
    return text;
}

/* A complete row of exactly count unsigned decimal integers. */
static bool parse_row(const char *text, int count, uint32_t values[])
{
    for (int i = 0; i < count; ++i) {
        text = skip_space(text);
        if (!isdigit((unsigned char)*text)) {
            return false;
        }
        char *end;
        errno = 0;
        uintmax_t value = strtoumax(text, &end, 10);
        if (errno == ERANGE || value > UINT32_MAX ||
            (*end != '\0' && !isspace((unsigned char)*end))) {
            return false;
        }
        values[i] = (uint32_t)value;
        text = end;
    }
    return *skip_space(text) == '\0';
}

static bool read_topology(FILE *input, const char *path, Topology *topology)
{
    char line[256];
    unsigned line_number = 0;
    int links_read = 0;
    while (fgets(line, sizeof line, input)) {
        ++line_number;
        if (!strchr(line, '\n') && !feof(input)) {
            fprintf(stderr, "%s:%u: line too long\n", path, line_number);
            return false;
        }
        if (*skip_space(line) == '\0') {
            continue;
        }
        uint32_t row[3];
        if (topology->router_count == 0) {
            if (!parse_row(line, 2, row) || row[0] == 0 || row[0] > MAX_ROUTERS ||
                row[1] > row[0] * (row[0] - 1) / 2) {
                fprintf(stderr, "%s:%u: invalid header; expected N M (1 <= N <= %d)\n",
                        path, line_number, MAX_ROUTERS);
                return false;
            }
            topology->router_count = (int)row[0];
            topology->link_count = (int)row[1];
            continue;
        }
        if (links_read == topology->link_count || !parse_row(line, 3, row)) {
            fprintf(stderr, "%s:%u: unexpected row or invalid u v cost\n", path, line_number);
            return false;
        }
        uint32_t u = row[0], v = row[1], cost = row[2];
        uint32_t n = (uint32_t)topology->router_count;
        if (u == 0 || v == 0 || u > n || v > n || u == v || cost == 0) {
            fprintf(stderr, "%s:%u: invalid router IDs, self-link or zero cost\n", path, line_number);
            return false;
        }
        if (topology->link[u][v].cost != 0) {
            fprintf(stderr, "%s:%u: duplicate link\n", path, line_number);
            return false;
        }
        Link link = { .cost = cost, .up = true };
        topology->link[u][v] = link;
        topology->link[v][u] = link;
        ++links_read;
    }
    if (ferror(input) || topology->router_count == 0 || links_read != topology->link_count) {
        fprintf(stderr, "%s: incomplete topology or input error\n", path);
        return false;
    }
    return true;
}

bool topology_load(const char *path, Topology *out)
{
    FILE *input = fopen(path, "r");
    if (!input) {
        perror(path);
        return false;
    }
    Topology loaded = {0};
    bool ok = read_topology(input, path, &loaded);
    if (fclose(input) != 0) {
        perror(path);
        return false;
    }
    if (ok) {
        *out = loaded;
    }
    return ok;
}
