#ifndef RV_RES_H
#define RV_RES_H

#include <stddef.h>
#include "oplist.h"

#include "depends.h"
#include "ros.h"


typedef enum {
    RV_STMT_ASSIGN = 1,
    RV_STMT_SHORTHAND,
    RV_STMT_CALL,
    RV_STMT_PINVOKE,
    RV_STMT_FUN_DEF,
    RV_STMT_FOR,
    RV_STMT_AUTORULE,
    RV_STMT_RULE,
    RV_STMT_IMPORT,
    RV_STMT_INVOKE,
    RV_STMT_PRINT,
    RV_STMT_PRINT_ERR,
    RV_STMT_DONE
} rv_stmt_kind_t;

typedef struct rv_str_list     rv_str_list_t;
typedef struct rv_stmt         rv_stmt_t;
typedef struct rv_var_entry    rv_var_entry_t;
typedef struct rv_fun_entry    rv_fun_entry_t;
typedef struct rv_autorule_entry rv_autorule_entry_t;
typedef struct rv_res_ctx      rv_res_ctx_t;


struct rv_str_list {
    char          *item;
    rv_str_list_t *next;

};

struct rv_stmt {
    rv_stmt_kind_t  kind;
    char           *arg1;
    char           *arg2;
    rv_str_list_t  *deps;
    rv_stmt_t      *body;
    rv_stmt_t      *next;
};

struct rv_var_entry {
    char           *name;
    char           *val;
    rv_u8           is_shorthand;
    rv_var_entry_t *next;

};

struct rv_fun_entry {
    char           *name;
    rv_stmt_t      *body;

    rv_fun_entry_t *next;

};

struct rv_autorule_entry {
    char                 *target_pat;
    char                 *dep_pat;
    rv_stmt_t            *body;
    rv_autorule_entry_t  *next;
};

struct rv_res_ctx {
    const char          **search_paths;
    rv_u32                search_count;

    rv_dep_graph_t       *deps;
    rv_ros_file_t        *ros_state;
    const char           *d_out_dir;
    rv_var_entry_t       *vars;
    rv_fun_entry_t       *funs;
    rv_autorule_entry_t  *autorules;
    rv_ulong              call_depth;
    int                   stop_requested;
};


rv_str_list_t *rv_str_list_new(/* const char *item */);
void           rv_str_list_free(/* rv_str_list_t *lst */);
rv_stmt_t     *rv_stmt_new(/* rv_stmt_kind_t kind, const char *a1, const char *a2 */);

void           rv_stmt_free(/* rv_stmt_t *s */);

int            rv_res_set_var(/* rv_res_ctx_t *ctx, const char *name, const char *val, rv_u8 is_sh */);

const char    *rv_res_get_var(/* rv_res_ctx_t *ctx, const char *name, rv_u8 is_sh */);

char          *rv_res_expand_str(/* rv_res_ctx_t *ctx, const char *src */);
int            rv_res_eval_stmts(/* rv_res_ctx_t *ctx, rv_stmt_t *stmts */);

int            rv_res_run_file(/* rv_res_ctx_t *ctx, const char *path */);
int            rv_res_run_string(/* rv_res_ctx_t *ctx, const char *code */);

#endif /* RV_RES_H */
