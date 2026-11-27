%{

/*
 * Roosevelt parser - NeXTstep old-style ASCII plist & .res grammar
 * Copyright (C) 2026 name of author
 * GPLv1+
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "res.h"

extern int rv_res_lex(void);
extern int rv_res_lineno;
extern char *rv_res_text;
void rv_res_error(/* const char *msg */);

rv_stmt_t *rv_res_prog = (rv_stmt_t *)0;

static char *rv_derive_ns(path)
    const char *path;
{
    const char *base;
    const char *slash;
    const char *dot;
    size_t nlen;
    char *ns;
    size_t i;


    if (!path || path[0] == '\0') return (char *)0;
    base = path;
    slash = strrchr(path, '/');
    if (slash) base = slash + 1;
    dot = strrchr(base, '.');
    nlen = dot ? (size_t)(dot - base) : strlen(base);
    if (nlen == 0) nlen = strlen(base);
    ns = (char *)malloc(nlen + 1);
    if (!ns) return (char *)0;
    memcpy(ns, base, nlen);
    ns[nlen] = '\0';
    for (i = 0; i < nlen; i++) {
        if (!((ns[i] >= 'A' && ns[i] <= 'Z') ||
              (ns[i] >= 'a' && ns[i] <= 'z') ||
              (ns[i] >= '0' && ns[i] <= '9') ||
              ns[i] == '_')) {
            ns[i] = '_';
        }
    }
    return ns;
}

static char *rv_join_space(lst)

    rv_str_list_t *lst;
{
    size_t total;

    rv_str_list_t *cur;
    char *out;

    const char *tok;

    size_t olen;

    if (!lst) {
        out = (char *)malloc(1);
        if (!out) return (char *)0;
        out[0] = '\0';
        return out;

    }
    total = 1;
    cur = lst;
    while (cur) {
        total += strlen(cur->item ? cur->item : "") + 1;
        cur = cur->next;
    }
    out = (char *)malloc(total);
    if (!out) return (char *)0;
    out[0] = '\0';
    olen = 0;
    cur = lst;
    while (cur) {
        tok = cur->item ? cur->item : "";
        if (olen > 0 &&
            strcmp(tok, ")") != 0 &&

            strcmp(tok, ":") != 0 &&
            tok[0] != '.' &&
            out[olen - 1] != '(' &&
            out[olen - 1] != ':' &&
            out[olen - 1] != '$') {
            out[olen++] = ' ';
            out[olen] = '\0';
        }
        strcat(out + olen, tok);
        olen += strlen(tok);
        cur = cur->next;
    }
    return out;
}

static char *rv_format_fn_call(fname, args)
    const char *fname;
    rv_str_list_t *args;
{

    size_t total;
    rv_str_list_t *cur;
    char *buf;
    int first;

    total = strlen(fname ? fname : "") + 4;
    cur = args;

    while (cur) {
        total += strlen(cur->item ? cur->item : "") + 4;
        cur = cur->next;

    }
    buf = (char *)malloc(total);
    if (!buf) return (char *)0;
    sprintf(buf, "%s(", fname ? fname : "");
    first = 1;
    cur = args;
    while (cur) {
        if (!first) strcat(buf, ",");
        first = 0;

        strcat(buf, "\"");
        strcat(buf, cur->item ? cur->item : "");
        strcat(buf, "\"");
        cur = cur->next;
    }
    strcat(buf, ")");
    return buf;
}

static char *rv_format_dollar_expr(inner)
    const char *inner;
{
    const char *s = inner ? inner : "";
    char *buf = (char *)malloc(strlen(s) + 4);
    if (!buf) return (char *)0;
    sprintf(buf, "$(%s)", s);
    return buf;
}
%}

%union {
    char          *str;
    rv_stmt_t     *stmt;
    rv_str_list_t *slist;
}

%token <str> RES_TOK_IDENT RES_TOK_SHNAME RES_TOK_ASTR RES_TOK_U8STR RES_TOK_RAWSTR RES_TOK_CMD
%token RES_KW_INCLUDE RES_KW_IMPORT RES_KW_INVOKE RES_KW_U8 RES_KW_PRINTF RES_KW_PRINT RES_KW_PUTC
%token RES_KW_DECLARE RES_KW_FUN RES_KW_RULE RES_KW_AUTORULE RES_KW_FOR RES_KW_IN
%token RES_KW_DONE RES_KW_END RES_TOK_ERR

%type <stmt>  program stmt_list stmt decl_item decl_list
%type <slist> dep_list item_list arg_list_opt arg_list invoke_tail dollar_parts
%type <str>   rhs_expr

%%


program
    : stmt_list
        {
            rv_res_prog = $1;
            $$ = $1;

        }
    ;


stmt_list
    : /* empty */
        {
            $$ = (rv_stmt_t *)0;
        }
    | stmt stmt_list
        {
            if ($1) {
                rv_stmt_t *tail = $1;
                while (tail->next) tail = tail->next;
                tail->next = $2;
                $$ = $1;
            } else {
                $$ = $2;
            }
        }
    ;

decl_list
    : /* empty */
        {
            $$ = (rv_stmt_t *)0;

        }
    | decl_item decl_list
        {
            if ($1) {
                $1->next = $2;
                $$ = $1;
            } else {

                $$ = $2;
            }
        }
    ;

arg_list_opt
    : /* empty */
        {
            $$ = (rv_str_list_t *)0;
        }
    | arg_list
        {
            $$ = $1;
        }
    | ',' arg_list

        {
            $$ = $2;
        }
    ;

arg_list
    : RES_TOK_RAWSTR
        {
            $$ = rv_str_list_new($1);
            free($1);
            if (!$$) YYABORT;
        }
    | RES_TOK_IDENT
        {
            $$ = rv_str_list_new($1);
            free($1);
            if (!$$) YYABORT;
        }
    | RES_TOK_RAWSTR ',' arg_list
        {
            rv_str_list_t *n = rv_str_list_new($1);
            free($1);
            if (!n) { rv_str_list_free($3); YYABORT; }
            n->next = $3;
            $$ = n;
        }
    | RES_TOK_IDENT ',' arg_list
        {
            rv_str_list_t *n = rv_str_list_new($1);
            free($1);
            if (!n) { rv_str_list_free($3); YYABORT; }
            n->next = $3;
            $$ = n;
        }
    ;

dollar_parts
    : RES_TOK_IDENT
        {

            $$ = rv_str_list_new($1);

            free($1);
            if (!$$) YYABORT;
        }
    | RES_TOK_IDENT dollar_parts
        {
            rv_str_list_t *n = rv_str_list_new($1);
            free($1);
            if (!n) { rv_str_list_free($2); YYABORT; }
            n->next = $2;
            $$ = n;
        }
    | ':' dollar_parts

        {
            rv_str_list_t *n = rv_str_list_new(":");

            if (!n) { rv_str_list_free($2); YYABORT; }
            n->next = $2;
            $$ = n;
        }
    ;

rhs_expr
    : RES_TOK_RAWSTR
        {
            $$ = $1;
        }
    | RES_TOK_CMD
        {
            $$ = $1;
        }
    | RES_TOK_IDENT
        {
            $$ = $1;
        }
    | '$' '(' dollar_parts ')'
        {
            char *joined = rv_join_space($3);
            rv_str_list_free($3);
            if (!joined) YYABORT;
            $$ = rv_format_dollar_expr(joined);
            free(joined);
            if (!$$) YYABORT;
        }
    | RES_TOK_IDENT '(' arg_list_opt ')'
        {
            $$ = rv_format_fn_call($1, $3);
            rv_str_list_free($3);
            free($1);
            if (!$$) YYABORT;
        }
    ;

decl_item
    : RES_TOK_IDENT '=' rhs_expr ';'
        {
            $$ = rv_stmt_new(RV_STMT_ASSIGN, $1, $3);
            free($1);
            free($3);
            if (!$$) YYABORT;
        }
    | RES_TOK_SHNAME '=' rhs_expr ';'
        {

            $$ = rv_stmt_new(RV_STMT_SHORTHAND, $1, $3);
            free($1);
            free($3);
            if (!$$) YYABORT;
        }
    | ';'

        {
            $$ = (rv_stmt_t *)0;
        }
    ;

dep_list
    : RES_TOK_IDENT
        {
            $$ = rv_str_list_new($1);
            free($1);
            if (!$$) YYABORT;
        }

    | RES_TOK_IDENT dep_list
        {
            rv_str_list_t *node = rv_str_list_new($1);
            free($1);
            if (!node) {

                rv_str_list_free($2);
                YYABORT;

            }
            node->next = $2;
            $$ = node;
        }
    ;

item_list
    : RES_TOK_IDENT
        {
            $$ = rv_str_list_new($1);
            free($1);
            if (!$$) YYABORT;
        }
    | RES_TOK_RAWSTR
        {
            $$ = rv_str_list_new($1);
            free($1);
            if (!$$) YYABORT;
        }
    | RES_TOK_IDENT ',' item_list
        {
            rv_str_list_t *node = rv_str_list_new($1);
            free($1);
            if (!node) {
                rv_str_list_free($3);
                YYABORT;
            }
            node->next = $3;
            $$ = node;

        }
    | RES_TOK_RAWSTR ',' item_list
        {
            rv_str_list_t *node = rv_str_list_new($1);
            free($1);
            if (!node) {
                rv_str_list_free($3);
                YYABORT;
            }
            node->next = $3;
            $$ = node;
        }
    | RES_TOK_IDENT item_list
        {
            rv_str_list_t *node = rv_str_list_new($1);
            free($1);

            if (!node) {
                rv_str_list_free($2);
                YYABORT;
            }
            node->next = $2;
            $$ = node;
        }
    | RES_TOK_RAWSTR item_list
        {
            rv_str_list_t *node = rv_str_list_new($1);
            free($1);
            if (!node) {
                rv_str_list_free($2);
                YYABORT;
            }
            node->next = $2;
            $$ = node;
        }
    ;

invoke_tail

    : /* empty */
        {
            $$ = (rv_str_list_t *)0;
        }

    | RES_TOK_IDENT invoke_tail
        {
            rv_str_list_t *n = rv_str_list_new($1);
            free($1);
            if (!n) { rv_str_list_free($2); YYABORT; }
            n->next = $2;
            $$ = n;
        }
    | RES_TOK_RAWSTR invoke_tail
        {
            rv_str_list_t *n = rv_str_list_new($1);
            free($1);
            if (!n) { rv_str_list_free($2); YYABORT; }
            n->next = $2;
            $$ = n;
        }
    | RES_TOK_CMD invoke_tail
        {
            rv_str_list_t *n = rv_str_list_new($1);
            free($1);
            if (!n) { rv_str_list_free($2); YYABORT; }

            n->next = $2;
            $$ = n;
        }
    | '$' invoke_tail
        {
            rv_str_list_t *n = rv_str_list_new("$");
            if (!n) { rv_str_list_free($2); YYABORT; }
            n->next = $2;
            $$ = n;
        }
    | '(' invoke_tail
        {
            rv_str_list_t *n = rv_str_list_new("(");
            if (!n) { rv_str_list_free($2); YYABORT; }
            n->next = $2;

            $$ = n;

        }
    | ')' invoke_tail

        {
            rv_str_list_t *n = rv_str_list_new(")");
            if (!n) { rv_str_list_free($2); YYABORT; }
            n->next = $2;
            $$ = n;
        }
    | ':' invoke_tail
        {
            rv_str_list_t *n = rv_str_list_new(":");
            if (!n) { rv_str_list_free($2); YYABORT; }
            n->next = $2;
            $$ = n;
        }
    ;

stmt
    : RES_KW_DECLARE '{' decl_list '}' ';'
        {
            $$ = $3;
        }
    | RES_TOK_IDENT '=' rhs_expr ';'
        {
            $$ = rv_stmt_new(RV_STMT_ASSIGN, $1, $3);
            free($1);

            free($3);
            if (!$$) YYABORT;
        }
    | RES_TOK_SHNAME '=' rhs_expr ';'
        {
            $$ = rv_stmt_new(RV_STMT_SHORTHAND, $1, $3);
            free($1);
            free($3);
            if (!$$) YYABORT;
        }
    | RES_TOK_SHNAME invoke_tail ';'
        {

            char *joined = rv_join_space($2);
            rv_str_list_free($2);

            $$ = rv_stmt_new(RV_STMT_CALL, $1, joined ? joined : "");
            free($1);
            if (joined) free(joined);
            if (!$$) YYABORT;
        }
    | RES_KW_INVOKE RES_TOK_SHNAME invoke_tail ';'
        {
            char *joined = rv_join_space($3);
            rv_str_list_free($3);
            $$ = rv_stmt_new(RV_STMT_PINVOKE, $2, joined ? joined : "");
            free($2);
            if (joined) free(joined);
            if (!$$) YYABORT;
        }
    | RES_KW_INVOKE RES_TOK_CMD ';'
        {
            $$ = rv_stmt_new(RV_STMT_PINVOKE, $2, (const char *)0);
            free($2);
            if (!$$) YYABORT;
        }
    | RES_KW_FUN RES_TOK_IDENT '{' stmt_list '}' ';'
        {
            rv_stmt_t *f = rv_stmt_new(RV_STMT_FUN_DEF, $2, (const char *)0);
            free($2);
            if (!f) { rv_stmt_free($4); YYABORT; }
            f->body = $4;
            $$ = f;
        }
    | RES_KW_FOR RES_TOK_IDENT RES_KW_IN '(' item_list ')' '{' stmt_list '}' ';'
        {
            rv_stmt_t *lp = rv_stmt_new(RV_STMT_FOR, $2, (const char *)0);
            free($2);
            if (!lp) { rv_str_list_free($5); rv_stmt_free($8); YYABORT; }
            lp->deps = $5;
            lp->body = $8;
            $$ = lp;
        }
    | RES_KW_AUTORULE RES_TOK_IDENT ':' dep_list '{' stmt_list '}' ';'
        {
            rv_stmt_t *ar = rv_stmt_new(RV_STMT_AUTORULE, $2, (const char *)0);

            free($2);
            if (!ar) { rv_str_list_free($4); rv_stmt_free($6); YYABORT; }
            ar->deps = $4;
            ar->body = $6;
            $$ = ar;
        }
    | RES_KW_AUTORULE RES_TOK_IDENT ':' '{' stmt_list '}' ';'
        {
            rv_stmt_t *ar = rv_stmt_new(RV_STMT_AUTORULE, $2, (const char *)0);
            free($2);

            if (!ar) { rv_stmt_free($5); YYABORT; }
            ar->body = $5;
            $$ = ar;
        }
    | RES_KW_RULE RES_TOK_IDENT ':' dep_list '{' stmt_list '}' ';'
        {
            rv_stmt_t *r = rv_stmt_new(RV_STMT_RULE, $2, (const char *)0);

            free($2);
            if (!r) { rv_str_list_free($4); rv_stmt_free($6); YYABORT; }
            r->deps = $4;
            r->body = $6;
            $$ = r;
        }
    | RES_KW_RULE RES_TOK_IDENT ':' '{' stmt_list '}' ';'
        {
            rv_stmt_t *r = rv_stmt_new(RV_STMT_RULE, $2, (const char *)0);

            free($2);
            if (!r) { rv_stmt_free($5); YYABORT; }
            r->body = $5;
            $$ = r;
        }
    | RES_KW_INCLUDE RES_TOK_RAWSTR ';'
        {

            $$ = rv_stmt_new(RV_STMT_IMPORT, $2, (const char *)0);
            free($2);

            if (!$$) YYABORT;
        }
    | RES_KW_INCLUDE RES_TOK_IDENT ';'
        {
            const char *p = $2;
            if (p[0] == '@') p++;
            $$ = rv_stmt_new(RV_STMT_IMPORT, p, (const char *)0);
            free($2);
            if (!$$) YYABORT;
        }
    | RES_KW_IMPORT RES_TOK_IDENT RES_TOK_RAWSTR ';'
        {
            $$ = rv_stmt_new(RV_STMT_IMPORT, $3, $2);
            free($2);
            free($3);

            if (!$$) YYABORT;
        }
    | RES_KW_IMPORT RES_TOK_IDENT RES_TOK_IDENT ';'
        {
            const char *p = $3;

            if (p[0] == '@') p++;
            $$ = rv_stmt_new(RV_STMT_IMPORT, p, $2);
            free($2);

            free($3);
            if (!$$) YYABORT;
        }
    | RES_KW_IMPORT RES_TOK_RAWSTR ';'
        {
            char *ns = rv_derive_ns($2);$$ = rv_stmt_new(RV_STMT_IMPORT, $2, ns);
            if (ns) free(ns);
            free($2);
            if (!$$) YYABORT;

        }
    | RES_KW_IMPORT RES_TOK_IDENT ';'

        {
            const char *p = $2;
            char *ns;
            if (p[0] == '@') p++;
            ns = rv_derive_ns(p);
            $$ = rv_stmt_new(RV_STMT_IMPORT, p, ns);
            if (ns) free(ns);
            free($2);
            if (!$$) YYABORT;
        }
    | RES_KW_INVOKE RES_TOK_IDENT ';'
        {
            char *colon = strchr($2, ':');

            const char *fpart = $2;

            const char *spart = (const char *)0;
            if (fpart[0] == '@') fpart++;
            if (colon) {
                *colon = '\0';

                spart = colon + 1;
            }
            $$ = rv_stmt_new(RV_STMT_INVOKE, fpart, spart);
            free($2);
            if (!$$) YYABORT;

        }
    | RES_KW_PRINT RES_TOK_ASTR ';'
        {
            $$ = rv_stmt_new(RV_STMT_PRINT, $2, "A");

            free($2);
            if (!$$) YYABORT;
        }
    | RES_KW_PRINT RES_TOK_U8STR ';'
        {
            $$ = rv_stmt_new(RV_STMT_PRINT, $2, "U8");
            free($2);
            if (!$$) YYABORT;

        }
    | RES_KW_PRINT RES_KW_U8 RES_TOK_RAWSTR ';'
        {
            $$ = rv_stmt_new(RV_STMT_PRINT, $3, "U8");
            free($3);
            if (!$$) YYABORT;
        }
    | RES_KW_PRINT RES_TOK_RAWSTR ';'
        {
            /* Default print encoding is ASCII (print A"...") */
            $$ = rv_stmt_new(RV_STMT_PRINT, $2, "A");
            free($2);
            if (!$$) YYABORT;
        }
    | RES_KW_PRINT ';'
        {
            $$ = rv_stmt_new(RV_STMT_PRINT, "", "A");
            if (!$$) YYABORT;
        }
    | RES_KW_PRINTF RES_TOK_RAWSTR arg_list_opt ';'
        {
            char *joined = rv_join_space($3);
            rv_str_list_free($3);$$ = rv_stmt_new(RV_STMT_PRINT_ERR, $2, joined ? joined : "");
            free($2);

            if (joined) free(joined);
            if (!$$) YYABORT;

        }
    | RES_KW_PRINTF RES_TOK_ASTR arg_list_opt ';'
        {
            char *joined = rv_join_space($3);

            rv_str_list_free($3);$$ = rv_stmt_new(RV_STMT_PRINT_ERR, $2, joined ? joined : "");
            free($2);
            if (joined) free(joined);
            if (!$$) YYABORT;
        }
    | RES_KW_PUTC RES_TOK_RAWSTR ';'
        {
            $$ = rv_stmt_new(RV_STMT_PRINT_ERR, $2, "PUTC");
            free($2);
            if (!$$) YYABORT;
        }
    | RES_KW_PUTC RES_TOK_ASTR ';'

        {
            $$ = rv_stmt_new(RV_STMT_PRINT_ERR, $2, "PUTC");
            free($2);
            if (!$$) YYABORT;
        }
    | RES_KW_PUTC RES_TOK_IDENT ';'
        {
            $$ = rv_stmt_new(RV_STMT_PRINT_ERR, $2, "PUTC");
            free($2);
            if (!$$) YYABORT;
        }
    | RES_TOK_IDENT '(' arg_list_opt ')' ';'
        {
            char *joined = rv_join_space($3);
            rv_str_list_free($3);$$ = rv_stmt_new(RV_STMT_CALL, $1, joined ? joined : "");
            free($1);
            if (joined) free(joined);

            if (!$$) YYABORT;
        }
    | RES_TOK_IDENT ';'
        {
            $$ = rv_stmt_new(RV_STMT_CALL, $1, "");
            free($1);
            if (!$$) YYABORT;

        }
    | RES_KW_DONE ';'
        {
            $$ = rv_stmt_new(RV_STMT_DONE, (const char *)0, (const char *)0);
            if (!$$) YYABORT;
        }
    | RES_KW_END
        {
            $$ = rv_stmt_new(RV_STMT_DONE, (const char *)0, (const char *)0);
            if (!$$) YYABORT;
        }
    | ';'
        {
            $$ = (rv_stmt_t *)0;
        }
    ;

%%

void rv_res_error(msg)
    const char *msg;
{
    fprintf(stderr, "roosevelt: %s at line %d near '%s'\n",

            msg ? msg : "syntax error",
            rv_res_lineno,
            rv_res_text ? rv_res_text : "");
}
