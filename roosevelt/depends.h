#ifndef ROOSEVELT_DEPENDS_H
#define ROOSEVELT_DEPENDS_H


#include "oplist.h"

typedef struct rv_dep_edge rv_dep_edge_t;
typedef struct rv_dep_node rv_dep_node_t;
typedef struct rv_dep_graph rv_dep_graph_t;

struct rv_dep_edge {
    char           *target;
    rv_dep_edge_t  *next;
};

struct rv_dep_node {

    char           *name;
    rv_u32          mtime32;
    rv_u32          size32;
    rv_u8           exists;
    rv_u8           visit_state; /* 0 = unvisited, 1 = visiting, 2 = done */
    rv_dep_edge_t  *deps;
    rv_dep_node_t  *next;
};

struct rv_dep_graph {
    rv_dep_node_t  *head;
    rv_u32          node_count;
};

rv_dep_graph_t *rv_dep_new(/* void */);
void            rv_dep_free(/* rv_dep_graph_t *g */);
rv_dep_node_t  *rv_dep_find(/* rv_dep_graph_t *g, const char *name */);
rv_dep_node_t  *rv_dep_ensure(/* rv_dep_graph_t *g, const char *name */);
int             rv_dep_add_edge(/* rv_dep_graph_t *g, const char *target, const char *prereq */);
int             rv_dep_refresh_stat(/* rv_dep_node_t *n */);
int             rv_dep_needs_rebuild(/* rv_dep_graph_t *g, const char *target */);
int             rv_dep_resolve_order(/* rv_dep_graph_t *g, const char *root, char ***out_list, rv_u32 *out_count */);
int rv_dep_write_d_file(/* rv_dep_graph_t *g, const char *target, const char *d_path */);

#endif /* ROOSEVELT_DEPENDS_H */
