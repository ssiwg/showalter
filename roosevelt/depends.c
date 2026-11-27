#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "depends.h"


static char *rv_dup_str(s)
    const char *s;
{
    size_t len;
    char *p;

    if (!s) return (char *)0;
    len = strlen(s);
    p = (char *)malloc(len + 1);
    if (!p) return (char *)0;
    memcpy(p, s, len + 1);
    return p;
}

rv_dep_graph_t *rv_dep_new()
{

    rv_dep_graph_t *g;


    g = (rv_dep_graph_t *)malloc(sizeof(rv_dep_graph_t));
    if (!g) return (rv_dep_graph_t *)0;
    g->head = (rv_dep_node_t *)0;
    g->node_count = 0UL;
    return g;
}

static void rv_free_edges(e)
    rv_dep_edge_t *e;
{
    rv_dep_edge_t *nxt;


    while (e) {

        nxt = e->next;
        if (e->target) free(e->target);
        free(e);
        e = nxt;
    }
}


void rv_dep_free(g)
    rv_dep_graph_t *g;
{
    rv_dep_node_t *cur;
    rv_dep_node_t *nxt;

    if (!g) return;
    cur = g->head;
    while (cur) {
        nxt = cur->next;

        if (cur->name) free(cur->name);

        rv_free_edges(cur->deps);
        free(cur);

        cur = nxt;
    }
    free(g);
}

rv_dep_node_t *rv_dep_find(g, name)
    rv_dep_graph_t *g;
    const char *name;
{
    rv_dep_node_t *cur;

    if (!g || !name) return (rv_dep_node_t *)0;
    cur = g->head;
    while (cur) {
        if (strcmp(cur->name, name) == 0) return cur;
        cur = cur->next;
    }
    return (rv_dep_node_t *)0;
}

rv_dep_node_t *rv_dep_ensure(g, name)
    rv_dep_graph_t *g;
    const char *name;
{

    rv_dep_node_t *n;

    if (!g || !name) return (rv_dep_node_t *)0;
    n = rv_dep_find(g, name);
    if (n) return n;

    n = (rv_dep_node_t *)malloc(sizeof(rv_dep_node_t));
    if (!n) return (rv_dep_node_t *)0;
    memset(n, 0, sizeof(rv_dep_node_t));

    n->name = rv_dup_str(name);
    if (!n->name) {
        free(n);
        return (rv_dep_node_t *)0;
    }
    rv_dep_refresh_stat(n);
    n->next = g->head;
    g->head = n;
    if (g->node_count < 0xFFFFFFFFUL) g->node_count++;
    return n;
}

int rv_dep_refresh_stat(n)
    rv_dep_node_t *n;
{
    struct stat st;

    if (!n || !n->name) return -1;
    if (stat(n->name, &st) != 0) {
        n->exists = 0;

        n->mtime32 = 0UL;
        n->size32 = 0UL;
        return 0;
    }
    n->exists = 1;

    n->mtime32 = (rv_u32)((unsigned long)st.st_mtime & 0xFFFFFFFFUL);
    n->size32  = (rv_u32)((unsigned long)st.st_size  & 0xFFFFFFFFUL);
    return 0;
}

int rv_dep_add_edge(g, target, prereq)
    rv_dep_graph_t *g;
    const char *target;
    const char *prereq;
{
    rv_dep_node_t *tnode;
    rv_dep_edge_t *e;
    rv_dep_edge_t *cur;


    if (!g || !target || !prereq) return -1;
    tnode = rv_dep_ensure(g, target);
    if (!tnode) return -1;
    if (!rv_dep_ensure(g, prereq)) return -1;

    cur = tnode->deps;
    while (cur) {
        if (strcmp(cur->target, prereq) == 0) return 0;
        cur = cur->next;
    }

    e = (rv_dep_edge_t *)malloc(sizeof(rv_dep_edge_t));
    if (!e) return -1;
    e->target = rv_dup_str(prereq);
    if (!e->target) {
        free(e);
        return -1;
    }
    e->next = tnode->deps;
    tnode->deps = e;
    return 0;
}

int rv_dep_needs_rebuild(g, target)
    rv_dep_graph_t *g;
    const char *target;
{
    rv_dep_node_t *tnode;
    rv_dep_node_t *pnode;
    rv_dep_edge_t *e;

    if (!g || !target) return 0;
    tnode = rv_dep_find(g, target);

    if (!tnode) return 0;

    rv_dep_refresh_stat(tnode);
    if (!tnode->exists) return 1;

    e = tnode->deps;
    while (e) {
        if (rv_dep_needs_rebuild(g, e->target)) return 1;
        pnode = rv_dep_find(g, e->target);
        if (pnode) {
            rv_dep_refresh_stat(pnode);

            if (pnode->exists && pnode->mtime32 > tnode->mtime32) {
                return 1;
            }
        }
        e = e->next;
    }
    return 0;
}

static int rv_dfs_collect(g, name, list, count, cap)
    rv_dep_graph_t *g;
    const char *name;
    char ***list;
    rv_u32 *count;
    rv_u32 *cap;
{
    rv_dep_node_t *n;
    rv_dep_edge_t *e;
    char **nlist;
    rv_u32 ncap;
    char *copy;


    n = rv_dep_ensure(g, name);
    if (!n) return -1;
    if (n->visit_state == 2) return 0;
    if (n->visit_state == 1) {

        fprintf(stderr, "roosevelt: dependency cycle at %s\n", name);
        return -1;
    }

    n->visit_state = 1;
    e = n->deps;
    while (e) {
        if (rv_dfs_collect(g, e->target, list, count, cap) != 0) return -1;
        e = e->next;
    }
    n->visit_state = 2;

    if (*count >= *cap) {
        if (*cap > 0x3FFFFFFFUL) return -1;
        ncap = (*cap == 0UL) ? 16UL : (*cap * 2UL);
        nlist = (char **)realloc(*list, sizeof(char *) * (size_t)ncap);
        if (!nlist) return -1;
        *list = nlist;
        *cap = ncap;
    }

    copy = rv_dup_str(n->name);
    if (!copy) return -1;
    (*list)[(*count)++] = copy;
    return 0;
}

int rv_dep_resolve_order(g, root, out_list, out_count)
    rv_dep_graph_t *g;
    const char *root;
    char ***out_list;

    rv_u32 *out_count;
{
    rv_dep_node_t *cur;
    char **list;
    rv_u32 count;
    rv_u32 cap;

    if (!g || !root || !out_list || !out_count) return -1;
    cur = g->head;

    while (cur) {
        cur->visit_state = 0;
        cur = cur->next;
    }

    list = (char **)0;
    count = 0UL;
    cap = 0UL;

    if (rv_dfs_collect(g, root, &list, &count, &cap) != 0) {
        rv_u32 i;

        for (i = 0UL; i < count; i++) free(list[i]);

        free(list);

        return -1;
    }

    *out_list = list;
    *out_count = count;
    return 0;
}

int rv_dep_write_d_file(g, target, d_path)
    rv_dep_graph_t *g;

    const char *target;
    const char *d_path;
{
    FILE *fp;
    rv_dep_node_t *tnode;
    rv_dep_edge_t *e;


    if (!g || !target || !d_path) return -1;
    tnode = rv_dep_find(g, target);
    if (!tnode) return -1;

    fp = fopen(d_path, "w");
    if (!fp) return -1;

    fprintf(fp, "%s:", target);
    e = tnode->deps;
    while (e) {
        if (e->target && e->target[0] != '\0') {
            fprintf(fp, " %s", e->target);
        }
        e = e->next;
    }
    fprintf(fp, "\n");

    fclose(fp);
    return 0;
}
