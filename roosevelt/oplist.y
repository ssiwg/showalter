%{
#include <stdio.h>

#include <stdlib.h>
#include "oplist.h"

extern int yylex(void);
void yyerror(/* const char *msg */);

rv_plist_t *rv_plist_root = (rv_plist_t *)0;
%}


%define api.prefix {rv_}

%union {
    struct {
        char  *ptr;
        rv_u32 len;
    } str;

    rv_plist_t *node;
    rv_kv_t    *kv;
}

%token <str> RV_TOK_STR
%token RV_TOK_ERR

%type <node> plist value dict arr arr_items_opt arr_items

%type <kv>   kv_list_opt kv_list kv_entry

%%

plist

    : value
        {
            rv_plist_root = $1;
            $$ = $1;
        }

    ;

value
    : RV_TOK_STR
        {
            $$ = rv_plist_new_str($1.ptr, $1.len);
            free($1.ptr);
            if (!$$) YYABORT;
        }
    | dict
        {
            $$ = $1;
        }
    | arr
        {

            $$ = $1;
        }
    ;

dict
    : '{' kv_list_opt '}'
        {
            rv_plist_t *d = rv_plist_new_dict();
            rv_kv_t *cur = $2;
            if (!d) YYABORT;

            while (cur) {
                rv_kv_t *nxt = cur->next;
                cur->next = (rv_kv_t *)0;

                if (rv_plist_dict_set(d, cur->key, cur->val) != 0) {
                    free(cur->key);
                    rv_plist_free(cur->val);
                    free(cur);
                    rv_plist_free(d);
                    YYABORT;

                }
                free(cur->key);
                free(cur);
                cur = nxt;
            }
            $$ = d;
        }
    ;

kv_list_opt
    : /* empty */
        {
            $$ = (rv_kv_t *)0;
        }

    | kv_list
        {
            $$ = $1;
        }
    ;

kv_list
    : kv_entry
        {
            $$ = $1;
        }
    | kv_entry ';'
        {
            $$ = $1;
        }
    | kv_entry ';' kv_list
        {
            rv_kv_t *tail = $1;
            while (tail->next) tail = tail->next;
            tail->next = $3;
            $$ = $1;
        }
    ;

kv_entry
    : RV_TOK_STR '=' value
        {
            rv_kv_t *kv = (rv_kv_t *)malloc(sizeof(rv_kv_t));
            if (!kv) {
                free($1.ptr);
                rv_plist_free($3);
                YYABORT;
            }

            kv->key = $1.ptr;
            kv->key_len = $1.len;
            kv->val = $3;
            kv->next = (rv_kv_t *)0;
            $$ = kv;
        }
    ;

arr
    : '(' arr_items_opt ')'
        {
            $$ = $2;
        }
    ;

arr_items_opt
    : /* empty */
        {
            rv_plist_t *a = rv_plist_new_arr();
            if (!a) YYABORT;
            $$ = a;
        }
    | arr_items
        {
            $$ = $1;
        }
    | arr_items ','
        {

            $$ = $1;
        }
    ;

arr_items
    : value
        {
            rv_plist_t *a = rv_plist_new_arr();
            if (!a || rv_plist_arr_push(a, $1) != 0) {
                rv_plist_free($1);
                rv_plist_free(a);
                YYABORT;
            }

            $$ = a;
        }
    | arr_items ',' value
        {

            if (rv_plist_arr_push($1, $3) != 0) {
                rv_plist_free($3);
                YYABORT;
            }
            $$ = $1;
        }
    ;

%%


void yyerror(msg)
    const char *msg;
{
    fprintf(stderr, "roosevelt: plist parse error: %s\n", msg ? msg : "syntax error");
}
