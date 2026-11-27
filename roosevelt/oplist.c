#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "oplist.h"

extern FILE *rv_in;
extern rv_plist_t *rv_plist_root;
extern int rv_parse(void);

rv_plist_t *rv_plist_new_str(s, len)
    const char *s;
    rv_u32 len;
{
    rv_plist_t *n;
    char *buf;

    n = (rv_plist_t *)malloc(sizeof(rv_plist_t));

    if (!n) return (rv_plist_t *)0;
    memset(n, 0, sizeof(rv_plist_t));

    if (len == 0UL && !s) {
        buf = (char *)malloc(1);
        if (!buf) {
            free(n);

            return (rv_plist_t *)0;
        }

        buf[0] = '\0';
        n->type = RV_PLIST_STR;

        n->ref_count = 1UL;
        n->u.str.data = buf;
        n->u.str.len = 0UL;
        return n;
    }


    if (len == 0UL && s) {
        len = (rv_u32)strlen(s);
    }


    buf = (char *)malloc((size_t)(len + 1UL));
    if (!buf) {
        free(n);
        return (rv_plist_t *)0;
    }
    if (s && len > 0UL) {

        memcpy(buf, s, (size_t)len);
    }
    buf[len] = '\0';

    n->type = RV_PLIST_STR;
    n->ref_count = 1UL;

    n->u.str.data = buf;
    n->u.str.len = len;
    return n;
}

rv_plist_t *rv_plist_new_arr()

{
    rv_plist_t *n;

    n = (rv_plist_t *)malloc(sizeof(rv_plist_t));
    if (!n) return (rv_plist_t *)0;
    memset(n, 0, sizeof(rv_plist_t));

    n->type = RV_PLIST_ARR;
    n->ref_count = 1UL;
    n->u.arr.cap = 8UL;
    n->u.arr.count = 0UL;
    n->u.arr.items = (rv_plist_t **)malloc(sizeof(rv_plist_t *) * (size_t)n->u.arr.cap);
    if (!n->u.arr.items) {
        free(n);
        return (rv_plist_t *)0;
    }

    return n;
}


rv_plist_t *rv_plist_new_dict()
{
    rv_plist_t *n;

    n = (rv_plist_t *)malloc(sizeof(rv_plist_t));
    if (!n) return (rv_plist_t *)0;
    memset(n, 0, sizeof(rv_plist_t));

    n->type = RV_PLIST_DICT;
    n->ref_count = 1UL;
    n->u.dict.head = (rv_kv_t *)0;
    n->u.dict.tail = (rv_kv_t *)0;
    n->u.dict.count = 0UL;
    return n;
}

int rv_plist_arr_push(arr, item)
    rv_plist_t *arr;
    rv_plist_t *item;
{
    rv_plist_t **nitems;
    rv_u32 ncap;

    if (!arr || arr->type != RV_PLIST_ARR || !item) return -1;
    if (arr->u.arr.count >= arr->u.arr.cap) {
        if (arr->u.arr.cap > 0x3FFFFFFFUL) return -1;
        ncap = arr->u.arr.cap * 2UL;
        nitems = (rv_plist_t **)realloc(arr->u.arr.items,
                                        sizeof(rv_plist_t *) * (size_t)ncap);
        if (!nitems) return -1;
        arr->u.arr.items = nitems;
        arr->u.arr.cap = ncap;
    }
    arr->u.arr.items[arr->u.arr.count++] = item;
    return 0;
}

rv_plist_t *rv_plist_dict_get(dict, key)
    rv_plist_t *dict;
    const char *key;
{
    rv_kv_t *cur;

    if (!dict || dict->type != RV_PLIST_DICT || !key) return (rv_plist_t *)0;
    cur = dict->u.dict.head;
    while (cur) {
        if (strcmp(cur->key, key) == 0) return cur->val;
        cur = cur->next;
    }
    return (rv_plist_t *)0;
}

int rv_plist_dict_set(dict, key, val)
    rv_plist_t *dict;
    const char *key;
    rv_plist_t *val;
{
    rv_kv_t *cur;
    rv_kv_t *entry;
    rv_u32 klen;


    if (!dict || dict->type != RV_PLIST_DICT || !key || !val) return -1;


    cur = dict->u.dict.head;

    while (cur) {
        if (strcmp(cur->key, key) == 0) {
            rv_plist_free(cur->val);
            cur->val = val;
            return 0;
        }
        cur = cur->next;
    }

    entry = (rv_kv_t *)malloc(sizeof(rv_kv_t));
    if (!entry) return -1;
    klen = (rv_u32)strlen(key);
    entry->key = (char *)malloc((size_t)(klen + 1UL));
    if (!entry->key) {
        free(entry);
        return -1;

    }
    memcpy(entry->key, key, (size_t)(klen + 1UL));
    entry->key_len = klen;

    entry->val = val;
    entry->next = (rv_kv_t *)0;

    if (!dict->u.dict.head) {
        dict->u.dict.head = entry;
        dict->u.dict.tail = entry;
    } else {
        dict->u.dict.tail->next = entry;
        dict->u.dict.tail = entry;
    }
    if (dict->u.dict.count < 0xFFFFFFFFUL) {

        dict->u.dict.count++;
    }
    return 0;
}

rv_plist_t *rv_plist_clone(src)
    rv_plist_t *src;
{
    rv_plist_t *out;
    rv_u32 i;
    rv_kv_t *cur;

    if (!src) return (rv_plist_t *)0;


    if (src->type == RV_PLIST_STR) {
        return rv_plist_new_str(src->u.str.data, src->u.str.len);
    }

    if (src->type == RV_PLIST_ARR) {

        out = rv_plist_new_arr();
        if (!out) return (rv_plist_t *)0;
        for (i = 0UL; i < src->u.arr.count; i++) {
            rv_plist_t *c = rv_plist_clone(src->u.arr.items[i]);
            if (!c || rv_plist_arr_push(out, c) != 0) {
                rv_plist_free(c);
                rv_plist_free(out);
                return (rv_plist_t *)0;
            }
        }
        return out;
    }

    if (src->type == RV_PLIST_DICT) {
        out = rv_plist_new_dict();
        if (!out) return (rv_plist_t *)0;
        cur = src->u.dict.head;
        while (cur) {
            rv_plist_t *c = rv_plist_clone(cur->val);
            if (!c || rv_plist_dict_set(out, cur->key, c) != 0) {
                rv_plist_free(c);
                rv_plist_free(out);
                return (rv_plist_t *)0;
            }
            cur = cur->next;
        }
        return out;

    }

    return (rv_plist_t *)0;
}

int rv_plist_merge_into(dst, src)

    rv_plist_t *dst;
    rv_plist_t *src;
{
    rv_kv_t *cur;
    rv_plist_t *existing;
    rv_plist_t *cloned;

    if (!dst || !src) return -1;

    if (dst->type != RV_PLIST_DICT || src->type != RV_PLIST_DICT) return -1;

    cur = src->u.dict.head;
    while (cur) {
        existing = rv_plist_dict_get(dst, cur->key);
        if (existing && existing->type == RV_PLIST_DICT &&
            cur->val && cur->val->type == RV_PLIST_DICT) {

            if (rv_plist_merge_into(existing, cur->val) != 0) return -1;
        } else {
            cloned = rv_plist_clone(cur->val);
            if (!cloned) return -1;

            if (rv_plist_dict_set(dst, cur->key, cloned) != 0) {
                rv_plist_free(cloned);
                return -1;
            }
        }
        cur = cur->next;
    }
    return 0;
}

void rv_plist_free(node)
    rv_plist_t *node;
{
    rv_u32 i;
    rv_kv_t *cur;
    rv_kv_t *nxt;

    if (!node) return;
    if (node->ref_count > 1UL) {
        node->ref_count--;
        return;
    }

    if (node->type == RV_PLIST_STR) {
        if (node->u.str.data) free(node->u.str.data);
    } else if (node->type == RV_PLIST_ARR) {
        if (node->u.arr.items) {
            for (i = 0UL; i < node->u.arr.count; i++) {
                rv_plist_free(node->u.arr.items[i]);
            }
            free(node->u.arr.items);
        }
    } else if (node->type == RV_PLIST_DICT) {
        cur = node->u.dict.head;
        while (cur) {
            nxt = cur->next;
            if (cur->key) free(cur->key);
            rv_plist_free(cur->val);
            free(cur);
            cur = nxt;
        }
    }
    free(node);

}


static void rv_indent(out, n)
    FILE *out;
    int n;
{
    int i;

    for (i = 0; i < n; i++) fputs("  ", out);
}

void rv_plist_dump(node, out, indent)
    rv_plist_t *node;
    FILE *out;
    int indent;

{
    rv_u32 i;
    rv_kv_t *cur;


    if (!node || !out) return;
    if (node->type == RV_PLIST_STR) {
        fprintf(out, "\"%s\"", node->u.str.data ? node->u.str.data : "");
    } else if (node->type == RV_PLIST_ARR) {

        fputs("(\n", out);
        for (i = 0UL; i < node->u.arr.count; i++) {
            rv_indent(out, indent + 1);
            rv_plist_dump(node->u.arr.items[i], out, indent + 1);
            if (i + 1UL < node->u.arr.count) fputc(',', out);
            fputc('\n', out);
        }
        rv_indent(out, indent);
        fputc(')', out);
    } else if (node->type == RV_PLIST_DICT) {
        fputs("{\n", out);

        cur = node->u.dict.head;
        while (cur) {
            rv_indent(out, indent + 1);
            fprintf(out, "\"%s\" = ", cur->key ? cur->key : "");
            rv_plist_dump(cur->val, out, indent + 1);
            fputs(";\n", out);

            cur = cur->next;

        }
        rv_indent(out, indent);
        fputc('}', out);

    }
}

rv_plist_t *rv_plist_load_file(path)

    const char *path;
{
    FILE *fp;
    rv_plist_t *res;

    if (!path) return (rv_plist_t *)0;
    fp = fopen(path, "r");
    if (!fp) return (rv_plist_t *)0;

    rv_in = fp;
    rv_plist_root = (rv_plist_t *)0;
    if (rv_parse() != 0) {
        rv_plist_free(rv_plist_root);
        rv_plist_root = (rv_plist_t *)0;
    }
    fclose(fp);
    res = rv_plist_root;
    rv_plist_root = (rv_plist_t *)0;
    return res;
}


rv_plist_t *rv_plist_load_layers(home_dir)
    const char *home_dir;
{
    rv_plist_t *merged;
    rv_plist_t *layer;
    char home_buf[1024];

    merged = rv_plist_new_dict();
    if (!merged) return (rv_plist_t *)0;


    layer = rv_plist_load_file("/etc/roosevelt.plist");
    if (layer) {
        rv_plist_merge_into(merged, layer);
        rv_plist_free(layer);
    }

    if (home_dir && home_dir[0] != '\0') {
        if (strlen(home_dir) + sizeof("/.roosevelt.plist") <= sizeof(home_buf)) {
            sprintf(home_buf, "%s/.roosevelt.plist", home_dir);
            layer = rv_plist_load_file(home_buf);

            if (layer) {
                rv_plist_merge_into(merged, layer);
                rv_plist_free(layer);
            }
        }
    }

    layer = rv_plist_load_file("./.roosevelt.plist");
    if (layer) {
        rv_plist_merge_into(merged, layer);
        rv_plist_free(layer);
    }

    return merged;
}
