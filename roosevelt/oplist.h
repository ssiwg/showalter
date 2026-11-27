#ifndef RV_OPLIST_H
#define RV_OPLIST_H


#include <stdio.h>
#include <stddef.h>

#ifndef RV_INTEGER_TYPES_DEFINED
#define RV_INTEGER_TYPES_DEFINED
typedef unsigned char  rv_u8;
typedef unsigned short rv_u16;
typedef unsigned int   rv_u32;
typedef unsigned long  rv_ulong;
#endif

typedef enum {
    RV_PLIST_STR = 1,

    RV_PLIST_DICT = 2,
    RV_PLIST_ARR = 3
} rv_plist_kind_t;

typedef struct rv_plist rv_plist_t;
typedef struct rv_kv    rv_kv_t;

struct rv_kv {
    char       *key;
    rv_u32      key_len;
    rv_plist_t *val;
    rv_kv_t    *next;
};

struct rv_plist {
    rv_plist_kind_t type;
    rv_ulong        ref_count;
    union {
        struct {

            char  *data;
            rv_u32 len;
        } str;
        struct {
            rv_kv_t *head;
            rv_kv_t *tail;
            rv_u32   count;
        } dict;
        struct {
            rv_plist_t **items;
            rv_u32       count;
            rv_u32       cap;
        } arr;
    } u;
};

rv_plist_t *rv_plist_new_str(/* const char *ptr, rv_u32 len */);
rv_plist_t *rv_plist_new_dict(void);
rv_plist_t *rv_plist_new_arr(void);

void        rv_plist_free(/* rv_plist_t *node */);
int         rv_plist_dict_set(/* rv_plist_t *dict, const char *key, rv_plist_t *val */);
rv_plist_t *rv_plist_dict_get(/* const rv_plist_t *dict, const char *key */);
int         rv_plist_arr_push(/* rv_plist_t *arr, rv_plist_t *item */);
rv_plist_t *rv_plist_clone(/* const rv_plist_t *src */);
int         rv_plist_merge_into(/* rv_plist_t *dst, const rv_plist_t *src */);
void        rv_plist_dump(/* const rv_plist_t *node, FILE *out, int indent */);

#endif /* RV_OPLIST_H */
