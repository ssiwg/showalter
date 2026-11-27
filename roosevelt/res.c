/*
 * Roosevelt evaluator - NeXTstep old-style ASCII plist & .res runtime
 * Copyright (C) 2026 name of author
 * GPLv1+

 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "res.h"

extern FILE *rv_res_in;
extern rv_stmt_t *rv_res_prog;
extern int rv_res_parse(void);
extern void *rv_res__scan_string(/* const char *str */);
extern void rv_res__delete_buffer(/* void *buf */);

static char *rv_rdup(s)
    const char *s;
{
    size_t n;
    char *p;

    if (!s) return (char *)0;
    n = strlen(s);
    p = (char *)malloc(n + 1);
    if (!p) return (char *)0;
    memcpy(p, s, n + 1);
    return p;
}

static char *rv_ns_join(ns, sep, name)
    const char *ns;
    const char *sep;
    const char *name;
{

    size_t n1 = strlen(ns ? ns : "");
    size_t n2 = strlen(sep ? sep : "");
    size_t n3 = strlen(name ? name : "");
    char *buf = (char *)malloc(n1 + n2 + n3 + 1);

    if (!buf) return (char *)0;

    memcpy(buf, ns ? ns : "", n1);
    memcpy(buf + n1, sep ? sep : "", n2);
    memcpy(buf + n1 + n2, name ? name : "", n3 + 1);
    return buf;
}


rv_str_list_t *rv_str_list_new(item)

    const char *item;
{
    rv_str_list_t *node;

    node = (rv_str_list_t *)malloc(sizeof(rv_str_list_t));
    if (!node) return (rv_str_list_t *)0;
    node->item = rv_rdup(item);
    node->next = (rv_str_list_t *)0;
    if (!node->item) {
        free(node);
        return (rv_str_list_t *)0;
    }
    return node;
}


void rv_str_list_free(lst)
    rv_str_list_t *lst;

{
    rv_str_list_t *nxt;

    while (lst) {
        nxt = lst->next;
        if (lst->item) free(lst->item);
        free(lst);
        lst = nxt;
    }
}

rv_stmt_t *rv_stmt_new(kind, a1, a2)
    rv_stmt_kind_t kind;
    const char *a1;
    const char *a2;

{
    rv_stmt_t *s;

    s = (rv_stmt_t *)malloc(sizeof(rv_stmt_t));
    if (!s) return (rv_stmt_t *)0;
    memset(s, 0, sizeof(rv_stmt_t));
    s->kind = kind;
    s->arg1 = rv_rdup(a1);
    s->arg2 = rv_rdup(a2);
    s->deps = (rv_str_list_t *)0;
    s->body = (rv_stmt_t *)0;
    s->next = (rv_stmt_t *)0;
    return s;
}

void rv_stmt_free(s)
    rv_stmt_t *s;
{
    rv_stmt_t *nxt;

    while (s) {
        nxt = s->next;

        if (s->arg1) free(s->arg1);
        if (s->arg2) free(s->arg2);

        rv_str_list_free(s->deps);
        rv_stmt_free(s->body);
        free(s);
        s = nxt;
    }
}

int rv_res_set_var(ctx, name, val, is_sh)
    rv_res_ctx_t *ctx;
    const char *name;
    const char *val;
    rv_u8 is_sh;
{
    rv_var_entry_t *cur;
    rv_var_entry_t *entry;
    char *vcopy;


    if (!ctx || !name) return -1;
    cur = ctx->vars;
    while (cur) {
        if (cur->is_shorthand == is_sh && strcmp(cur->name, name) == 0) {
            vcopy = rv_rdup(val ? val : "");
            if (!vcopy) return -1;
            if (cur->val) free(cur->val);
            cur->val = vcopy;
            return 0;
        }
        cur = cur->next;
    }

    entry = (rv_var_entry_t *)malloc(sizeof(rv_var_entry_t));
    if (!entry) return -1;
    entry->name = rv_rdup(name);
    entry->val = rv_rdup(val ? val : "");
    entry->is_shorthand = is_sh;
    if (!entry->name || !entry->val) {
        if (entry->name) free(entry->name);
        if (entry->val) free(entry->val);
        free(entry);

        return -1;
    }
    entry->next = ctx->vars;
    ctx->vars = entry;
    return 0;
}

const char *rv_res_get_var(ctx, name, is_sh)
    rv_res_ctx_t *ctx;
    const char *name;
    rv_u8 is_sh;
{
    rv_var_entry_t *cur;

    if (!ctx || !name) return (const char *)0;
    cur = ctx->vars;
    while (cur) {
        if (cur->is_shorthand == is_sh && strcmp(cur->name, name) == 0) {
            return cur->val;
        }
        cur = cur->next;
    }
    return (const char *)0;
}

static int rv_res_reg_fun(ctx, name, body)
    rv_res_ctx_t *ctx;
    const char *name;
    rv_stmt_t *body;
{
    rv_fun_entry_t *cur;
    rv_fun_entry_t *entry;

    if (!ctx || !name) return -1;

    cur = ctx->funs;

    while (cur) {
        if (strcmp(cur->name, name) == 0) {
            cur->body = body;
            return 0;
        }
        cur = cur->next;
    }
    entry = (rv_fun_entry_t *)malloc(sizeof(rv_fun_entry_t));
    if (!entry) return -1;
    entry->name = rv_rdup(name);
    entry->body = body;
    if (!entry->name) {
        free(entry);
        return -1;
    }
    entry->next = ctx->funs;
    ctx->funs = entry;
    return 0;
}

static rv_fun_entry_t *rv_res_find_fun(ctx, name)
    rv_res_ctx_t *ctx;

    const char *name;
{
    rv_fun_entry_t *cur;
    if (!ctx || !name) return (rv_fun_entry_t *)0;
    cur = ctx->funs;
    while (cur) {
        if (strcmp(cur->name, name) == 0) return cur;
        cur = cur->next;
    }
    return (rv_fun_entry_t *)0;
}

static int rv_res_reg_autorule(ctx, tpat, dpat, body)
    rv_res_ctx_t *ctx;
    const char *tpat;
    const char *dpat;
    rv_stmt_t *body;
{
    rv_autorule_entry_t *entry;


    if (!ctx || !tpat) return -1;
    entry = (rv_autorule_entry_t *)malloc(sizeof(rv_autorule_entry_t));
    if (!entry) return -1;
    entry->target_pat = rv_rdup(tpat);
    entry->dep_pat = rv_rdup(dpat ? dpat : "");
    entry->body = body;

    if (!entry->target_pat || !entry->dep_pat) {
        if (entry->target_pat) free(entry->target_pat);

        if (entry->dep_pat) free(entry->dep_pat);
        free(entry);
        return -1;
    }
    entry->next = ctx->autorules;
    ctx->autorules = entry;

    return 0;

}


static void rv_emit_cfg_token(tok, out, opos, cap)
    const char *tok;
    char *out;
    size_t *opos;
    size_t cap;
{
    char mapped[256];

    if (!tok || tok[0] == '\0') return;

    if (strncmp(tok, "standard=", 9) == 0) {
        sprintf(mapped, "-std=%s", tok + 9);
    } else if (strcmp(tok, "permissive") == 0 || strcmp(tok, "permissive=1") == 0) {
        strcpy(mapped, "-fpermissive");
    } else if (strcmp(tok, "pedantic") == 0 || strcmp(tok, "pedantic=1") == 0) {
        strcpy(mapped, "-pedantic");
    } else if (strcmp(tok, "wall") == 0 || strcmp(tok, "warn=all") == 0) {
        strcpy(mapped, "-Wall");
    } else if (strchr(tok, '=') != (char *)0) {
        sprintf(mapped, "-%s", tok);
    } else {
        sprintf(mapped, "%s", tok);

    }

    if (*opos > 0 && *opos + 1 < cap) {

        out[(*opos)++] = ' ';
        out[*opos] = '\0';
    }
    if (*opos + strlen(mapped) + 1 < cap) {
        strcpy(out + *opos, mapped);
        *opos += strlen(mapped);
    }
}

static char *rv_eval_lists2cfg(args_str)
    const char *args_str;
{
    size_t cap;
    size_t opos;
    char *buf;
    char item[256];
    size_t ilen;
    const char *p;

    cap = strlen(args_str ? args_str : "") * 3 + 64;
    buf = (char *)malloc(cap);
    if (!buf) return (char *)0;
    buf[0] = '\0';
    opos = 0;

    p = args_str ? args_str : "";
    while (*p) {
        if (*p == '"') {
            p++;
            ilen = 0;
            while (*p && *p != '"') {
                if (*p == '\\' && p[1] != '\0') p++;
                if (ilen + 1 < sizeof(item)) item[ilen++] = *p;
                p++;
            }

            item[ilen] = '\0';
            if (*p == '"') p++;
            rv_emit_cfg_token(item, buf, &opos, cap);
        } else if (*p == ' ' || *p == '\t' || *p == ',') {
            p++;
        } else {
            ilen = 0;
            while (*p && *p != ',' && *p != ' ' && *p != '\t') {
                if (ilen + 1 < sizeof(item)) item[ilen++] = *p;
                p++;

            }
            item[ilen] = '\0';
            rv_emit_cfg_token(item, buf, &opos, cap);

        }
    }
    return buf;

}


static char *rv_eval_rhs(ctx, raw_rhs)
    rv_res_ctx_t *ctx;
    const char *raw_rhs;
{
    size_t len;
    char *buf;

    if (!raw_rhs) return rv_rdup("");
    while (*raw_rhs == ' ' || *raw_rhs == '\t') raw_rhs++;

    if (strncmp(raw_rhs, "lists2cfg(", 10) == 0) {

        const char *start = raw_rhs + 10;
        const char *end = strrchr(start, ')');
        size_t alen = end ? (size_t)(end - start) : strlen(start);
        char *args_copy = (char *)malloc(alen + 1);
        char *cfg_str;
        if (!args_copy) return (char *)0;
        memcpy(args_copy, start, alen);
        args_copy[alen] = '\0';
        cfg_str = rv_eval_lists2cfg(args_copy);
        free(args_copy);
        if (!cfg_str) return (char *)0;
        buf = rv_res_expand_str(ctx, cfg_str);
        free(cfg_str);
        return buf;
    }


    len = strlen(raw_rhs);
    if (len >= 2 && raw_rhs[0] == '"' && raw_rhs[len - 1] == '"') {
        buf = (char *)malloc(len - 1);
        if (!buf) return (char *)0;
        memcpy(buf, raw_rhs + 1, len - 2);

        buf[len - 2] = '\0';
        return rv_res_expand_str(ctx, buf);
    }

    return rv_res_expand_str(ctx, raw_rhs);
}

static char *rv_apply_subst(val, mod)
    const char *val;
    const char *mod;
{
    const char *eq;
    char *copy;
    char *pos;

    size_t old_len;

    size_t new_len;

    size_t vlen;

    if (!val) val = "";
    if (!mod || mod[0] == '\0') return rv_rdup(val);


    if (mod[0] == '-') {
        const char *sfx = mod + 1;
        size_t slen = strlen(sfx);
        vlen = strlen(val);
        if (slen <= vlen && strcmp(val + vlen - slen, sfx) == 0) {
            copy = (char *)malloc(vlen - slen + 1);
            if (!copy) return (char *)0;

            memcpy(copy, val, vlen - slen);

            copy[vlen - slen] = '\0';

            return copy;
        }

        return rv_rdup(val);
    }

    eq = strchr(mod, '=');
    if (eq) {
        size_t mlen = (size_t)(eq - mod);
        char *old_s = (char *)malloc(mlen + 1);
        const char *new_s = eq + 1;
        if (!old_s) return (char *)0;
        memcpy(old_s, mod, mlen);
        old_s[mlen] = '\0';
        old_len = strlen(old_s);
        new_len = strlen(new_s);


        copy = rv_rdup(val);
        if (!copy || old_len == 0) {
            free(old_s);
            return copy;
        }

        while ((pos = strstr(copy, old_s)) != (char *)0) {
            size_t prefix_len = (size_t)(pos - copy);
            size_t suffix_len = strlen(pos + old_len);
            char *next_s = (char *)malloc(prefix_len + new_len + suffix_len + 1);
            if (!next_s) {
                free(old_s);

                free(copy);

                return (char *)0;
            }

            memcpy(next_s, copy, prefix_len);
            memcpy(next_s + prefix_len, new_s, new_len);
            memcpy(next_s + prefix_len + new_len, pos + old_len, suffix_len + 1);
            free(copy);
            copy = next_s;
        }
        free(old_s);
        return copy;
    }

    return rv_rdup(val);
}

char *rv_res_expand_str(ctx, src)
    rv_res_ctx_t *ctx;
    const char *src;
{
    size_t cap;
    size_t len;
    char *out;
    const char *p;

    if (!src) return rv_rdup("");

    cap = strlen(src) * 2 + 64;
    out = (char *)malloc(cap);
    if (!out) return (char *)0;
    out[0] = '\0';
    len = 0;

    p = src;

    while (*p) {
        if (p[0] == '$' && p[1] == '(') {
            const char *end = strchr(p + 2, ')');
            if (end) {
                size_t expr_len = (size_t)(end - (p + 2));

                char *expr = (char *)malloc(expr_len + 1);
                char *colon;
                const char *vname;
                const char *mod;
                const char *raw_v;
                char *sub_v;

                if (!expr) { free(out); return (char *)0; }
                memcpy(expr, p + 2, expr_len);
                expr[expr_len] = '\0';

                colon = strchr(expr, ':');
                vname = expr;
                mod = "";
                if (colon) {
                    *colon = '\0';
                    mod = colon + 1;
                }

                raw_v = rv_res_get_var(ctx, vname, 0);
                sub_v = rv_apply_subst(raw_v ? raw_v : "", mod);
                free(expr);

                if (sub_v) {
                    size_t add_len = strlen(sub_v);

                    if (len + add_len + 1 > cap) {
                        char *nout;
                        cap = (len + add_len + 1) * 2;
                        nout = (char *)realloc(out, cap);
                        if (!nout) { free(sub_v); free(out); return (char *)0; }
                        out = nout;
                    }
                    memcpy(out + len, sub_v, add_len + 1);
                    len += add_len;
                    free(sub_v);
                }

                p = end + 1;

                continue;
            }
        }
        if (len + 2 > cap) {
            char *nout;
            cap *= 2;
            nout = (char *)realloc(out, cap);
            if (!nout) { free(out); return (char *)0; }
            out = nout;
        }
        out[len++] = *p++;
        out[len] = '\0';
    }

    return out;
}

static void rv_emit_printf(ctx, fmt, args_str)
    rv_res_ctx_t *ctx;
    const char *fmt;
    const char *args_str;
{

    char *exp_fmt = rv_res_expand_str(ctx, fmt ? fmt : "");
    char *exp_args = rv_res_expand_str(ctx, args_str ? args_str : "");
    const char *p;
    const char *ap;

    if (!exp_fmt || !exp_args) {
        if (exp_fmt) free(exp_fmt);
        if (exp_args) free(exp_args);
        return;
    }


    p = exp_fmt;
    ap = exp_args;
    while (*ap == ' ' || *ap == '\t') ap++;

    while (*p) {
        if (p[0] == '%' && p[1] == 's') {
            char tok[512];
            size_t tlen = 0;
            while (*ap == ' ' || *ap == '\t' || *ap == ',') ap++;
            if (*ap == '"') {

                ap++;
                while (*ap && *ap != '"') {
                    if (*ap == '\\' && ap[1] != '\0') ap++;
                    if (tlen + 1 < sizeof(tok)) tok[tlen++] = *ap;
                    ap++;
                }

                if (*ap == '"') ap++;
            } else {
                while (*ap && *ap != ' ' && *ap != '\t' && *ap != ',') {
                    if (tlen + 1 < sizeof(tok)) tok[tlen++] = *ap;

                    ap++;
                }
            }
            tok[tlen] = '\0';
            printf("%s", tok);
            p += 2;
        } else if (p[0] == '%' && p[1] == '%') {
            putchar('%');
            p += 2;
        } else if (p[0] == '\\' && p[1] == 'n') {
            putchar('\n');
            p += 2;
        } else if (p[0] == '\\' && p[1] == 't') {
            putchar('\t');
            p += 2;
        } else {
            putchar(*p++);
        }
    }

    free(exp_fmt);
    free(exp_args);
}


static int rv_resolve_res_path(ctx, name, out_path, out_cap)
    rv_res_ctx_t *ctx;
    const char *name;
    char *out_path;
    size_t out_cap;
{
    FILE *fp;
    rv_u32 i;

    if (!name || !out_path || out_cap == 0) return -1;

    if (ctx && ctx->search_paths) {

        for (i = 0UL; i < ctx->search_count; i++) {
            const char *dir = ctx->search_paths[i];
            if (!dir || dir[0] == '\0') continue;
            if (strlen(dir) + 1 + strlen(name) + 1 <= out_cap) {
                sprintf(out_path, "%s/%s", dir, name);
                fp = fopen(out_path, "r");
                if (fp) {
                    fclose(fp);
                    return 0;
                }
            }
        }
    }

    if (strlen(name) + 3 <= out_cap) {
        sprintf(out_path, "./%s", name);
        fp = fopen(out_path, "r");
        if (fp) {

            fclose(fp);
            return 0;
        }
    }

    return -1;
}

static int rv_import_namespaced(ctx, ns, resolved_path)
    rv_res_ctx_t *ctx;
    const char *ns;
    const char *resolved_path;
{
    rv_res_ctx_t sub;
    rv_var_entry_t *vc;
    rv_fun_entry_t *fc;

    int rc;

    memset(&sub, 0, sizeof(sub));
    sub.search_paths = ctx->search_paths;
    sub.search_count = ctx->search_count;

    sub.deps = ctx->deps;
    sub.ros_state = ctx->ros_state;
    sub.d_out_dir = ctx->d_out_dir;

    rc = rv_res_run_file(&sub, resolved_path);
    if (rc != 0) {
        rv_var_entry_t *vcur = sub.vars;
        rv_fun_entry_t *fcur = sub.funs;
        while (vcur) {
            rv_var_entry_t *vn = vcur->next;
            free(vcur->name);
            free(vcur->val);

            free(vcur);
            vcur = vn;
        }
        while (fcur) {
            rv_fun_entry_t *fn = fcur->next;
            free(fcur->name);
            rv_stmt_free(fcur->body);
            free(fcur);
            fcur = fn;
        }
        return rc;
    }

    vc = sub.vars;
    while (vc) {

        rv_var_entry_t *vn = vc->next;
        char *qname = rv_ns_join(ns, ".", vc->name);
        if (qname) {
            rv_res_set_var(ctx, qname, vc->val, vc->is_shorthand);
            free(qname);
        }
        free(vc->name);
        free(vc->val);
        free(vc);
        vc = vn;

    }

    fc = sub.funs;
    while (fc) {
        rv_fun_entry_t *fn = fc->next;
        char *qname = rv_ns_join(ns, ".", fc->name);
        if (qname) {
            rv_res_reg_fun(ctx, qname, fc->body);

            free(qname);
        }
        free(fc->name);
        free(fc);
        fc = fn;

    }

    return 0;
}

static void rv_emit_rule_d_file(ctx, target)
    rv_res_ctx_t *ctx;
    const char *target;
{
    char dpath[1024];

    if (!ctx || !ctx->deps || !target || target[0] == '\0') return;
    if (ctx->d_out_dir && ctx->d_out_dir[0] != '\0') {

        if (strlen(ctx->d_out_dir) + 1 + strlen(target) + 3 <= sizeof(dpath)) {
            sprintf(dpath, "%s/%s.d", ctx->d_out_dir, target);
        } else {
            return;
        }
    } else {
        if (strlen(target) + 3 <= sizeof(dpath)) {
            sprintf(dpath, "%s.d", target);
        } else {
            return;
        }
    }
    rv_dep_write_d_file(ctx->deps, target, dpath);
}


static int rv_match_pattern(pat, str, stem_out, stem_cap)
    const char *pat;
    const char *str;
    char *stem_out;
    size_t stem_cap;
{
    const char *pct;
    size_t prefix_len;
    const char *suffix;
    size_t suffix_len;
    size_t slen;

    size_t stem_len;

    if (!pat || !str) return 0;
    pct = strchr(pat, '%');
    if (!pct) return (strcmp(pat, str) == 0) ? 1 : 0;

    prefix_len = (size_t)(pct - pat);
    suffix = pct + 1;

    suffix_len = strlen(suffix);
    slen = strlen(str);

    if (slen < prefix_len + suffix_len) return 0;
    if (strncmp(pat, str, prefix_len) != 0) return 0;
    if (strcmp(str + slen - suffix_len, suffix) != 0) return 0;

    stem_len = slen - prefix_len - suffix_len;
    if (stem_out && stem_cap > 0) {
        if (stem_len >= stem_cap) stem_len = stem_cap - 1;
        memcpy(stem_out, str + prefix_len, stem_len);
        stem_out[stem_len] = '\0';
    }
    return 1;
}

static void rv_subst_pattern(pat, stem, out, cap)
    const char *pat;
    const char *stem;
    char *out;

    size_t cap;
{

    const char *pct;

    size_t plen;
    size_t slen;


    if (!pat || !out || cap == 0) return;
    pct = strchr(pat, '%');

    if (!pct) {
        strncpy(out, pat, cap - 1);
        out[cap - 1] = '\0';
        return;
    }

    plen = (size_t)(pct - pat);
    slen = strlen(stem ? stem : "");
    if (plen + slen + strlen(pct + 1) + 1 > cap) {
        out[0] = '\0';
        return;
    }
    memcpy(out, pat, plen);
    if (slen > 0) memcpy(out + plen, stem, slen);
    strcpy(out + plen + slen, pct + 1);

}


static int rv_try_autorule(ctx, target)
    rv_res_ctx_t *ctx;
    const char *target;
{
    rv_autorule_entry_t *ar;
    char stem[256];
    char dep_name[512];
    int rc;

    if (!ctx || !target) return 0;
    ar = ctx->autorules;
    while (ar) {
        if (rv_match_pattern(ar->target_pat, target, stem, sizeof(stem))) {
            if (ar->dep_pat && ar->dep_pat[0] != '\0') {
                rv_subst_pattern(ar->dep_pat, stem, dep_name, sizeof(dep_name));

                if (ctx->deps) rv_dep_add_edge(ctx->deps, target, dep_name);
                rv_res_set_var(ctx, "inputs", dep_name, 0);
            }

            rv_res_set_var(ctx, "target", target, 0);
            if (ar->body) {
                rc = rv_res_eval_stmts(ctx, ar->body);

                if (rc != 0) return -1;
            }
            rv_emit_rule_d_file(ctx, target);
            return 1;
        }
        ar = ar->next;
    }
    return 0;
}

static int rv_exec_command_line(ctx, sh_name, raw_args)
    rv_res_ctx_t *ctx;
    const char *sh_name;
    const char *raw_args;
{
    const char *sh_val;
    char *exp_sh;
    char *exp_args;
    char *cmd;
    int rc;

    sh_val = (const char *)0;
    if (sh_name) {
        sh_val = rv_res_get_var(ctx, sh_name, 1);
        if (!sh_val) {
            sh_val = rv_res_get_var(ctx, sh_name, 0);
        }
    }
    exp_sh = rv_res_expand_str(ctx, sh_val ? sh_val : (sh_name ? sh_name : ""));
    exp_args = rv_res_expand_str(ctx, raw_args ? raw_args : "");
    if (!exp_sh || !exp_args) {
        if (exp_sh) free(exp_sh);
        if (exp_args) free(exp_args);
        return -1;
    }

    cmd = (char *)malloc(strlen(exp_sh) + strlen(exp_args) + 4);
    if (!cmd) {

        free(exp_sh);
        free(exp_args);

        return -1;
    }
    if (exp_args[0] != '\0') {
        sprintf(cmd, "%s %s", exp_sh, exp_args);
    } else {
        sprintf(cmd, "%s", exp_sh);
    }


    rc = system(cmd);
    if (rc != 0) {
        fprintf(stderr, "roosevelt: command '%s' exited with %d\n", cmd, rc);
        free(cmd);
        free(exp_sh);
        free(exp_args);
        return -1;
    }
    free(cmd);
    free(exp_sh);
    free(exp_args);
    return 0;
}

int rv_res_eval_stmts(ctx, stmts)
    rv_res_ctx_t *ctx;

    rv_stmt_t *stmts;
{

    rv_stmt_t *cur;
    char resolved[1024];
    int rc;

    if (!ctx) return -1;
    cur = stmts;
    while (cur && !ctx->stop_requested) {
        if (cur->kind == RV_STMT_IMPORT) {
            if (rv_resolve_res_path(ctx, cur->arg1, resolved, sizeof(resolved)) != 0) {
                fprintf(stderr, "roosevelt: import not found: %s\n",
                        cur->arg1 ? cur->arg1 : "(null)");
                return -1;
            }

            if (ctx->deps) rv_dep_add_edge(ctx->deps, "<script>", resolved);
            if (cur->arg2 && cur->arg2[0] != '\0') {
                rc = rv_import_namespaced(ctx, cur->arg2, resolved);
            } else {

                rc = rv_res_run_file(ctx, resolved);
            }
            if (rc != 0) return rc;
        } else if (cur->kind == RV_STMT_ASSIGN) {
            char *eval_v = rv_eval_rhs(ctx, cur->arg2);
            if (!eval_v || rv_res_set_var(ctx, cur->arg1, eval_v, 0) != 0) {
                if (eval_v) free(eval_v);
                return -1;
            }
            free(eval_v);
        } else if (cur->kind == RV_STMT_SHORTHAND) {

            if (rv_res_set_var(ctx, cur->arg1, cur->arg2, 1) != 0) return -1;
        } else if (cur->kind == RV_STMT_FUN_DEF) {
            if (rv_res_reg_fun(ctx, cur->arg1, cur->body) != 0) return -1;
        } else if (cur->kind == RV_STMT_AUTORULE) {
            if (rv_res_reg_autorule(ctx, cur->arg1,
                                    cur->deps ? cur->deps->item : "",

                                    cur->body) != 0) {
                return -1;
            }
        } else if (cur->kind == RV_STMT_CALL) {
            if (cur->arg1 && strcmp(cur->arg1, "lists2cfg") == 0) {

                char *cfg_v = rv_eval_lists2cfg(cur->arg2 ? cur->arg2 : "");
                if (!cfg_v) return -1;

                rv_res_set_var(ctx, "LAST_CFG", cfg_v, 0);
                free(cfg_v);
            } else {

                rv_fun_entry_t *fn = rv_res_find_fun(ctx, cur->arg1);
                if (fn) {
                    if (ctx->call_depth > 64UL) {
                        fprintf(stderr, "roosevelt: max call depth exceeded in '%s'\n", cur->arg1);
                        return -1;
                    }

                    if (cur->arg2 && cur->arg2[0] != '\0') {
                        rv_res_set_var(ctx, "args", cur->arg2, 0);
                        rv_res_set_var(ctx, "inputs", cur->arg2, 0);
                    }
                    ctx->call_depth++;
                    rc = rv_res_eval_stmts(ctx, fn->body);
                    ctx->call_depth--;
                    if (rc != 0) return rc;

                } else {
                    const char *sh = rv_res_get_var(ctx, cur->arg1, 1);
                    if (sh) {
                        if (rv_exec_command_line(ctx, cur->arg1, cur->arg2) != 0) return -1;
                    } else {
                        rv_dep_node_t *dn = rv_dep_find(ctx->deps, cur->arg1);
                        if (!dn || !dn->exists) {
                            if (rv_try_autorule(ctx, cur->arg1) < 0) return -1;
                        }
                    }
                }
            }

        } else if (cur->kind == RV_STMT_FOR) {
            rv_str_list_t *it = cur->deps;
            while (it && !ctx->stop_requested) {
                char *exp_it = rv_res_expand_str(ctx, it->item);
                if (!exp_it || rv_res_set_var(ctx, cur->arg1, exp_it, 0) != 0) {
                    if (exp_it) free(exp_it);
                    return -1;
                }
                free(exp_it);
                rc = rv_res_eval_stmts(ctx, cur->body);
                if (rc != 0) return rc;
                it = it->next;
            }
        } else if (cur->kind == RV_STMT_INVOKE) {
            if (ctx->ros_state) {
                rv_ros_add_rec(ctx->ros_state,
                               (rv_u8)RV_ROS_REC_INVOKE,

                               0,
                               (const rv_u8 *)(cur->arg1 ? cur->arg1 : ""),
                               (rv_u32)strlen(cur->arg1 ? cur->arg1 : ""));
            }
            if (cur->arg2) {
                printf("invoke file=%s handler=%s\n",
                       cur->arg1 ? cur->arg1 : "", cur->arg2);
            } else {
                printf("invoke target=%s\n", cur->arg1 ? cur->arg1 : "");
            }
        } else if (cur->kind == RV_STMT_PRINT) {

            char *exp_p = rv_res_expand_str(ctx, cur->arg1);
            if (!exp_p) return -1;

            if (cur->arg2 && strcmp(cur->arg2, "U8") == 0) {
                printf("[U8] %s\n", exp_p);

            } else {
                printf("%s\n", exp_p);

            }
            free(exp_p);
        } else if (cur->kind == RV_STMT_PRINT_ERR) {
            if (cur->arg2 && strcmp(cur->arg2, "PUTC") == 0) {
                char *exp_c = rv_res_expand_str(ctx, cur->arg1);
                if (!exp_c) return -1;
                if (exp_c[0] != '\0') {
                    putchar(exp_c[0]);
                    fflush(stdout);
                }
                free(exp_c);
            } else {
                rv_emit_printf(ctx, cur->arg1, cur->arg2);
            }
        } else if (cur->kind == RV_STMT_PINVOKE) {
            if (cur->arg2) {
                if (rv_exec_command_line(ctx, cur->arg1, cur->arg2) != 0) return -1;

            } else if (cur->arg1 && cur->arg1[0] != '\0') {
                char *exp_cmd = rv_res_expand_str(ctx, cur->arg1);
                if (!exp_cmd) return -1;
                rc = system(exp_cmd);
                if (rc != 0) {
                    fprintf(stderr, "roosevelt: invoke '%s' exited with %d\n", exp_cmd, rc);
                    free(exp_cmd);
                    return -1;
                }

                free(exp_cmd);
            }
        } else if (cur->kind == RV_STMT_RULE) {
            rv_str_list_t *dep = cur->deps;
            int should_run = 1;

            if (ctx->deps && cur->arg1) {
                rv_dep_ensure(ctx->deps, cur->arg1);
                while (dep) {
                    rv_dep_node_t *pn = rv_dep_find(ctx->deps, dep->item);
                    if (!pn || !pn->exists) {
                        if (rv_try_autorule(ctx, dep->item) < 0) return -1;
                    }
                    rv_dep_add_edge(ctx->deps, cur->arg1, dep->item);
                    dep = dep->next;
                }
                should_run = rv_dep_needs_rebuild(ctx->deps, cur->arg1);
                rv_emit_rule_d_file(ctx, cur->arg1);

            }

            if (should_run && cur->body) {
                rc = rv_res_eval_stmts(ctx, cur->body);

                if (rc != 0) return rc;
                if (ctx->deps && cur->arg1) {
                    rv_dep_node_t *tn = rv_dep_find(ctx->deps, cur->arg1);
                    if (tn) rv_dep_refresh_stat(tn);
                    rv_emit_rule_d_file(ctx, cur->arg1);
                }

            }
        } else if (cur->kind == RV_STMT_DONE) {
            ctx->stop_requested = 1;
            break;
        }
        cur = cur->next;
    }
    return 0;
}

int rv_res_run_file(ctx, path)
    rv_res_ctx_t *ctx;
    const char *path;

{
    FILE *fp;
    rv_stmt_t *prog;
    int rc;

    if (!ctx || !path) return -1;
    fp = fopen(path, "r");

    if (!fp) {
        fprintf(stderr, "roosevelt: cannot open .res file: %s\n", path);
        return -1;
    }


    if (ctx->deps) rv_dep_add_edge(ctx->deps, "<script>", path);


    rv_res_in = fp;
    rv_res_prog = (rv_stmt_t *)0;
    rc = rv_res_parse();
    fclose(fp);

    prog = rv_res_prog;

    rv_res_prog = (rv_stmt_t *)0;
    if (rc != 0) {
        rv_stmt_free(prog);
        return -1;
    }

    rc = rv_res_eval_stmts(ctx, prog);
    rv_stmt_free(prog);
    return rc;
}

int rv_res_run_string(ctx, code)
    rv_res_ctx_t *ctx;
    const char *code;
{
    void *buf;
    rv_stmt_t *prog;
    int rc;

    if (!ctx || !code) return -1;
    buf = rv_res__scan_string(code);
    if (!buf) return -1;

    rv_res_prog = (rv_stmt_t *)0;
    rc = rv_res_parse();
    rv_res__delete_buffer(buf);

    prog = rv_res_prog;
    rv_res_prog = (rv_stmt_t *)0;

    if (rc != 0) {
        rv_stmt_free(prog);
        return -1;

    }

    rc = rv_res_eval_stmts(ctx, prog);
    rv_stmt_free(prog);

    return rc;
}
